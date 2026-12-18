#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>
#include <vector>

//==============================================================================
//  Potard PreMix (pack « PreMix_Knob » de Knobsmith) + jauge bleue
//
//  Calques 800 px : couronne et centre (TOURNENT), reflet (FIXE, éclairage monde en haut à gauche
//  à 45°), indicateur (TOURNE). Les calques qui tournent ont le même angle et le même pivot.
//  Par-dessus : piste de jauge (image du design) et arc de valeur bleu #004DFE dessiné en vectoriel
//  (même profil que les planches du design : cœur, liseré clair, halo, bouts ronds).
//  L'ombre portée du potard est dans Panel.png (fixe, lumière unique).
//
//  Sans flou de mouvement (1.1.4) : couronne, centre et indicateur tournent ensemble, nets, au même angle
//  (longueur = angle parcouru pendant l'image, positions espacées de 3° au plus, retombée x0,6).
//  Anti-gel v2 : calques mis à l'échelle une seule fois (réduction de qualité, par moitiés) à la
//  résolution physique de l'écran, dans le timer ; paint() ne fait que poser l'image prête.
//==============================================================================
namespace pmk
{
    using namespace juce;

    // réduction nette (1.1.0 r2) : Lanczos 3 séparable, noyau élargi du facteur de réduction (aucun
    // repliement), en ARGB prémultiplié, bornée pour éviter tout halo. Plus net que la moyenne par
    // moitiés + bilinéaire : les petits textes gravés dans les images restent lisibles à 60-100 %.
    inline Image hqResize (const Image& src, int w, int h)
    {
        if (src.isNull() || w <= 0 || h <= 0) return {};
        const Image in = src.convertedToFormat (Image::ARGB);
        const int sw = in.getWidth(), sh = in.getHeight();
        if (sw == w && sh == h) return in;
        struct Tap { int first; std::vector<float> wts; };
        auto weights = [] (int srcN, int dstN)
        {
            std::vector<Tap> taps ((size_t) dstN);
            const double scale = (double) dstN / srcN, f = jmin (1.0, scale), sup = 3.0 / f;
            for (int i = 0; i < dstN; ++i)
            {
                const double c = (i + 0.5) / scale - 0.5;
                const int lo = (int) std::floor (c - sup) + 1, hi = (int) std::ceil (c + sup) - 1;
                auto& t = taps[(size_t) i]; t.first = lo; double sum = 0;
                for (int k = lo; k <= hi; ++k)
                {
                    const double x = (k - c) * f;
                    double wv = 0;
                    if (std::abs (x) < 1.0e-9) wv = 1.0;
                    else if (std::abs (x) < 3.0) { const double px = MathConstants<double>::pi * x; wv = 3.0 * std::sin (px) * std::sin (px / 3.0) / (px * px); }
                    t.wts.push_back ((float) wv); sum += wv;
                }
                for (auto& wv : t.wts) wv = (float) (wv / sum);
            }
            return taps;
        };
        const auto tx = weights (sw, w), ty = weights (sh, h);
        std::vector<float> mid ((size_t) w * (size_t) sh * 4);
        {
            Image::BitmapData s (in, Image::BitmapData::readOnly);
            for (int y = 0; y < sh; ++y)
                for (int x = 0; x < w; ++x)
                {
                    const auto& t = tx[(size_t) x]; float acc[4] = {};
                    for (size_t k = 0; k < t.wts.size(); ++k)
                    {
                        const uint8* p = s.getPixelPointer (jlimit (0, sw - 1, t.first + (int) k), y);
                        for (int c = 0; c < 4; ++c) acc[c] += t.wts[k] * p[c];
                    }
                    float* o = &mid[((size_t) y * (size_t) w + (size_t) x) * 4];
                    for (int c = 0; c < 4; ++c) o[c] = acc[c];
                }
        }
        Image out (Image::ARGB, w, h, true);
        {
            Image::BitmapData d (out, Image::BitmapData::writeOnly);
            const int ai = PixelARGB::indexA;
            for (int y = 0; y < h; ++y)
            {
                const auto& t = ty[(size_t) y];
                for (int x = 0; x < w; ++x)
                {
                    float acc[4] = {};
                    for (size_t k = 0; k < t.wts.size(); ++k)
                    {
                        const float* p = &mid[((size_t) jlimit (0, sh - 1, t.first + (int) k) * (size_t) w + (size_t) x) * 4];
                        for (int c = 0; c < 4; ++c) acc[c] += t.wts[k] * p[c];
                    }
                    uint8* o = d.getPixelPointer (x, y);
                    const float a = jlimit (0.0f, 255.0f, acc[ai]);
                    for (int c = 0; c < 4; ++c)
                        o[c] = (uint8) roundToInt (c == ai ? a : jlimit (0.0f, a, acc[c]));   // prémultiplié : couleur <= alpha
                }
            }
        }
        return out;
    }

    struct KnobArt
    {
        Image crown, centre, reflect, marker, track;     // calques 800 px + piste de jauge
        float knobDesign = 380.0f;                         // diamètre du potard en repère de conception
        float trackDesign = 414.0f;                        // côté de l'image de piste
        Point<float> trackOffset;                          // centre de la piste - centre du potard (repère de conception)
        float arcR = 153.0f, arcCore = 12.0f, arcStripe = 0.0f, arcHalo = 8.0f;  // profil de l'arc (repère de conception)
        std::vector<float> haloProfile;                    // alpha du halo par px de conception, depuis le bord du cœur
    };

    class Knob : public Component
    {
    public:
        Knob (const KnobArt* a) : art (a) {}

        std::function<float()> designScale;                 // pixels logiques par unité de conception
        std::function<void (RangedAudioParameter*)> onRightClick;
        std::function<void()> onTouched;

        void attach (RangedAudioParameter* p)
        {
            att.reset();
            param = p;
            if (p == nullptr) return;
            att = std::make_unique<ParameterAttachment> (*p, [this] (float v) { norm = param->convertTo0to1 (v); });
            att->sendInitialUpdate();
            lastAngle = angleOf (norm);
            dirty = true;
        }


        void resized() override { settle = 2; }

        void paint (Graphics& g) override
        {
            if (frame.isValid())
            {
                g.setOpacity (1.0f);
                g.drawImage (frame, getLocalBounds().toFloat());
            }
        }

        // 30 Hz, appelé par l'éditeur
        void tick (float physScale)
        {
            if (std::abs (physScale - scale) > 0.01f) { scale = physScale; settle = jmax (settle, 1); }
            if (settle > 0 && --settle == 0) { rebuild(); dirty = true; }

            const float a = angleOf (norm);
            const float v = a - lastAngle;
            lastAngle = a;
            // 1.1.4 : plus aucun flou de mouvement (règle du 18 déc. 2026) : les calques tournent nets, tous au même angle
            juce::ignoreUnused (v);
            blurSpan = 0.0f;
            const bool changed = dirty || std::abs (a - drawnAngle) > 1.0e-4f || blurSpan != drawnSpan;
            if (changed && stack.isValid())
            {
                render (a);
                drawnAngle = a; drawnSpan = blurSpan; dirty = false;
                repaint();
            }
        }

        float normValue() const { return norm; }

        void mouseDown (const MouseEvent& e) override
        {
            if (param == nullptr) return;
            if (onTouched) onTouched();
            if (e.mods.isPopupMenu()) { if (onRightClick) onRightClick (param); return; }
            dragging = true; dragStart = norm;
            att->beginGesture();
            e.source.enableUnboundedMouseMovement (true);
        }
        void mouseDrag (const MouseEvent& e) override
        {
            if (! dragging || param == nullptr) return;
            const float k = e.mods.isShiftDown() ? 0.0008f : 0.004f;
            const float s = designScale ? designScale() * 3600.0f / 1600.0f : 1.0f;
            const float v = jlimit (0.0f, 1.0f, dragStart - (float) e.getDistanceFromDragStartY() * k / jmax (0.6f, s));
            att->setValueAsPartOfGesture (param->convertFrom0to1 (v));
        }
        void mouseUp (const MouseEvent& e) override
        {
            if (! dragging) return;
            dragging = false;
            att->endGesture();
            e.source.enableUnboundedMouseMovement (false);
        }
        void mouseDoubleClick (const MouseEvent& e) override
        {
            if (param == nullptr || e.mods.isPopupMenu()) return;
            att->setValueAsCompleteGesture (param->convertFrom0to1 (param->getDefaultValue()));
        }
        void mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w) override
        {
            if (param == nullptr) return;
            if (onTouched) onTouched();
            const float step = (e.mods.isShiftDown() ? 0.01f : 0.04f) * (w.deltaY >= 0 ? 1.0f : -1.0f) * jmin (1.0f, std::abs (w.deltaY) * 4.0f);
            att->setValueAsCompleteGesture (param->convertFrom0to1 (jlimit (0.0f, 1.0f, norm + step)));
        }

        // vrai seulement sur le disque du potard (les coins du composant laissent passer les clics)
        bool hitTest (int x, int y) override
        {
            const auto c = getLocalBounds().toFloat().getCentre();
            return c.getDistanceFrom ({ (float) x, (float) y }) <= getWidth() * 0.5f;
        }

    private:
        static float angleOf (float v) { return degreesToRadians (-135.0f + 270.0f * v); }

        // le composant couvre la piste de jauge ; le potard est centré dessus (décalage du design < 1 unité)
        float ds() const { return designScale ? designScale() : 1.0f; }

        void rebuild()
        {
            const float px = ds() * scale;                                   // pixels physiques par unité
            const int kpx = jmax (8, roundToInt (art->knobDesign * px));
            const int tpx = jmax (8, roundToInt (art->trackDesign * px));
            stack = Image (Image::ARGB, kpx, kpx, true);
            {
                Graphics g (stack);
                g.drawImageAt (hqResize (art->crown, kpx, kpx), 0, 0);
                g.drawImageAt (hqResize (art->centre, kpx, kpx), 0, 0);
            }
            reflect = hqResize (art->reflect, kpx, kpx);
            marker  = hqResize (art->marker, kpx, kpx);
            track   = hqResize (art->track, tpx, tpx);
        }

        AffineTransform place (const Image& img, Point<float> c, float a) const
        {
            return AffineTransform::translation (-img.getWidth() * 0.5f, -img.getHeight() * 0.5f)
                       .rotated (a).translated (c.x, c.y);
        }

        void drawBlurred (Graphics& g, const Image& img, Point<float> c, float a, int w, int h)
        {
            if (blurSpan <= 0.0f) { g.drawImageTransformed (img, place (img, c, a), false); return; }
            const int n = jlimit (4, 16, (int) std::ceil (blurSpan / degreesToRadians (3.0f)) + 1);
            if (scratch.getWidth() != w || scratch.getHeight() != h) scratch = Image (Image::ARGB, w, h, true);
            scratch.clear (scratch.getBounds());
            {
                Graphics gs (scratch);
                gs.setImageResamplingQuality (Graphics::highResamplingQuality);
                for (int k = 0; k < n; ++k)
                {
                    const float t = (float) k / (float) (n - 1);
                    gs.setOpacity (1.0f / (float) (k + 1));                  // moyenne progressive exacte
                    gs.drawImageTransformed (img, place (img, c, a - blurDir * blurSpan * t), false);
                }
            }
            g.setOpacity (1.0f);
            g.drawImageAt (scratch, 0, 0);
        }

        void render (float a)
        {
            const int w = roundToInt (getWidth() * scale), h = roundToInt (getHeight() * scale);
            if (w <= 0 || h <= 0) return;
            if (frame.getWidth() != w || frame.getHeight() != h) frame = Image (Image::ARGB, w, h, true);
            frame.clear (frame.getBounds());
            Graphics g (frame);
            g.setImageResamplingQuality (Graphics::highResamplingQuality);
            const float px = ds() * scale;
            const Point<float> tc ((float) w * 0.5f, (float) h * 0.5f);      // centre de la piste
            const Point<float> kc = tc - art->trackOffset * px;               // centre du potard

            drawBlurred (g, stack, kc, a, w, h);                              // couronne + centre (tournent)
            g.setOpacity (1.0f);
            g.drawImageAt (reflect, roundToInt (kc.x - reflect.getWidth() * 0.5f), roundToInt (kc.y - reflect.getHeight() * 0.5f));
            drawBlurred (g, marker, kc, a, w, h);                             // indicateur (tourne)
            g.setOpacity (1.0f);
            g.drawImageAt (track, roundToInt (tc.x - track.getWidth() * 0.5f), roundToInt (tc.y - track.getHeight() * 0.5f));
            drawArc (g, kc, px);
        }

        // arc de valeur (1.1.4, design v015) : une seule couleur #004DFE, cœur plein de 12 px (grands) / 6 px (petits),
        // halo mesuré pixel par pixel sur les planches Gauge_*_Values du design (alpha par px depuis le bord du cœur)
        void drawArc (Graphics& g, Point<float> c, float px)
        {
            if (norm < 0.0015f) return;
            const float a0 = degreesToRadians (-135.0f), a1 = angleOf (norm);
            const float r = art->arcR * px;
            Path arc; arc.addCentredArc (c.x, c.y, r, r, 0.0f, a0, a1, true);
            const Colour blue (0xff004dfe);
            const float core = art->arcCore * px;
            const auto& h = art->haloProfile;
            for (int k = (int) h.size() - 1; k >= 0; --k)                     // bandes empilées de l'extérieur vers le cœur :
            {                                                                 // l'alpha composé de chaque bande = celui du design
                const float ak = h[(size_t) k], an = k + 1 < (int) h.size() ? h[(size_t) k + 1] : 0.0f;
                const float sk = 1.0f - (1.0f - ak) / (1.0f - an);
                if (sk <= 0.0f) continue;
                g.setColour (blue.withAlpha (sk));
                g.strokePath (arc, PathStrokeType (core + 2.0f * (float) (k + 1) * px, PathStrokeType::curved, PathStrokeType::rounded));
            }
            g.setColour (blue);
            g.strokePath (arc, PathStrokeType (core, PathStrokeType::curved, PathStrokeType::rounded));
        }

        const KnobArt* art;
        RangedAudioParameter* param = nullptr;
        std::unique_ptr<ParameterAttachment> att;
        Image stack, reflect, marker, track, frame, scratch;
        float scale = 1.0f, norm = 0.0f, lastAngle = 0.0f, blurSpan = 0.0f, blurDir = 1.0f;
        float drawnAngle = 1.0e9f, drawnSpan = -1.0f, dragStart = 0.0f;
        int settle = 1;
        bool dirty = true, dragging = false;
    };
}
