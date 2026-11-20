#include "PluginEditor.h"
#include "NineHandsDefaultSize.h"
#include "NineHandsStatusText.h"
#include "BinaryData.h"
#include <random>

using namespace juce;
using namespace PmUi;
using PmMenu::fnt;

//==============================================================================
//  Couleurs (Graphite, accent ambre)
//==============================================================================
namespace
{
    const Colour cAccent (0xffffa630), cText (0xffe4e8ef), cTextHi (0xfff7f9fc), cDim (0xffa4adbb),
                 cSegBg (0xff0c0d10), cSegBorder (0xff474d58),
                 cVuInk (0xff2b1e10), cVuRed (0xffc0331d);

    double nowS() { return Time::getMillisecondCounterHiRes() * 0.001; }


    // texture graphite brossée (horizontalement), raccordable en x et en y
    Image makeBrushed()
    {
        const int W = 1024, H = 256;
        Image img (Image::RGB, W, H, false);
        std::mt19937 rng (11);
        std::normal_distribution<float> nd (0.0f, 1.0f);
        std::vector<float> row ((size_t) W), tmp ((size_t) W);
        Image::BitmapData bd (img, Image::BitmapData::writeOnly);
        for (int y = 0; y < H; ++y)
        {
            for (auto& v : row) v = nd (rng);
            for (int pass = 0; pass < 3; ++pass)                      // flou circulaire (raccord en x)
            {
                const int k = 18;
                float acc = 0.0f;
                for (int i = -k; i <= k; ++i) acc += row[(size_t) ((i + W) % W)];
                for (int x = 0; x < W; ++x)
                {
                    tmp[(size_t) x] = acc / (2 * k + 1);
                    acc += row[(size_t) ((x + k + 1) % W)] - row[(size_t) ((x - k + W) % W)];
                }
                row.swap (tmp);
            }
            const float rowTone = nd (rng) * 0.9f;
            for (int x = 0; x < W; ++x)
            {
                const float v = 43.0f + row[(size_t) x] * 17.0f + rowTone + nd (rng) * 1.4f;
                const uint8 a = (uint8) jlimit (0, 255, (int) v), b = (uint8) jlimit (0, 255, (int) (v + 3.0f)), c = (uint8) jlimit (0, 255, (int) (v + 9.0f));
                bd.setPixelColour (x, y, Colour (a, b, c));
            }
        }
        return img;
    }

    // éclairage d'ambiance de la façade : source sur la diagonale haut gauche (45°)
    void paintLight (Graphics& g, Rectangle<float> r)
    {
        const float d = r.getWidth() + r.getHeight();
        // source sur la diagonale exacte du coin haut gauche : même pente en x et en y (45°)
        const float m = jmax (r.getWidth(), r.getHeight());
        ColourGradient lit (Colours::white.withAlpha (0.14f), r.getX(), r.getY(),
                            Colours::black.withAlpha (0.42f), r.getX() + m, r.getY() + m, false);
        lit.addColour (0.35, Colours::transparentBlack);
        g.setGradientFill (lit);
        g.fillRect (r);
        const float c = d * 0.38f;
        ColourGradient sat (Colours::transparentWhite, r.getX() + c * 0.5f - d * 0.06f, r.getY() + c * 0.5f - d * 0.06f,
                            Colours::transparentWhite, r.getX() + c * 0.5f + d * 0.06f, r.getY() + c * 0.5f + d * 0.06f, false);
        sat.addColour (0.5, Colours::white.withAlpha (0.05f));
        g.setGradientFill (sat);
        g.fillRect (r);
    }

    // aiguille du VU : graduation non linéaire classique (-20 à +3)
    float vuPos (float db)
    {
        static const float D[] = { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 };
        static const float P[] = { 0.0f, 0.24f, 0.36f, 0.46f, 0.585f, 0.655f, 0.725f, 0.795f, 0.865f, 0.935f, 1.0f };
        db = jlimit (-22.0f, 3.5f, db);
        if (db <= -20.0f) return (db + 20.0f) * 0.012f;
        for (int k = 0; k < 10; ++k)
            if (db <= D[k + 1]) return P[k] + (db - D[k]) / (D[k + 1] - D[k]) * (P[k + 1] - P[k]);
        return 1.0f + (db - 3.0f) * 0.02f;
    }
}

//==============================================================================
//  Potard bakélite
//==============================================================================
Knob::Knob (PreMixEditor& e, bool b) : big (b), ed (e) 
{
    ed.pills.add (this, [this] { return pill(); }, [this] { return ed.font (1, pillFont()); });
}

Knob::~Knob() { ed.pills.remove (this); }

void Knob::attach (RangedAudioParameter* p)
{
    if (p == param && att != nullptr) return;
    att.reset();
    param = p;
    if (p == nullptr) return;
    att = std::make_unique<ParameterAttachment> (*p, [this] (float v) { norm = param->convertTo0to1 (v); });
    att->sendInitialUpdate();
    shownAngle = prevAngle = angleOf (norm);
    repaint();
}

Point<float> Knob::centre() const
{
    return getLocalBounds().toFloat().getCentre();
}

float Knob::ringRadius() const
{
    // l'anneau prend la place de la couronne d'origine, à l'intérieur des graduations de la façade
    return jmin ((float) getWidth(), (float) getHeight()) * 0.5f / 1.34f * 0.98f * ringScale;
}

String Knob::valueText() const
{
    if (param == nullptr) return {};
    return format ? format (param->convertFrom0to1 (norm)) : param->getCurrentValueAsText();
}

void Knob::touchPill() { lastActive = Time::getMillisecondCounterHiRes() * 0.001; }

float Knob::pillAlpha() const
{
    // visible pendant le réglage, puis s'efface en fondu ; revient au clic ou dès que la valeur bouge
   #ifdef NHRACK_SHOW_PILLS
    return 1.0f;                 // outil de captures : pastilles toujours visibles
   #endif
    const double idle = Time::getMillisecondCounterHiRes() * 0.001 - lastActive;
    return (float) jlimit (0.0, 1.0, 1.0 - (idle - 2.5) / 0.35);
}

void Knob::tick()
{
    if (std::abs (norm - lastNorm) > 1.0e-6f) { if (lastNorm >= 0.0f) touchPill(); lastNorm = norm; }
    shownAngle = angleOf (norm);
    const float step = MathConstants<float>::twoPi / 40.0f;
    const float t = std::abs (shownAngle - prevAngle) / step;
    if (std::abs (shownAngle - prevAngle) > 1.0e-5f) blurDir = shownAngle > prevAngle ? -1.0f : 1.0f;
    prevAngle = shownAngle;
    const float lvl = jlimit (0.0f, 1.6f, (t - 0.15f) / 0.6f);
    const float nb = lvl > blur ? lvl : blur * 0.6f;
    if (std::abs (nb - blur) > 0.002f) { blur = nb < 0.01f ? 0.0f : nb; repaint(); }
    // face d'alu anodisé précalculée à la résolution physique de l'écran (jamais dans paint)
    const int px = jmax (8, (int) std::ceil (2.0f * nhrack::faceRadius (ringRadius()) * Component::getApproximateScaleFactorForComponent (this)));
    if (px != facePx) { facePx = px; face = nhrack::makeAnodisedFace (px); repaint(); }
}

void Knob::paint (Graphics& g)
{
    const float s = ed.sc();
    const bool en = true;
    nhrack::Look k;
    k.c = centre(); k.ring = ringRadius(); k.angle = shownAngle;
    k.a0 = angleOf (0.0f); k.a1 = angleOf (1.0f); k.from = bipolar ? 0.0f : k.a0;
    k.s = s; k.glow = ed.glow(); k.alpha = en ? 1.0f : 0.35f; k.blur = blur; k.blurDir = blurDir;
    k.colour = colour; k.face = &face;
    nhrack::paintKnob (g, k);
}

Rectangle<float> Knob::labelBox() const
{
    const float s = ed.sc();
    const float ly = jmin ((float) getHeight() - 12.0f * s, centre().y + ringRadius() + 7.0f * s);
    return Rectangle<float> (-20.0f * s, ly, (float) getWidth() + 40.0f * s, 11.0f * s);
}

float Knob::pillFont() const
{
    const float s = ed.sc();
    return jlimit (valueFont, 10.5f, ringRadius() / s * 0.19f) * s;
}

nhrack::PillOverlay::Pill Knob::pill() const
{
    nhrack::PillOverlay::Pill p;
    if (param == nullptr) return p;
    const float s = ed.sc();
    p.text = valueText();
    const Font f = ed.font (1, pillFont());
    p.r = nhrack::pillRect (centre(), ringRadius(), angleOf (norm), p.text, f, s);
    { const float rr = ringRadius() * 0.92f; p.ringBox = Rectangle<float> (rr * 2, rr * 2).withCentre (centre()); }
    {
        const auto lb = labelBox();
        const float lw = GlyphArrangement::getStringWidth (ed.font (2, 8.4f * s), String()) + 4.0f * s;
        if (lw > 5.0f * s) p.labelBox = Rectangle<float> (lw, 9.0f * s).withCentre ({ lb.getCentreX(), lb.getY() + 5.5f * s });
    }
    p.c = centre(); p.ring = ringRadius(); p.angle = angleOf (norm); p.gap = 3.5f * s;
    p.colour = colour;
    p.alpha = pillAlpha() * (((true)) ? 1.0f : 0.35f);
    p.visible = p.alpha > 0.001f;
    return p;
}

void Knob::mouseDown (const MouseEvent& e)
{
    touchPill();
    if (param == nullptr) return;
    if (e.mods.isPopupMenu()) { ed.showParamMidiMenu (param); return; }
    dragging = true; dragStart = norm;
    att->beginGesture();
    e.source.enableUnboundedMouseMovement (true);
}

void Knob::mouseDrag (const MouseEvent& e)
{
    if (! dragging || param == nullptr) return;
    const float k = e.mods.isShiftDown() ? 0.0008f : 0.004f;
    const float v = jlimit (0.0f, 1.0f, dragStart - (float) e.getDistanceFromDragStartY() * k / jmax (0.6f, ed.sc()));
    att->setValueAsPartOfGesture (param->convertFrom0to1 (v));
}

void Knob::mouseUp (const MouseEvent& e)
{
    touchPill();
    if (! dragging) return;
    dragging = false;
    att->endGesture();
    e.source.enableUnboundedMouseMovement (false);
}

void Knob::mouseDoubleClick (const MouseEvent& e)
{
    touchPill();
    if (param == nullptr || e.mods.isPopupMenu()) return;
    att->setValueAsCompleteGesture (param->convertFrom0to1 (param->getDefaultValue()));
}

void Knob::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w)
{
    touchPill();
    if (param == nullptr) return;
    const float step = (e.mods.isShiftDown() ? 0.01f : 0.04f) * (w.deltaY >= 0 ? 1.0f : -1.0f) * jmin (1.0f, std::abs (w.deltaY) * 4.0f);
    att->setValueAsCompleteGesture (param->convertFrom0to1 (jlimit (0.0f, 1.0f, norm + step)));
}

//==============================================================================
//  Fenêtre
//==============================================================================
PreMixEditor::PreMixEditor (PreMixProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      inKnob (*this, true), outKnob (*this, true), hpfKnob (*this, false), lowKnob (*this, false), highKnob (*this, false), mixKnob (*this, false)
{
    fonts.reg  = Typeface::createSystemTypefaceFor (BinaryData::PoppinsRegular_ttf, BinaryData::PoppinsRegular_ttfSize);
    fonts.med  = Typeface::createSystemTypefaceFor (BinaryData::PoppinsMedium_ttf, BinaryData::PoppinsMedium_ttfSize);
    fonts.bold = Typeface::createSystemTypefaceFor (BinaryData::PoppinsBold_ttf, BinaryData::PoppinsBold_ttfSize);
    menuLnf.f = fonts;
    logo = Drawable::createFromImageData (BinaryData::NineHandsLogoWhite_svg, BinaryData::NineHandsLogoWhite_svgSize);
    brushed = makeBrushed();

    setOpaque (true);
    auto& ap = proc.apvts;
    inKnob.attach (ap.getParameter ("input"));
    outKnob.attach (ap.getParameter ("output"));
    hpfKnob.attach (ap.getParameter ("hpf"));
    lowKnob.attach (ap.getParameter ("low"));
    highKnob.attach (ap.getParameter ("high"));
    mixKnob.attach (ap.getParameter ("mix"));
    for (auto* k : { &inKnob, &outKnob, &hpfKnob, &lowKnob, &highKnob, &mixKnob }) addAndMakeVisible (k);
    addAndMakeVisible (pills);

    for (auto* prm : proc.getParameters()) lastParamValues.push_back (prm->getValue());
    powerLed = proc.pPower->load() > 0.5f ? 1.0f : 0.0f;

    setResizable (true, true);
    const int idx = nhsize::openIndex ("PreMix", proc.uiSizeIdx.load(), 3);   // taille de l'instance, sinon taille par défaut choisie
    static const float scales[3] = { 0.6f, 0.75f, 1.0f };
    applySize (scales[jlimit (0, 2, idx)]);
    startTimerHz (30);
}

PreMixEditor::~PreMixEditor() { stopTimer(); PopupMenu::dismissAllActiveMenus(); hostLock.detach(); }

// Poppins : la hauteur JUCE inclut ascendantes et descendantes (1,4 em) ; on raisonne en corps de lettre
Font PreMixEditor::font (int w, float h) const { return fnt (w == 0 ? fonts.reg : w == 1 ? fonts.med : fonts.bold, h * 1.38f); }

void PreMixEditor::applySize (float scale)
{
    const float H = kRackH;
    const int minW = (int) std::round (kRefW * kDefaultScale), minH = (int) std::round (H * kDefaultScale);
    const int maxW = (int) std::round (kRefW * kMaxScale), maxH = (int) std::round (H * kMaxScale);
    setResizeLimits (minW, minH, maxW, maxH);
    getConstrainer()->setFixedAspectRatio ((double) kRefW / H);
    hostLock.setMinimumSize (minW, minH);
    hostLock.setMaximumSize (maxW, maxH);
    scale = jlimit (kDefaultScale, kMaxScale, scale);
    setSize ((int) std::round (kRefW * scale), (int) std::round (H * scale));
}

void PreMixEditor::setScaleIndex (int idx)
{
    static const float scales[3] = { 0.6f, 0.75f, 1.0f };
    applySize (scales[jlimit (0, 2, idx)]);
}

void PreMixEditor::resized()
{
    scaleNow = sc();
    auto knobAt = [this] (Component& k, float cx, float cy, float r) { const float e = r * 1.34f; k.setBounds (R (cx - e, cy - e, e * 2, e * 2).toNearestInt()); };
    knobAt (inKnob, 290, 260, 92);
    knobAt (outKnob, 1310, 260, 92);
    knobAt (hpfKnob, 440, 420, 30);
    knobAt (lowKnob, 530, 420, 30);
    knobAt (highKnob, 1070, 420, 30);
    knobAt (mixKnob, 1160, 420, 30);
    pills.setBounds (getLocalBounds());
    pills.toFront (false);
}

//------------------------------------------------------------------ dessin de la façade
void PreMixEditor::paintScale (Graphics& g, Point<float> c, float r, int ticks, const StringArray& labels, int labelEvery)
{
    const float s = sc();
    const bool big = r > 50.0f;
    for (int i = 0; i < ticks; ++i)
    {
        const float a = MathConstants<float>::pi * (-0.75f + 1.5f * (float) i / (float) (ticks - 1));
        const float r1 = r + (big ? 10.0f : 7.0f), r2 = r + (big ? 20.0f : 12.0f);
        const bool major = i % labelEvery == 0 || i == ticks - 1;
        const Line<float> ln (c + Point<float> (std::sin (a), -std::cos (a)) * r1 * s, c + Point<float> (std::sin (a), -std::cos (a)) * r2 * s);
        const float o = jmax (1.0f, 1.1f * s), w = (major && big ? 2.0f : 1.3f) * s;
        g.setColour (Colours::black.withAlpha (0.6f));
        g.drawLine (Line<float> (ln.getStart().translated (o, o), ln.getEnd().translated (o, o)), w);
        g.setColour (major ? cText : cDim);
        g.drawLine (ln, w);
        if (big && i % labelEvery == 0 && i / labelEvery < labels.size())
        {
            g.setFont (font (0, 13 * s));
            const auto t = c + Point<float> (std::sin (a), -std::cos (a)) * (r + 38.0f) * s;
            printText (g, labels[i / labelEvery], Rectangle<float> (44 * s, 16 * s).withCentre (t), Justification::centred, cDim);
        }
    }
}

void PreMixEditor::paintLed (Graphics& g, Point<float> c, float level)
{
    const float s = sc();
    if (level > 0.01f)
    {
        ColourGradient halo (cAccent.withAlpha (0.42f * glow() * level), c.x, c.y, cAccent.withAlpha (0.0f), c.x + 22 * s, c.y, true);
        g.setGradientFill (halo);
        g.fillEllipse (Rectangle<float> (44 * s, 44 * s).withCentre (c));
    }
    // bague
    ColourGradient ring (Colour (0xff6a707a), c.x - 7 * s, c.y - 7 * s, Colour (0xff15171b), c.x + 7 * s, c.y + 7 * s, false);
    g.setGradientFill (ring);
    g.fillEllipse (Rectangle<float> (17 * s, 17 * s).withCentre (c));
    g.setColour (Colour (0xff0a0b0d));
    g.fillEllipse (Rectangle<float> (13 * s, 13 * s).withCentre (c));
    const Colour off (0xff3a2a14);
    const Colour on = cAccent.interpolatedWith (Colours::white, 0.30f);
    ColourGradient lens (off.interpolatedWith (on, level).brighter (0.2f * level), c.x - 2 * s, c.y - 2 * s, off.interpolatedWith (cAccent.darker (0.3f), level), c.x + 5 * s, c.y + 5 * s, true);
    g.setGradientFill (lens);
    g.fillEllipse (Rectangle<float> (11 * s, 11 * s).withCentre (c));
    g.setColour (Colours::white.withAlpha (0.55f));
    g.fillEllipse (Rectangle<float> (3.4f * s, 2.6f * s).withCentre (c + Point<float> (-2.2f, -2.4f) * s));
}

void PreMixEditor::paintColumnLabel (Graphics& g, float cx, float y, const String& t)
{
    const float s = sc();
    g.setFont (font (2, 10 * s).withExtraKerningFactor (0.06f));
    printText (g, t, R (cx - 70, y, 140, 14), Justification::centred, cDim);
}

void PreMixEditor::paintSeg (Graphics& g, float cx, float y, const StringArray& opts, int sel, const String& label, float w)
{
    const float s = sc();
    const int n = opts.size();
    g.setColour (cText);
    g.setFont (font (2, 12 * s).withExtraKerningFactor (0.08f));
    g.drawText (label, R (cx - 100, y - 24, 200, 16), Justification::centred, false);
    const auto all = R (cx - w * n * 0.5f, y, w * n, 30);
    g.setColour (cSegBg);
    g.fillRoundedRectangle (all, 6 * s);
    ColourGradient edge (Colours::white.withAlpha (0.22f), all.getX(), all.getY(), cSegBorder.withAlpha (0.5f), all.getX() + all.getHeight(), all.getBottom(), false);
    g.setGradientFill (edge);
    g.drawRoundedRectangle (all.reduced (0.5f), 6 * s, 1.0f);
    for (int i = 0; i < n; ++i)
    {
        const auto r = segRect (cx, y, n, w, i);
        if (i == sel)
        {
            g.setColour (cAccent.withAlpha (0.35f * glow()));
            g.fillRoundedRectangle (r.reduced (1 * s), 5 * s);
            g.setColour (cAccent);
            g.fillRoundedRectangle (r.reduced (3 * s), 4 * s);
        }
        else if (i > 0 && i - 1 != sel)
        {
            g.setColour (cSegBorder.withAlpha (0.7f));
            g.fillRect (Rectangle<float> (r.getX() - 0.5f * s, r.getY() + 8 * s, 1.0f * s, r.getHeight() - 16 * s));
        }
        g.setColour (i == sel ? Colour (0xff140c02) : cDim);
        g.setFont (font (2, 11.5f * s));
        g.drawText (opts[i], r, Justification::centred, false);
    }
}

void PreMixEditor::paintButton (Graphics& g, Rectangle<float> r, const String& t, bool on)
{
    const float s = sc();
    if (on)
    {
        g.setColour (cAccent.withAlpha (0.30f * glow()));
        g.fillRoundedRectangle (r.expanded (3 * s), 8 * s);
    }
    // bouton bombé : plus clair en haut à gauche (lumière à 45°), arête claire du côté de la lumière
    const Colour base = on ? cAccent : Colour (0xff1d2026);
    ColourGradient body (base.brighter (on ? 0.12f : 0.25f), r.getX(), r.getY(), base.darker (on ? 0.18f : 0.45f), r.getX() + r.getHeight(), r.getBottom(), false);
    g.setGradientFill (body);
    g.fillRoundedRectangle (r, 6 * s);
    ColourGradient edge (Colours::white.withAlpha (on ? 0.45f : 0.25f), r.getX(), r.getY(), Colours::black.withAlpha (0.5f), r.getX() + r.getHeight(), r.getBottom(), false);
    g.setGradientFill (edge);
    g.drawRoundedRectangle (r.reduced (0.5f), 6 * s, 1.0f);
    g.setColour (on ? Colour (0xff140c02) : cText);
    g.setFont (font (2, 12 * s));
    g.drawText (t, r, Justification::centred, false);
}

void PreMixEditor::paintVu (Graphics& g)
{
    const float s = sc();
    const auto v = vuRect();
    // boîtier : métal sombre éclairé du haut à gauche, arête claire côté lumière
    {
        const auto b = v.expanded (10 * s);
        ColourGradient body (Colour (0xff23262c), b.getX(), b.getY(), Colour (0xff0c0d10), b.getX() + b.getHeight(), b.getBottom(), false);
        g.setGradientFill (body);
        g.fillRoundedRectangle (b, 10 * s);
        ColourGradient edge (Colours::white.withAlpha (0.30f), b.getX(), b.getY(), Colours::black.withAlpha (0.6f), b.getX() + b.getHeight(), b.getBottom(), false);
        g.setGradientFill (edge);
        g.drawRoundedRectangle (b.reduced (0.6f), 10 * s, 1.2f * jmax (1.0f, s));
    }
    // cadran crème rétroéclairé (lampe ambrée derrière le cadran, en bas au centre)
    const float lit = (0.35f + 0.65f * powerLed) * (0.70f + 0.30f * glow());
    {
        const Colour face (0xffe9d3a4), edge (0xff8a6534);
        g.setColour (edge.darker (0.6f).interpolatedWith (edge, lit));
        g.fillRoundedRectangle (v, 6 * s);
        ColourGradient bl (face.withMultipliedBrightness (0.55f + 0.45f * lit), v.getCentreX(), v.getBottom() - v.getHeight() * 0.05f,
                           edge.withMultipliedBrightness (0.55f + 0.45f * lit), v.getCentreX(), v.getY() - v.getHeight() * 0.55f, true);
        g.setGradientFill (bl);
        g.fillRoundedRectangle (v, 6 * s);
        // vignettage aux bords
        ColourGradient vg (Colours::transparentBlack, v.getCentreX(), v.getCentreY(), Colours::black.withAlpha (0.28f), v.getX(), v.getY(), true);
        g.setGradientFill (vg);
        g.fillRoundedRectangle (v, 6 * s);
    }
    g.saveState();
    g.reduceClipRegion (v.toNearestInt());
    const Point<float> c (v.getCentreX(), v.getY() + v.getHeight() * 1.18f);
    const float R0 = v.getHeight() * 0.98f;
    auto ang = [] (float db) { return MathConstants<float>::pi / 180.0f * (-44.0f + 88.0f * vuPos (db)); };
    auto P = [&] (float a, float rad) { return c + Point<float> (std::sin (a), -std::cos (a)) * rad; };
    Path arc;
    arc.addCentredArc (c.x, c.y, R0, R0, 0.0f, ang (-20.0f), ang (0.0f), true);
    g.setColour (cVuInk.withAlpha (0.9f));
    g.strokePath (arc, PathStrokeType (2.0f * s));
    Path red;
    red.addCentredArc (c.x, c.y, R0 + 3 * s, R0 + 3 * s, 0.0f, ang (0.0f), ang (3.0f), true);
    g.setColour (cVuRed);
    g.strokePath (red, PathStrokeType (6.0f * s));
    for (float db : { -20.0f, -10.0f, -7.0f, -5.0f, -3.0f, -2.0f, -1.0f, 0.0f, 1.0f, 2.0f, 3.0f })
    {
        const float a = ang (db);
        const Colour col = db > 0 ? cVuRed : cVuInk;
        g.setColour (col);
        g.drawLine (Line<float> (P (a, R0), P (a, R0 + 12 * s)), 1.6f * s);
        g.setFont (font (1, 12 * s));
        const String t = db > 0 ? "+" + String ((int) db) : db == 0 ? String ("0") : String ((int) -db);
        g.drawText (t, Rectangle<float> (30 * s, 16 * s).withCentre (P (a, R0 + 26 * s)), Justification::centred, false);
    }
    for (float db = -19.0f; db <= 3.0f; db += 1.0f)
    {
        if (db < -10.0f && (int) db % 5 != 0) continue;
        g.setColour (cVuInk.withAlpha (0.55f));
        g.drawLine (Line<float> (P (ang (db), R0), P (ang (db), R0 + 6 * s)), 1.0f * s);
    }
    g.setColour (cVuInk);
    g.setFont (font (2, 20 * s));
    g.drawText ("VU", R (632, 316, 60, 24), Justification::centredLeft, false);
    g.setFont (font (1, 10 * s).withExtraKerningFactor (0.06f));
    g.setColour (cVuInk.withAlpha (0.8f));
    const String model = String (pm::modelName ((int) proc.pModel->load())).toUpperCase();
    g.drawText (model, R (800, 304, 168, 16), Justification::centredRight, false);
    g.drawText (proc.meterMode.load() == 0 ? "INPUT" : "OUTPUT", R (800, 320, 168, 16), Justification::centredRight, false);
    // aiguille noire (ombre portée vers le bas à droite)
    const float a = ang (vuDb);
    const auto tip = P (a, R0 + 8 * s);
    const float yc = v.getBottom() - 28 * s;
    const float k = (c.y - yc) / (c.y - tip.y);
    const Point<float> base (c.x + (tip.x - c.x) * k, yc);
    g.setColour (Colours::black.withAlpha (0.28f));
    g.drawLine (Line<float> (base.translated (3 * s, 3 * s), tip.translated (3 * s, 3 * s)), 2.2f * s);
    g.setColour (Colour (0xff15110c));
    g.drawLine (Line<float> (base, tip), 1.8f * s);
    // cache du pivot
    Path cap; cap.addRoundedRectangle (c.x - 46 * s, v.getBottom() - 30 * s, 92 * s, 30 * s, 6 * s, 6 * s, true, true, false, false);
    g.setColour (Colour (0xff141619));
    g.fillPath (cap);
    g.setColour (Colours::white.withAlpha (0.08f));
    g.drawLine (c.x - 40 * s, v.getBottom() - 29.5f * s, c.x + 40 * s, v.getBottom() - 29.5f * s, 1.0f);
    // vitre : léger reflet en diagonale (lumière en haut à gauche)
    Path glass; glass.addQuadrilateral (v.getX(), v.getY(), v.getX() + v.getWidth() * 0.45f, v.getY(), v.getX() + v.getWidth() * 0.2f, v.getBottom(), v.getX(), v.getBottom());
    g.setColour (Colours::white.withAlpha (0.06f));
    g.fillPath (glass);
    // ombre intérieure du cadre
    g.setColour (Colours::black.withAlpha (0.35f));
    g.drawRoundedRectangle (v.translated (1.5f * s, 1.5f * s), 6 * s, 3.0f * s);
    g.restoreState();
}

// ombre portée douce, lumière à 45° en haut à gauche : décalage identique en x et en y vers le bas à droite.
// Deux couches : ombre de contact (courte, dense) et ombre portée (longue, diffuse).
void PreMixEditor::castShadow (Graphics& g, const Path& p, float lift) const
{
    const float s = sc();
    auto layer = [&] (float radius, float off, float alpha)
    {
        const int o = jmax (1, (int) std::round (off * s));
        DropShadow (Colours::black.withAlpha (alpha), jmax (1, (int) std::round (radius * s)), { o, o }).drawForPath (g, p);
    };
    // occlusion ambiante : assombrissement tout autour de la pièce, sans décalage (la façade reçoit
    // moins de lumière au pied de chaque élément), puis ombre de contact et ombre portée à 45°
    auto ao = [&] (float radius, float alpha)
    {
        DropShadow (Colours::black.withAlpha (alpha), jmax (1, (int) std::round (radius * s)), { 0, 0 }).drawForPath (g, p);
    };
    ao (14.0f * lift, 0.55f);
    ao (5.0f * lift, 0.65f);
    layer (3.0f * lift, 1.6f * lift, 0.70f);
    layer (13.0f * lift, 7.0f * lift, 0.70f);
}

// texte sérigraphié : légère ombre portée à 45° pour le détacher du métal
void PreMixEditor::printText (Graphics& g, const String& t, Rectangle<float> r, Justification j, Colour c) const
{
    const float o = jmax (1.0f, 1.1f * sc());
    g.setColour (Colours::black.withAlpha (0.62f * c.getFloatAlpha()));
    g.drawText (t, r.translated (o, o), j, false);
    g.setColour (c);
    g.drawText (t, r, j, false);
}

static Path roundRect (Rectangle<float> r, float c) { Path p; p.addRoundedRectangle (r, c); return p; }
static Path disc (Point<float> c, float d) { Path p; p.addEllipse (Rectangle<float> (d, d).withCentre (c)); return p; }

// couche fixe : métal, lumière, oreilles, inscriptions, graduations et ombres portées des éléments
void PreMixEditor::paintStatic (Graphics& g, bool withShadows)
{
    const float s = sc();
    const auto rack = R (0, 0, 1600, 500);
    g.setTiledImageFill (brushed, 0, 0, 1.0f);
    g.fillRect (rack);
    paintLight (g, rack);
    // oreilles de rack (sans vis) : lumières creusées, ombre du côté de la lumière
    for (float ex : { 0.0f, 1554.0f })
    {
        g.setColour (Colours::black.withAlpha (0.22f));
        g.fillRect (R (ex, 0, 46, 500));
        for (float yy : { 70.0f, 430.0f })
        {
            const auto h = R (ex + 14, yy - 18, 18, 36);
            g.setColour (Colour (0xff050607));
            g.fillRoundedRectangle (h, 9 * s);
            g.setColour (Colours::black.withAlpha (0.7f));
            g.drawRoundedRectangle (h.translated (1.0f * s, 1.0f * s).reduced (1.0f * s), 8 * s, 2.0f * s);
            g.setColour (Colours::white.withAlpha (0.14f));
            g.drawRoundedRectangle (h.translated (0.8f * s, 0.8f * s), 9 * s, 1.0f);
        }
    }
    g.setColour (Colour (0xff0d0e10)); g.fillRect (R (45, 0, 2, 500)); g.fillRect (R (1553, 0, 2, 500));
    g.setColour (Colour (0xff5a606b)); g.fillRect (R (47, 0, 1, 500)); g.fillRect (R (1555, 0, 1, 500));

    // en-tête : nom, sous-titre, logo
    g.setFont (font (2, 34 * s));
    printText (g, "PreMix", R (80, 22, 300, 44), Justification::centredLeft, cTextHi);
    g.setFont (font (1, 12 * s).withExtraKerningFactor (0.1f));
    printText (g, "ANALOG & DIGITAL CONSOLE PREAMP", R (80, 66, 400, 18), Justification::centredLeft, cDim);
    if (auto* lg = logo.get())
    {
        const auto lr = R (1270, 38, 250, 22);
        if (withShadows)
        {
            Image li (Image::ARGB, jmax (1, (int) lr.getWidth()), jmax (1, (int) lr.getHeight()), true);
            { Graphics lg2 (li); lg->drawWithin (lg2, li.getBounds().toFloat(), RectanglePlacement::xRight | RectanglePlacement::yMid, 1.0f); }
            g.setColour (Colours::black.withAlpha (0.6f));
            g.drawImageAt (li.convertedToFormat (Image::SingleChannel), (int) (lr.getX() + 1.1f * s), (int) (lr.getY() + 1.1f * s), true);
        }
        lg->drawWithin (g, lr, RectanglePlacement::xRight | RectanglePlacement::yMid, 0.95f);
    }
    // filet gravé sous l'en-tête (creux : bord sombre en haut, arête claire en bas)
    g.setColour (Colour (0xff0b0c0e)); g.fillRect (R (80, 100, 1440, 1));
    g.setColour (Colour (0xff59606b)); g.fillRect (R (80, 101, 1440, 1));

    // ombres portées des éléments posés sur la façade
    if (withShadows)
    {
        const auto v = vuRect().expanded (10 * s);
        castShadow (g, roundRect (v, 10 * s), 1.8f);
        castShadow (g, roundRect (pill().expanded (1.0f), pill().getHeight() * 0.5f), 0.9f);
        for (auto r : { autoRect(), osRect(), xfmrRect() }) castShadow (g, roundRect (r, 6 * s), 0.8f);
        castShadow (g, roundRect (R (kConsoleCx - kConsoleW * 3.0f, kConsoleY, kConsoleW * 6.0f, 30), 6 * s), 0.8f);
        castShadow (g, roundRect (R (kModeCx - kModeW, kModeY, kModeW * 2.0f, 30), 6 * s), 0.8f);
        for (auto c : { Point<float> (112 * s, 170 * s), Point<float> (1488 * s, 170 * s) }) castShadow (g, disc (c, 17 * s), 0.6f);
    }

    // graduations et noms des potards
    const StringArray dbLabels { "-24", "-16", "-8", "0", "+8", "+16", "+24" };
    paintScale (g, { 290 * s, 260 * s }, 92, 13, dbLabels, 2);
    paintScale (g, { 1310 * s, 260 * s }, 92, 13, dbLabels, 2);
    for (auto x : { 440.0f, 530.0f, 1070.0f, 1160.0f }) paintScale (g, { x * s, 420 * s }, 30, 11, {}, 5);
    g.setFont (font (2, 15 * s).withExtraKerningFactor (0.06f));
    printText (g, "INPUT", R (190, 396, 200, 20), Justification::centred, cTextHi);
    printText (g, "OUTPUT", R (1210, 396, 200, 20), Justification::centred, cTextHi);
    g.setFont (font (2, 12 * s).withExtraKerningFactor (0.06f));
    printText (g, "HPF", R (390, 468, 100, 16), Justification::centred, cText);
    printText (g, "LOW", R (480, 468, 100, 16), Justification::centred, cText);
    printText (g, "HIGH", R (1020, 468, 100, 16), Justification::centred, cText);
    printText (g, "MIX", R (1110, 468, 100, 16), Justification::centred, cText);
    g.setFont (font (2, 12 * s).withExtraKerningFactor (0.08f));
    printText (g, "CONSOLE", R (kConsoleCx - 100, kConsoleY - 24, 200, 16), Justification::centred, cText);
    g.setFont (font (2, 11 * s).withExtraKerningFactor (0.06f));
    printText (g, "POWER", R (62, 190, 100, 16), Justification::centred, cText);
    printText (g, "DRIVE", R (1438, 190, 100, 16), Justification::centred, cText);
    paintColumnLabel (g, 112, 274, "GAIN");
    paintColumnLabel (g, 112, 384, "OVERSAMPLE");
    paintColumnLabel (g, kModeCx, 274, "MODE");
    paintColumnLabel (g, 1488, 384, "TRANSFORMER");
}

// couche qui bouge : pastille de presets, VU, sélecteurs, boutons, voyants
void PreMixEditor::paintRack (Graphics& g)
{
    const float s = sc();
    // barre de presets / ligne d'état (même pastille)
    {
        const auto p = pill();
        g.setColour (Colour (0xff050608));
        g.fillRoundedRectangle (p.expanded (1.0f), p.getHeight() * 0.5f + 1.0f);
        ColourGradient face (Colour (0xff15181d), p.getX(), p.getY(), Colour (0xff07080a), p.getX(), p.getBottom(), false);
        g.setGradientFill (face);
        g.fillRoundedRectangle (p, p.getHeight() * 0.5f);
        g.setColour (Colour (0xff4a505b));
        g.drawRoundedRectangle (p.reduced (0.5f), p.getHeight() * 0.5f, 1.0f);
        const float a = 1.0f - statusAlpha;
        g.setFont (font (1, 22 * s));
        if (a > 0.01f)
        {
            g.setColour (cTextHi.withAlpha (a));
            const String name = proc.presetName + (proc.presetDirty.load() ? " *" : "");
            g.drawFittedText (name, p.reduced (34 * s, 0).toNearestInt(), Justification::centred, 1, 0.8f);
            for (int side = 0; side < 2; ++side)
            {
                const auto r = side == 0 ? pillPrev() : pillNext();
                const bool hl = hoverZone == (side == 0 ? 1 : 2);
                Path t;
                const float cx = r.getCentreX() + (side == 0 ? 3.0f : -3.0f) * s, cy = r.getCentreY(), h = 5.5f * s;
                if (side == 0) t.addTriangle (cx + h * 0.6f, cy - h, cx + h * 0.6f, cy + h, cx - h * 0.8f, cy);
                else           t.addTriangle (cx - h * 0.6f, cy - h, cx - h * 0.6f, cy + h, cx + h * 0.8f, cy);
                g.setColour ((hl ? Colours::white : cText.withAlpha (0.7f)).withMultipliedAlpha (a));
                g.fillPath (t);
            }
        }
        if (statusAlpha > 0.01f)
        {
            g.setColour (cAccent.brighter (0.2f).withAlpha (statusAlpha));
            nhstatus::draw (g, status, p.reduced (p.getHeight() * 0.5f, 0), Justification::centred);   // chiffres à chasse fixe
        }
    }

    paintVu (g);
    paintSeg (g, kConsoleCx, kConsoleY, { "TUBE", "TRANS", "OP-AMP", "NEVE VR", "SSL G", "DIGITAL" }, (int) proc.pModel->load(), "", kConsoleW);
    paintLed (g, { 112 * s, 170 * s }, powerLed);
    paintLed (g, { 1488 * s, 170 * s }, heatLed);
    paintButton (g, autoRect(), "AUTO", proc.pAuto->load() > 0.5f);
    paintButton (g, osRect(), String (jmax (2, proc.osFactorShown.load())) + "x OS", proc.pOs->load() > 0.5f);
    paintSeg (g, kModeCx, kModeY, { "TRACK", "BUS" }, proc.pBus->load() > 0.5f ? 1 : 0, "", kModeW);
    paintButton (g, xfmrRect(), "XFMR", proc.pXfmr->load() > 0.5f);
}

// cache de la couche fixe, à la résolution physique de l'écran (reconstruit par le timer seulement)
void PreMixEditor::buildStatic (float physicalScale)
{
    const int w = getWidth(), h = getHeight();
    if (w <= 0 || h <= 0) return;
    const float ps = jlimit (1.0f, 4.0f, physicalScale);
    Image img (Image::RGB, (int) std::ceil (w * ps), (int) std::ceil (h * ps), true);
    {
        Graphics gi (img);
        gi.addTransform (AffineTransform::scale (ps));
        gi.fillAll (Colour (0xff15171a));
        paintStatic (gi, true);
    }
    staticImg = img; staticW = w; staticH = h; staticScale = ps;
}

void PreMixEditor::paint (Graphics& g)
{
    lastPaint = nowS(); pendingSince = 0;
    g.fillAll (Colour (0xff15171a));
    if (staticImg.isValid() && staticW == getWidth() && staticH == getHeight())
        g.drawImage (staticImg, getLocalBounds().toFloat());
    else
        paintStatic (g, false);                // en attendant le cache (quelques images) : sans ombres
    paintRack (g);
}

//------------------------------------------------------------------ souris
void PreMixEditor::mouseMove (const MouseEvent& e)
{
    const int z = pillPrev().contains (e.position) ? 1 : pillNext().contains (e.position) ? 2 : 0;
    if (z != hoverZone) { hoverZone = z; repaint (pill().expanded (4).toNearestInt()); }
}

void PreMixEditor::toggleParam (const char* id)
{
    if (auto* p = proc.apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f);
        p->endChangeGesture();
        proc.presetDirty = true;
    }
}

void PreMixEditor::setChoice (const char* id, int index)
{
    proc.setParam (id, (float) index);
    proc.presetDirty = true;
    repaint();
}

void PreMixEditor::mouseDown (const MouseEvent& e)
{
    const auto p = e.position;
    // clic droit sur un réglage de la façade : menu MIDI de ce réglage ; ailleurs : menu général
    if (e.mods.isPopupMenu())
    {
        for (int i = 0; i < pm::numModels; ++i) if (segRect (kConsoleCx, kConsoleY, pm::numModels, kConsoleW, i).contains (p)) { showParamMidiMenu (proc.apvts.getParameter ("model")); return; }
        for (int i = 0; i < 2; ++i) if (segRect (kModeCx, kModeY, 2, kModeW, i).contains (p)) { showParamMidiMenu (proc.apvts.getParameter ("bus")); return; }
        if (xfmrRect().contains (p)) { showParamMidiMenu (proc.apvts.getParameter ("xfmr")); return; }
        if (autoRect().contains (p)) { showParamMidiMenu (proc.apvts.getParameter ("autogain")); return; }
        if (powerRect().contains (p)) { showParamMidiMenu (proc.apvts.getParameter ("power")); return; }
        showMainMenu();
        return;
    }
    if (pill().contains (p))
    {
        if (statusAlpha > 0.05f) { statusTime = -10.0; return; }
        if (pillPrev().contains (p)) prevNextPreset (-1);
        else if (pillNext().contains (p)) prevNextPreset (1);
        else
        {
            PopupMenu m; m.setLookAndFeel (&menuLnf);
            PmMenu::addHeader (m, fonts, PmMenu::icoPreset, cAccent, "Presets", proc.presetName);
            const auto& fp = PreMixProcessor::factoryPresets();
            for (int i = 0; i < (int) fp.size(); ++i)
                m.addItem (i + 1, fp[(size_t) i].name, true, proc.currentPreset.load() == i && ! proc.presetDirty.load());
            m.addSeparator();
            m.addItem (900, "Save preset...");
            m.addItem (901, "Load preset...");
            m.showMenuAsync (PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (pill().toNearestInt())), [this] (int r)
            {
                if (r >= 1 && r < 900) proc.loadFactoryPreset (r - 1);
                else if (r == 900) savePreset();
                else if (r == 901) loadPreset();
                repaint();
            });
        }
        return;
    }
    if (powerRect().contains (p)) { toggleParam ("power"); return; }
    if (autoRect().contains (p))  { toggleParam ("autogain"); repaint(); return; }
    if (osRect().contains (p))    { toggleParam ("os"); repaint(); return; }
    if (xfmrRect().contains (p))  { toggleParam ("xfmr"); repaint(); return; }
    if (vuRect().contains (p))    { proc.meterMode = proc.meterMode.load() == 0 ? 1 : 0; repaint(); return; }
    for (int i = 0; i < pm::numModels; ++i)
        if (segRect (kConsoleCx, kConsoleY, pm::numModels, kConsoleW, i).contains (p)) { setChoice ("model", i); return; }
    for (int i = 0; i < 2; ++i)
        if (segRect (kModeCx, kModeY, 2, kModeW, i).contains (p)) { setChoice ("bus", i); return; }
}

void PreMixEditor::prevNextPreset (int dir)
{
    const int n = (int) PreMixProcessor::factoryPresets().size();
    const int cur = proc.currentPreset.load();
    proc.loadFactoryPreset (((cur < 0 ? 0 : cur) + dir + n) % n);
    repaint();
}

static File presetFolder()
{
    auto f = File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("Nine Hands DSP").getChildFile ("PreMix");
    f.createDirectory();
    return f;
}

void PreMixEditor::savePreset()
{
    chooser = std::make_unique<FileChooser> ("Save PreMix preset", presetFolder().getChildFile (proc.presetName + ".premix"), "*.premix");
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
                          [this] (const FileChooser& fc)
    {
        auto f = fc.getResult();
        if (f == File()) return;
        f = f.withFileExtension ("premix");
        if (auto xml = proc.savePresetTree().createXml()) xml->writeTo (f);
        proc.presetName = f.getFileNameWithoutExtension();
        proc.presetDirty = false; proc.currentPreset = -1;
        repaint();
    });
}

void PreMixEditor::loadPreset()
{
    chooser = std::make_unique<FileChooser> ("Load PreMix preset", presetFolder(), "*.premix");
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this] (const FileChooser& fc)
    {
        const auto f = fc.getResult();
        if (! f.existsAsFile()) return;
        if (auto xml = XmlDocument::parse (f))
            proc.loadPresetTree (ValueTree::fromXml (*xml), f.getFileNameWithoutExtension());
        repaint();
    });
}

void PreMixEditor::showStatus (const String& s) { status = s; statusTime = nowS(); }

//------------------------------------------------------------------ menus (toujours ouverts là où on clique)
void PreMixEditor::showParamMidiMenu (RangedAudioParameter* p)
{
    auto* wp = dynamic_cast<AudioProcessorParameterWithID*> (p);
    if (wp == nullptr) return;
    const int pi = proc.paramIndexOf (wp->paramID);
    if (pi < 0) return;
    const int cc = proc.ccForParam (pi);
    const String name = p->getName (40);
    PopupMenu m; m.setLookAndFeel (&menuLnf);
    PmMenu::addHeader (m, fonts, PmMenu::icoMidi, cAccent, name, cc >= 0 ? "MIDI: CC " + String (cc) : String ("MIDI: not assigned"));
    m.addItem (1, "MIDI Learn: " + name, true, proc.learnParam.load() == pi);
    m.addItem (2, "Clear MIDI: " + name, cc >= 0);
    m.addItem (3, "Cancel MIDI learn", proc.learnParam.load() >= 0);
    m.showMenuAsync (PopupMenu::Options().withMousePosition(), [this, pi] (int r)
    {
        if (r == 1) proc.learnParam = pi;
        else if (r == 2) proc.clearMidiFor (pi);
        else if (r == 3) proc.learnParam = -1;
    });
}

static const char* const kMidiIds[] = { "input", "output", "model", "bus", "xfmr", "hpf", "low", "high", "mix", "autogain", "power" };
static constexpr int kNumMidiIds = (int) (sizeof (kMidiIds) / sizeof (kMidiIds[0]));

PopupMenu PreMixEditor::buildContextMenu()
{
    PopupMenu m; m.setLookAndFeel (&menuLnf);
    PmMenu::addHeader (m, fonts, PmMenu::icoEq, cAccent, "PreMix", "Console preamp  v" + String (JucePlugin_VersionString));
    PopupMenu fact, settings, console, meter, midi, size, gl;
    const auto& fp = PreMixProcessor::factoryPresets();
    for (int i = 0; i < (int) fp.size(); ++i) fact.addItem (1 + i, fp[(size_t) i].name, true, proc.currentPreset.load() == i && ! proc.presetDirty.load());
    m.addSubMenu ("Factory presets", fact);
    m.addItem (90, "Load user preset...");
    m.addItem (91, "Save user preset...");
    m.addSeparator();
    for (int i = 0; i < pm::numModels; ++i) console.addItem (150 + i, pm::modelName (i), true, (int) proc.pModel->load() == i);
    settings.addSubMenu ("Console", console);
    settings.addItem (100, "Bus mode", true, proc.pBus->load() > 0.5f);
    settings.addItem (101, "Transformer (XFMR)", true, proc.pXfmr->load() > 0.5f);
    settings.addItem (102, "Auto gain (output follows input)", true, proc.pAuto->load() > 0.5f);
    settings.addItem (103, "Oversampling 4x", true, proc.pOs->load() > 0.5f);
    meter.addItem (120, "Input", true, proc.meterMode.load() == 0);
    meter.addItem (121, "Output", true, proc.meterMode.load() == 1);
    settings.addSubMenu ("Meter", meter);
    m.addSubMenu ("Settings", settings);
    m.addSeparator();
    midi.addSectionHeader ("MIDI LEARN");
    for (int i = 0; i < kNumMidiIds; ++i)
    {
        const int pi = proc.paramIndexOf (kMidiIds[i]);
        const int cc = proc.ccForParam (pi);
        midi.addItem (200 + i, "Learn: " + proc.getParameters()[pi]->getName (40) + (cc >= 0 ? "  (CC " + String (cc) + ")" : String ("  (not assigned)")), true, proc.learnParam.load() == pi);
    }
    midi.addSeparator();
    midi.addItem (250, "Cancel MIDI learn", proc.learnParam.load() >= 0);
    midi.addItem (251, "Clear all MIDI assignments");
    m.addSubMenu ("MIDI", midi);
    m.addSeparator();
    static const char* sz[3] = { "60 %", "75 %", "100 %" };
    const int defSz = nhsize::defaultIndex ("PreMix", 3);
    const int cur = nhsize::openIndex ("PreMix", proc.uiSizeIdx.load(), 3);
    PopupMenu defSizes;
    for (int i = 0; i < 3; ++i)
    {
        size.addItem (130 + i, String (sz[i]) + (i == defSz ? "  (default)" : ""), true, cur == i);
        defSizes.addItem (nhsize::idDefault + i, sz[i], true, i == defSz);
    }
    size.addSeparator();
    size.addSubMenu ("Default size", defSizes);     // taille des nouvelles fenêtres, commune à toutes les instances
    m.addSubMenu ("Plugin size", size);
    for (int i = 0; i < 4; ++i) gl.addItem (140 + i, "Glow " + String ((i + 1) * 25) + " %" + (i == 3 ? "  (default)" : ""), true, proc.glowIdx.load() == i);
    m.addSubMenu ("Glow intensity", gl);
    return m;
}

void PreMixEditor::showMainMenu()
{
    buildContextMenu().showMenuAsync (PopupMenu::Options().withMousePosition(), [this] (int r) { handleMainMenu (r); });
}

void PreMixEditor::handleMainMenu (int r)
{
    if (r >= 1 && r < 90) proc.loadFactoryPreset (r - 1);
    else if (r == 90) loadPreset();
    else if (r == 91) savePreset();
    else if (r == 100) toggleParam ("bus");
    else if (r == 101) toggleParam ("xfmr");
    else if (r == 102) toggleParam ("autogain");
    else if (r == 103) toggleParam ("os");
    else if (r >= 150 && r < 150 + pm::numModels) setChoice ("model", r - 150);
    else if (r == 120 || r == 121) proc.meterMode = r - 120;
    else if (r >= 200 && r < 200 + kNumMidiIds) proc.learnParam = proc.paramIndexOf (kMidiIds[r - 200]);
    else if (r == 250) proc.learnParam = -1;
    else if (r == 251) { for (auto& x : proc.ccMap) x = -1; proc.learnParam = -1; }
    else if (r >= 130 && r < 133) { proc.uiSizeIdx = r - 130; setScaleIndex (r - 130); }
    else if (r >= nhsize::idDefault && r < nhsize::idDefault + 3) { nhsize::setDefaultIndex ("PreMix", r - nhsize::idDefault); proc.uiSizeIdx = -1; setScaleIndex (r - nhsize::idDefault); }
    else if (r >= 140 && r < 144) { proc.glowIdx = r - 140; showStatus ("GLOW  " + String ((r - 139) * 25) + " %"); }
    repaint();
}

//------------------------------------------------------------------ anti-gel v2
void PreMixEditor::useSoftwareRenderer()
{
    auto* peer = getPeer();
    if ((void*) peer != lastPeer) { lastPeer = (void*) peer; repaint(); }
    lastRendererCheck = nowS();
   #if JUCE_WINDOWS
    if (peer != nullptr)
    {
        int sw = peer->getAvailableRenderingEngines().indexOf ("Software Renderer");
        if (sw < 0) sw = 0;
        if (peer->getCurrentRenderingEngine() != sw) peer->setCurrentRenderingEngine (sw);
    }
   #endif
}

void PreMixEditor::trackHostWindow()
{
    if (auto* peer = getPeer())
    {
        void* handle = peer->getNativeHandle();
        const float H = kRackH;
        if (handle != nullptr && ! hostLock.isAttachedTo (handle))
        {
            Component::SafePointer<Component> top (&peer->getComponent());
            hostLock.attach (handle, [top] { return top != nullptr ? top->getWidth() : 0; });
            hostLock.setMinimumSize ((int) std::round (kRefW * kDefaultScale), (int) std::round (H * kDefaultScale));
            hostLock.setMaximumSize ((int) std::round (kRefW * kMaxScale), (int) std::round (H * kMaxScale));
            hostLock.enforceNow();
        }
        if (getWidth() < (int) (kRefW * kDefaultScale) - 2) hostLock.enforceNow();
    }
    else hostLock.detach();
}

void PreMixEditor::parentHierarchyChanged() { useSoftwareRenderer(); trackHostWindow(); }
void PreMixEditor::visibilityChanged()      { useSoftwareRenderer(); if (isShowing()) repaint(); }

void PreMixEditor::askRepaint (Rectangle<int> r)
{
    if (pendingSince <= 0.0) pendingSince = nowS();
    repaint (r);
}

//------------------------------------------------------------------ 30 Hz
void PreMixEditor::timerCallback()
{
    const double t = nowS();
    if ((void*) getPeer() != lastPeer || t - lastRendererCheck > 1.0) { useSoftwareRenderer(); trackHostWindow(); }
    if (pendingSince > 0.0 && t - pendingSince > 1.5 && isShowing())                 // chien de garde
    {
        lastPeer = nullptr; useSoftwareRenderer(); repaint(); pendingSince = 0.0;
    }

    // réglages qui bougent (souris, automation, MIDI) -> ligne d'état
    auto& params = proc.getParameters();
    bool facadeChanged = false;
    for (int i = 0; i < params.size() && i < (int) lastParamValues.size(); ++i)
    {
        const float v = params[i]->getValue();
        if (std::abs (v - lastParamValues[(size_t) i]) > 0.0005f)
        {
            lastParamValues[(size_t) i] = v;
            showStatus (params[i]->getName (40).toUpperCase() + "   " + params[i]->getCurrentValueAsText());
            facadeChanged = true;
        }
    }
    if (facadeChanged) repaint();
    if (proc.meterMode.load() != lastMeter || proc.glowIdx.load() != lastGlow)
    {
        lastMeter = proc.meterMode.load(); lastGlow = proc.glowIdx.load();
        repaint();
    }

    // MIDI Learn
    const int lp = proc.learnParam.load();
    if (lp >= 0) showStatus ("MIDI LEARN  " + params[lp]->getName (40));
    const int ll = proc.lastLearnedCc.exchange (-1);
    if (ll >= 0)
    {
        const int pi = proc.ccMap[ll].load();
        if (pi >= 0) showStatus ("CC " + String (ll) + "  " + params[pi]->getName (40));
    }

    // VU : 0 VU = -18 dBFS (sinus), ballistique ~300 ms
    {
        const float rms = proc.meterMode.load() == 0 ? proc.inRms.load() : proc.outRms.load();
        const float target = Decibels::gainToDecibels (rms * 1.41421356f, -60.0f) + 18.0f;
        vuDb += (target - vuDb) * 0.30f;
        if (std::abs (vuDb - drawnVu) > 0.02f) { drawnVu = vuDb; askRepaint (vuRect().expanded (4).toNearestInt()); }
    }

    // fondus : ligne d'état, voyants
    const float target = (t - statusTime < 2.5) ? 1.0f : 0.0f;
    const float na = target > statusAlpha ? jmin (target, statusAlpha + 0.28f) : jmax (target, statusAlpha - 0.11f);   // immobile une fois arrivé (sinon 100 / 89 % à chaque image = scintillement)
    if (std::abs (na - statusAlpha) > 0.001f || (na > 0.0f && status != lastStatusDrawn)) { statusAlpha = na; lastStatusDrawn = status; askRepaint (pill().expanded (4).toNearestInt()); }
    const bool pw = proc.pPower->load() > 0.5f;
    const float pl = pw ? jmin (1.0f, powerLed + 0.45f) : jmax (0.0f, powerLed - 0.28f);
    if (std::abs (pl - powerLed) > 0.001f) { powerLed = pl; askRepaint (R (60, 120, 104, 100).toNearestInt()); askRepaint (vuRect().expanded (4).toNearestInt()); }
    // DRIVE : s'allume quand le préampli est poussé (montée 0,45, retombée lente)
    const float ht = pw ? proc.heat.load() : 0.0f;
    const float hl = ht > heatLed ? heatLed + (ht - heatLed) * 0.45f : heatLed + (ht - heatLed) * 0.12f;
    if (std::abs (hl - heatLed) > 0.004f) { heatLed = hl; askRepaint (R (1436, 120, 104, 100).toNearestInt()); }

    for (auto* k : { &inKnob, &outKnob, &hpfKnob, &lowKnob, &highKnob, &mixKnob }) k->tick();

    // couche fixe (métal, inscriptions, ombres) : reconstruite quelques images après un changement
    // de taille ou d'échelle d'écran, jamais dans paint()
    if (t - lastScaleCheck > 0.25)
    {
        lastScaleCheck = t;
        physScale = jmax (1.0f, (float) Component::getApproximateScaleFactorForComponent (this));
    }
    if (staticW != getWidth() || staticH != getHeight() || std::abs (staticScale - physScale) > 0.01f)
    {
        if (++staticSettle >= 3) { staticSettle = 0; buildStatic (physScale); repaint(); }
    }
    else staticSettle = 0;
    pills.update();
}
