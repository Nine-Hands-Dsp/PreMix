#include "PluginEditor.h"
#include "BinaryData.h"

using namespace juce;
using namespace PmUi;

//==============================================================================
namespace
{
    const Colour cAccent (0xff1679db);              // bleu du design (jauges, LED)

    double nowS() { return Time::getMillisecondCounterHiRes() * 0.001; }

    // image du design par son nom de fichier d'origine (BinaryData)
    Image art (const char* file)
    {
        for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
            if (String (BinaryData::originalFilenames[i]) == file)
            {
                int size = 0;
                if (auto* data = BinaryData::getNamedResource (BinaryData::namedResourceList[i], size))
                    return ImageCache::getFromMemory (data, size);
            }
        jassertfalse;
        return {};
    }

    // VU : graduation du design (valeur VU -> angle de l'aiguille en degrés), interpolation linéaire
    float vuAngle (float vu)
    {
        const auto& T = PreMix::kVuTicks;
        const int n = (int) (sizeof (T) / sizeof (T[0]));
        if (vu <= T[0].vu)
        {
            const float slope = (T[1].angleDeg - T[0].angleDeg) / (T[1].vu - T[0].vu);
            return jmax (-45.0f, T[0].angleDeg + (vu - T[0].vu) * slope);
        }
        for (int k = 0; k < n - 1; ++k)
            if (vu <= T[k + 1].vu)
                return T[k].angleDeg + (vu - T[k].vu) / (T[k + 1].vu - T[k].vu) * (T[k + 1].angleDeg - T[k].angleDeg);
        return 45.0f;
    }

    // ordre des potards du design : INPUT, OUTPUT, HPF, LOW, MIX, HIGH
    const char* const kKnobParams[6] = { "input", "output", "hpf", "low", "mix", "high" };
}

//==============================================================================
//  Fenêtre
//==============================================================================
PreMixEditor::PreMixEditor (PreMixProcessor& p)
    : AudioProcessorEditor (p), proc (p)
{
    inReader.sync (proc.inTap); outReader.sync (proc.outTap);
    fonts.reg  = Typeface::createSystemTypefaceFor (BinaryData::PoppinsRegular_ttf, BinaryData::PoppinsRegular_ttfSize);
    fonts.med  = Typeface::createSystemTypefaceFor (BinaryData::PoppinsMedium_ttf, BinaryData::PoppinsMedium_ttfSize);
    fonts.bold = Typeface::createSystemTypefaceFor (BinaryData::PoppinsBold_ttf, BinaryData::PoppinsBold_ttfSize);
    orbMed  = Typeface::createSystemTypefaceFor (BinaryData::OrbitronMedium_ttf, BinaryData::OrbitronMedium_ttfSize);
    orbBold = Typeface::createSystemTypefaceFor (BinaryData::OrbitronBold_ttf, BinaryData::OrbitronBold_ttfSize);
    menuLnf.f = fonts;

    // images du design
    panelSrc  = art (PreMix::kPanel.file);
    screenSrc = art (PreMix::kPresetScreen.file);
    vuBaseSrc = art (PreMix::kVuBase.file);
    for (int i = 0; i < 11; ++i)
    {
        const auto& b = PreMix::kButtons[i];
        btnOff[i] = { art (b.off), {}, { (float) b.x, (float) b.y, (float) b.w, (float) b.h } };
        btnOn[i]  = { art (b.on),  {}, btnOff[i].d };
        btnPressOff[i] = { art (b.pressOff), {}, btnOff[i].d };
        btnPressOn[i]  = { art (b.pressOn),  {}, btnOff[i].d };
    }
    // libellé « INPUT » du VU (le design porte « OUTPUT ») : pièce de VU_Base sans texte + INPUT en Orbitron Medium 18,
    // centré sur l'encre de OUTPUT ; posée sur le cadran quand le VU mesure l'entrée
    vuLabelIn = { art ("VU_Label_Input.png"), {}, { (float) PreMix::kVuBase.x + 700.0f, (float) PreMix::kVuBase.y + 490.0f, 180.0f, 55.0f } };
    {
        // 1.1.3 : LED du pack (On, Off assombrie de 2,3 IL) et halo bleu diffus posé sur le boîtier
        const auto& l = PreMix::kLeds[0];
        ledOn   = { art (l.on),   {}, { 0.0f, 0.0f, (float) l.w, (float) l.h } };
        ledOff  = { art (l.off),  {}, ledOn.d };
        ledHalo = { art (l.halo), {}, { 0.0f, 0.0f, (float) l.haloW, (float) l.haloH } };
    }
    vuOverlay = { art (PreMix::kVuOverlay.file), {}, { (float) PreMix::kVuOverlay.x, (float) PreMix::kVuOverlay.y,
                                                       (float) PreMix::kVuOverlay.w, (float) PreMix::kVuOverlay.h } };

    // potards : calques du pack Knobsmith (800 px) + pistes de jauge du design
    const Image crown = art ("knob_0_couronne.png"), centre = art ("knob_1_centre.png"),
                reflect = art ("knob_2_reflet.png"), marker = art ("knob_3_indicateur.png");
    auto setArt = [&] (pmk::KnobArt& a, const char* track, float knob, float trackSize, float arcR, float core, float stripe, float halo)
    {
        a.crown = crown; a.centre = centre; a.reflect = reflect; a.marker = marker; a.track = art (track);
        a.knobDesign = knob; a.trackDesign = trackSize; a.arcR = arcR; a.arcCore = core; a.arcStripe = stripe; a.arcHalo = halo;
    };
    // 1.1.4 (design v015) : arc d'une seule couleur, 12 / 6 px, halo mesuré sur Gauge_*_Values.png
    setArt (bigArt,    "Gauge_Big_Track.png",    380.0f, 414.0f, 153.0f, 12.0f, 0.0f, 8.0f);
    setArt (smallArtA, "Gauge_SmallA_Track.png", 190.0f, 218.0f, 76.4f, 6.0f, 0.0f, 5.0f);
    setArt (smallArtB, "Gauge_SmallB_Track.png", 190.0f, 218.0f, 76.4f, 6.0f, 0.0f, 5.0f);
    bigArt.haloProfile    = { 25 / 255.0f, 18 / 255.0f, 13 / 255.0f, 8 / 255.0f, 5 / 255.0f, 3 / 255.0f, 2 / 255.0f, 1 / 255.0f };
    smallArtA.haloProfile = { 17 / 255.0f, 9 / 255.0f, 4 / 255.0f, 2 / 255.0f, 1 / 255.0f };
    smallArtB.haloProfile = smallArtA.haloProfile;
    for (int i = 0; i < 6; ++i)
    {
        const auto& k = PreMix::kKnobs[i];
        auto& a = k.spriteSize > 300 ? bigArt : (String (k.gaugeTrack).contains ("SmallA") ? smallArtA : smallArtB);
        // centre de la piste - centre du potard (le design place les pistes au pixel près)
        a.trackOffset = { k.gaugeX + k.gaugeFrame * 0.5f - k.cx, k.gaugeY + k.gaugeFrame * 0.5f - k.cy };
        knobs[i] = std::make_unique<pmk::Knob> (&a);
        knobs[i]->designScale = [this] { return sc(); };
        knobs[i]->onRightClick = [this] (RangedAudioParameter* prm) { showParamMidiMenu (prm); };
        knobs[i]->attach (proc.apvts.getParameter (kKnobParams[i]));
        addAndMakeVisible (*knobs[i]);
    }

    setOpaque (true);
    for (auto* prm : proc.getParameters()) lastParamValues.push_back (prm->getValue());
    powerLed = proc.pPower->load() > 0.5f ? 1.0f : 0.0f;
    lastSerial = proc.presetSerial.load();

    setResizable (true, true);
    const int idx = proc.uiSizeIdx.load();
    appliedDefaultIdx = readDefaultSizeIdx();
    setScaleIndex (idx < 0 ? appliedDefaultIdx : idx);    // -1 = suit la taille par défaut commune
    startTimerHz (30);
}

PreMixEditor::~PreMixEditor() { stopTimer(); PopupMenu::dismissAllActiveMenus(); hostLock.detach(); }

void PreMixEditor::applySize (float scale)
{
    const int minW = (int) std::round (kRefW * kDefaultScale), minH = (int) std::round (kRefH * kDefaultScale);
    const int maxW = (int) std::round (kRefW * kMaxScale), maxH = (int) std::round (kRefH * kMaxScale);
    setResizeLimits (minW, minH, maxW, maxH);
    getConstrainer()->setFixedAspectRatio ((double) kDesignW / kDesignH);
    hostLock.setMinimumSize (minW, minH);
    hostLock.setMaximumSize (maxW, maxH);
    scale = jlimit (kDefaultScale, kMaxScale, scale);
    setSize ((int) std::round (kRefW * scale), (int) std::round (kRefH * scale));
}

void PreMixEditor::setScaleIndex (int idx)
{
    static const float scales[3] = { 0.6f, 0.75f, 1.0f };
    applySize (scales[jlimit (0, 2, idx)]);
}

static File pmSettingsFile()
{
    return File::getSpecialLocation (File::userApplicationDataDirectory)
               .getChildFile ("Nine Hands DSP").getChildFile ("PreMix").getChildFile ("settings.xml");
}

int PreMixEditor::readDefaultSizeIdx()
{
    if (auto xml = parseXML (pmSettingsFile()))
        return jlimit (0, 2, xml->getIntAttribute ("defaultSize", 0));
    return 0;
}

void PreMixEditor::writeDefaultSizeIdx (int idx)
{
    const auto f = pmSettingsFile();
    std::unique_ptr<XmlElement> xml (parseXML (f));
    if (xml == nullptr) xml = std::make_unique<XmlElement> ("PreMixSettings");
    xml->setAttribute ("defaultSize", jlimit (0, 2, idx));
    f.getParentDirectory().createDirectory();
    xml->writeTo (f);
}

void PreMixEditor::resized()
{
    for (int i = 0; i < 6; ++i)
    {
        const auto& k = PreMix::kKnobs[i];
        knobs[i]->setBounds (D ((float) k.gaugeX, (float) k.gaugeY, (float) k.gaugeFrame, (float) k.gaugeFrame).toNearestInt());
    }
    staticSettle = 0;
}

//------------------------------------------------------------------ caches (timer seulement)
void PreMixEditor::buildCaches (float ps)
{
    const int w = getWidth(), h = getHeight();
    if (w <= 0 || h <= 0) return;
    ps = jlimit (1.0f, 4.0f, ps);
    if (staticSrc.isNull())
    {
        // couche fixe composée une fois en pleine résolution : façade, écran de preset, base du VU
        staticSrc = Image (Image::RGB, (int) kDesignW, (int) kDesignH, true);
        Graphics g (staticSrc);
        g.drawImageAt (panelSrc, 0, 0);
        g.drawImageAt (screenSrc, PreMix::kPresetScreen.x, PreMix::kPresetScreen.y);
        g.drawImageAt (vuBaseSrc, PreMix::kVuBase.x, PreMix::kVuBase.y);
    }
    const int pw = roundToInt (w * ps), ph = roundToInt (h * ps);
    staticImg = pmk::hqResize (staticSrc, pw, ph).convertedToFormat (Image::RGB);
    const float px = sc() * ps;
    auto fit = [px] (Sprite& sp) { sp.cached = pmk::hqResize (sp.src, jmax (1, roundToInt (sp.d.getWidth() * px)), jmax (1, roundToInt (sp.d.getHeight() * px))); };
    for (int i = 0; i < 11; ++i) { fit (btnOff[i]); fit (btnOn[i]); fit (btnPressOff[i]); fit (btnPressOn[i]); }
    fit (ledOn); fit (ledOff); fit (ledHalo); fit (vuOverlay); fit (vuLabelIn);
    staticW = w; staticH = h; staticScale = ps;
}

//------------------------------------------------------------------ dessin
void PreMixEditor::paintVuNeedle (Graphics& g)
{
    // aiguille et ombre en vectoriel (repère de conception), rognées à la zone d'affichage du cadran
    Graphics::ScopedSaveState ss (g);
    g.addTransform (AffineTransform::scale (sc()));
    g.reduceClipRegion (Rectangle<int> (PreMix::kVuBase.x + PreMix::kVuClipX, PreMix::kVuBase.y + PreMix::kVuClipY, PreMix::kVuClipW, PreMix::kVuClipH - 2));   // -2 : le pied de l'aiguille reste caché sous la forme noire à toutes les échelles
    const float a = degreesToRadians (vuAngle (vuDb));
    const Point<float> pivot ((float) PreMix::kVuBase.x + PreMix::kVuPivotX, (float) PreMix::kVuBase.y + PreMix::kVuPivotY);
    const Point<float> dir (std::sin (a), -std::cos (a)), nrm (std::cos (a), std::sin (a));
    const float w = PreMix::kNeedleWidth;
    const auto tip = pivot + dir * (PreMix::kNeedleTipRadius - w * 0.5f);
    // ombre (design v015) : MÊME capsule que l'aiguille, parallèle, décalée partout du décalage de la pointe
    // (lumière en haut à gauche à 45°, vide = 1 largeur d'aiguille), noire à 40 %, flou 0,9 px
    const Point<float> ld (0.70710678f, 0.70710678f);
    const float perp = jmax (0.5f, ld.x * nrm.x + ld.y * nrm.y);
    const auto off = ld * (2.0f * w / perp);
    Path shadow; shadow.startNewSubPath (pivot + off); shadow.lineTo (tip + off);
    const float blur = 0.9f;
    // trois passes empilées : bord extérieur 10 %, bord intérieur 24 %, cœur 40 % (= alpha du design)
    static const float passAlpha[3] = { 0.10f, 0.1556f, 0.2105f };
    for (int k = 0; k < 3; ++k)
    {
        const float wk = w + blur * (float) (2 - k);
        g.setColour (Colours::black.withAlpha (passAlpha[k]));
        g.strokePath (shadow, PathStrokeType (wk, PathStrokeType::curved, PathStrokeType::rounded));
    }
    const PathStrokeType stroke (w, PathStrokeType::curved, PathStrokeType::rounded);
    Path needle; needle.startNewSubPath (pivot); needle.lineTo (tip);
    g.setColour (Colour::fromFloatRGBA (0.98f, 0.98f, 1.0f, 1.0f));
    g.strokePath (needle, stroke);
}

void PreMixEditor::paintScreen (Graphics& g)
{
    // nom du preset, ou la ligne d'état à sa place (jamais les deux en même temps)
    Graphics::ScopedSaveState ss (g);
    const auto r = screen();
    const float s = sc();
    const bool showStatusLine = nowS() - statusTime < 2.5;
    String text = showStatusLine ? status : proc.presetName + (proc.presetDirty.load() ? " *" : "");
    drawnScreenText = text;
    g.setColour (showStatusLine ? Colour (0xff5fb0ff) : Colour (0xffe9edf3));
    g.setFont (Font (FontOptions (orbMed).withHeight (34.0f * s)).withExtraKerningFactor (0.06f));
    g.drawFittedText (text, r.reduced (90.0f * s, 0.0f).toNearestInt(), Justification::centred, 1, 0.6f);
    if (! showStatusLine)
        for (int side = 0; side < 2; ++side)
        {
            const auto z = side == 0 ? screenPrev() : screenNext();
            const bool hl = hoverZone == (side == 0 ? 1 : 2);
            const float cx = z.getCentreX(), cy = z.getCentreY(), h = 11.0f * s;
            Path t;
            if (side == 0) t.addTriangle (cx + h * 0.6f, cy - h, cx + h * 0.6f, cy + h, cx - h * 0.8f, cy);
            else           t.addTriangle (cx - h * 0.6f, cy - h, cx - h * 0.6f, cy + h, cx + h * 0.8f, cy);
            g.setColour (hl ? Colours::white : Colour (0xff9b9da0));
            g.fillPath (t);
        }
}

void PreMixEditor::paint (Graphics& g)
{
    lastPaint = nowS(); pendingSince = 0;
    g.fillAll (Colour (0xff141518));
    g.setOpacity (1.0f);
    const bool cached = staticImg.isValid() && staticW == getWidth() && staticH == getHeight();
    // 1.1.0 r2 : images prêtes posées pixel pour pixel sur l'écran (aucun second rééchantillonnage = textes nets)
    const float phys = g.getInternalContext().getPhysicalPixelScaleFactor();
    const bool exact = cached && std::abs (phys - staticScale) < 0.001f;
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    if (exact)
    {
        Graphics::ScopedSaveState ss (g);
        g.addTransform (AffineTransform::scale (1.0f / staticScale));
        g.drawImageAt (staticImg, 0, 0);
    }
    else if (cached) g.drawImage (staticImg, Rectangle<float> (0.0f, 0.0f, staticImg.getWidth() / staticScale, staticImg.getHeight() / staticScale));
    else if (staticSrc.isValid()) g.drawImage (staticSrc, getLocalBounds().toFloat());
    else g.drawImage (panelSrc, getLocalBounds().toFloat());   // tout premier affichage, avant le cache

    auto put = [&] (const Sprite& sp, Rectangle<float> r, float opacity)
    {
        g.setOpacity (opacity);
        if (exact && sp.cached.isValid())
        {
            Graphics::ScopedSaveState ss (g);
            g.addTransform (AffineTransform::scale (1.0f / staticScale));
            g.drawImageAt (sp.cached, roundToInt (r.getX() * staticScale), roundToInt (r.getY() * staticScale));
        }
        else g.drawImage (cached && sp.cached.isValid() ? sp.cached : sp.src, r);
    };
    // libellé du VU : INPUT quand le VU mesure l'entrée
    if (proc.meterMode.load() == 0) put (vuLabelIn, D (vuLabelIn.d.getX(), vuLabelIn.d.getY(), vuLabelIn.d.getWidth(), vuLabelIn.d.getHeight()), 1.0f);
    // boutons (état pressé en fondu par-dessus, tant que le clic est maintenu)
    for (int i = 0; i < 11; ++i)
    {
        const bool on = buttonOn (i);
        put (on ? btnOn[i] : btnOff[i], buttonArea (i), 1.0f);
        if (pressAmt[i] > 0.003f) put (on ? btnPressOn[i] : btnPressOff[i], buttonArea (i), jmin (1.0f, pressAmt[i]));
    }
    // LED : POWER et DRIVE (éteinte dessous, allumée en fondu par-dessus)
    const float lv[2] = { powerLed, heatLed };
    for (int i = 0; i < 2; ++i)
    {
        // halo (dosé par Glow) sous la LED, LED éteinte, puis LED allumée en fondu (la source n'est jamais dosée par Glow)
        if (lv[i] > 0.003f) put (ledHalo, haloArea (i), jlimit (0.0f, 1.0f, lv[i] * glow()));
        put (ledOff, ledArea (i), 1.0f);
        if (lv[i] > 0.003f) put (ledOn, ledArea (i), jlimit (0.0f, 1.0f, lv[i]));
    }
    g.setOpacity (1.0f);
    // VU : aiguille puis verre / forme noire / logo par-dessus
    paintVuNeedle (g);
    put (vuOverlay, vuArea(), 1.0f);
    g.setOpacity (1.0f);
    paintScreen (g);
}

//------------------------------------------------------------------ boutons du design
// ordre de PreMix::kButtons : TUBE, TRANS, OP-AMP, NEVE VR, TRACK, BUS, SSL G, DIGITAL, MULTI (transformateur), 4X, AUTO
namespace { const int kModelOfButton[11] = { 0, 1, 2, 3, -1, -1, 4, 5, -1, -1, -1 }; }

int PreMixEditor::buttonAt (Point<float> p) const
{
    for (int i = 0; i < 11; ++i)
    {
        const auto& b = PreMix::kButtons[i];
        if (D (b.faceX - 4, b.faceY - 4, 141, 68).contains (p)) return i;
    }
    return -1;
}

bool PreMixEditor::buttonOn (int i) const
{
    if (kModelOfButton[i] >= 0) return (int) proc.pModel->load() == kModelOfButton[i];
    switch (i)
    {
        case 4:  return proc.pBus->load() < 0.5f;
        case 5:  return proc.pBus->load() > 0.5f;
        case 8:  return proc.pXfmr->load() > 0.5f;
        case 9:  return proc.pOs->load() > 0.5f;
        case 10: return proc.pAuto->load() > 0.5f;
        default: return false;
    }
}

RangedAudioParameter* PreMixEditor::buttonParam (int i) const
{
    static const char* ids[11] = { "model", "model", "model", "model", "bus", "bus", "model", "model", "xfmr", "os", "autogain" };
    return proc.apvts.getParameter (ids[i]);
}

void PreMixEditor::clickButton (int i)
{
    if (kModelOfButton[i] >= 0) { setChoice ("model", kModelOfButton[i]); return; }
    switch (i)
    {
        case 4: setChoice ("bus", 0); break;
        case 5: setChoice ("bus", 1); break;
        case 8: toggleParam ("xfmr"); break;
        case 9: toggleParam ("os"); break;
        case 10: toggleParam ("autogain"); break;
        default: break;
    }
    repaint();
}

//------------------------------------------------------------------ souris
void PreMixEditor::mouseMove (const MouseEvent& e)
{
    const int z = screenPrev().contains (e.position) ? 1 : screenNext().contains (e.position) ? 2 : 0;
    if (z != hoverZone) { hoverZone = z; askRepaint (screen().expanded (4).toNearestInt()); }
    setMouseCursor (z != 0 || screen().contains (e.position) || buttonAt (e.position) >= 0 || ledArea (0).contains (e.position)
                        ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor);
}

void PreMixEditor::mouseDrag (const MouseEvent& e)
{
    if (pressedBtn < 0) return;
    const bool in = buttonAt (e.position) == pressedBtn;            // glisser hors du bouton : il remonte, rien n'est déclenché
    if (in != pressInside) { pressInside = in; askRepaint (buttonArea (pressedBtn).toNearestInt().expanded (2)); }
}

void PreMixEditor::mouseUp (const MouseEvent& e)
{
    if (pressedBtn < 0) return;
    const int b = pressedBtn;
    pressedBtn = -1;
    if (pressInside && buttonAt (e.position) == b) clickButton (b);
    pressInside = false;
    askRepaint (buttonArea (b).toNearestInt().expanded (2));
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
    const int b = buttonAt (p);
    // clic droit sur un réglage : menu MIDI de ce réglage ; ailleurs : menu général (toujours là où on clique)
    if (e.mods.isPopupMenu())
    {
        if (b >= 0) { showParamMidiMenu (buttonParam (b)); return; }
        if (ledArea (0).expanded (10 * sc()).contains (p)) { showParamMidiMenu (proc.apvts.getParameter ("power")); return; }
        showMainMenu();
        return;
    }
    if (screen().contains (p))
    {
        if (nowS() - statusTime < 2.5) { statusTime = -10.0; askRepaint (screen().expanded (4).toNearestInt()); return; }
        if (screenPrev().contains (p)) prevNextPreset (-1);
        else if (screenNext().contains (p)) prevNextPreset (1);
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
            m.showMenuAsync (PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (screen().toNearestInt())), [this] (int r)
            {
                if (r >= 1 && r < 900) proc.loadFactoryPreset (r - 1);
                else if (r == 900) savePreset();
                else if (r == 901) loadPreset();
                repaint();
            });
        }
        return;
    }
    if (b >= 0) { pressedBtn = b; pressInside = true; askRepaint (buttonArea (b).toNearestInt().expanded (2)); return; }   // action au relâchement
    if (ledArea (0).expanded (10 * sc()).contains (p)) { toggleParam ("power"); return; }
    if (vuArea().contains (p))
    {
        proc.meterMode = proc.meterMode.load() == 0 ? 1 : 0;
        showStatus (proc.meterMode.load() == 0 ? "VU  INPUT" : "VU  OUTPUT");
        askRepaint (vuArea().toNearestInt());
        askRepaint (screen().expanded (4).toNearestInt());
        return;
    }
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
    const int defIdx = readDefaultSizeIdx();
    const int cur = proc.uiSizeIdx.load() < 0 ? defIdx : proc.uiSizeIdx.load();
    for (int i = 0; i < 3; ++i) size.addItem (130 + i, sz[i], true, cur == i);
    size.addSeparator();
    PopupMenu def;
    for (int i = 0; i < 3; ++i) def.addItem (134 + i, sz[i], true, defIdx == i);
    size.addSubMenu ("Default size (new windows)", def);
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
    else if (r == 120 || r == 121) { proc.meterMode = r - 120; showStatus (r == 120 ? "VU  INPUT" : "VU  OUTPUT"); }
    else if (r >= 200 && r < 200 + kNumMidiIds) proc.learnParam = proc.paramIndexOf (kMidiIds[r - 200]);
    else if (r == 250) proc.learnParam = -1;
    else if (r == 251) { for (auto& x : proc.ccMap) x = -1; proc.learnParam = -1; }
    else if (r >= 130 && r < 133) { proc.uiSizeIdx = r - 130; setScaleIndex (r - 130); }    // cette fenêtre seulement
    else if (r >= 134 && r < 137)                                                            // toutes les fenêtres
    {
        writeDefaultSizeIdx (r - 134);
        appliedDefaultIdx = r - 134;
        proc.uiSizeIdx = -1;                      // l'instance suit de nouveau la taille par défaut
        setScaleIndex (appliedDefaultIdx);
    }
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
        const float H = kRefH;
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

    // boutons pressés : fondu 90 ms à l'appui, 170 ms au relâchement (borné sur la cible, aucun redessin au repos)
    {
        const double dt = lastPressTime > 0.0 ? jlimit (0.0, 0.1, t - lastPressTime) : 1.0 / 30.0;
        lastPressTime = t;
        for (int i = 0; i < 11; ++i)
        {
            const float target = (i == pressedBtn && pressInside) ? 1.0f : 0.0f;
            float v = pressAmt[i];
            if (v < target) v = jmin (target, v + (float) (dt / 0.09));
            else if (v > target) v = jmax (target, v - (float) (dt / 0.17));
            if (v != pressAmt[i]) { pressAmt[i] = v; askRepaint (buttonArea (i).toNearestInt().expanded (2)); }
        }
    }

    // taille par défaut commune : les fenêtres qui la suivent (-1) s'y alignent (lecture toutes les 2 s, jamais dans paint)
    if (t - lastDefaultCheck > 2.0)
    {
        lastDefaultCheck = t;
        const int d = readDefaultSizeIdx();
        if (d != appliedDefaultIdx) { appliedDefaultIdx = d; if (proc.uiSizeIdx.load() < 0) setScaleIndex (d); }
    }

    auto& params = proc.getParameters();
    // changement de preset : on reprend les valeurs sans ligne d'état ni étoile, le nom s'affiche tout de suite
    const int serial = proc.presetSerial.load();
    if (serial != lastSerial)
    {
        lastSerial = serial;
        for (int i = 0; i < params.size() && i < (int) lastParamValues.size(); ++i) lastParamValues[(size_t) i] = params[i]->getValue();
        statusTime = -10.0;
        repaint();
    }
    // réglages qui bougent (souris, automation, MIDI) -> ligne d'état
    bool facadeChanged = false;
    for (int i = 0; i < params.size() && i < (int) lastParamValues.size(); ++i)
    {
        const float v = params[i]->getValue();
        if (std::abs (v - lastParamValues[(size_t) i]) > 0.0005f)
        {
            lastParamValues[(size_t) i] = v;
            showStatus (params[i]->getName (40).toUpperCase() + "   " + params[i]->getCurrentValueAsText());
            if (auto* wp = dynamic_cast<AudioProcessorParameterWithID*> (params[i]))
                if (wp->paramID != "power") proc.presetDirty = true;    // réglage modifié : étoile après le nom du preset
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

    // écran : ne redessiner que si le texte affiché change (pas de scintillement)
    {
        const bool st = t - statusTime < 2.5;
        const String want = st ? status : proc.presetName + (proc.presetDirty.load() ? " *" : "");
        if (want != drawnScreenText) askRepaint (screen().expanded (4).toNearestInt());
    }

    // VU (1.1.3) : moyenne quadratique exacte entre deux images, puis aiguille normalisée (300 ms, dépassement 1,5 %)
    {
        const double dt = lastVuTime > 0.0 ? t - lastVuTime : 1.0 / 30.0;
        lastVuTime = t;
        const double inR = inReader.read (proc.inTap, dt), outR = outReader.read (proc.outTap, dt);   // les deux suivis : bascule sans saut
        needle.step (proc.meterMode.load() == 0 ? inR : outR, dt);
        vuDb = needle.vu();
        if (std::abs (vuAngle (vuDb) - vuAngle (drawnVu)) > 0.01f) { drawnVu = vuDb; askRepaint (vuArea().toNearestInt()); }   // seulement si l'aiguille bouge
    }

    // voyants : fondus bornés sur la cible (immobiles une fois arrivés)
    const bool pw = proc.pPower->load() > 0.5f;
    const float pt = pw ? 1.0f : 0.0f;
    const float pl = pt > powerLed ? jmin (pt, powerLed + 0.45f) : jmax (pt, powerLed - 0.28f);
    if (pl != powerLed) { powerLed = pl; askRepaint (haloArea (0).expanded (2).toNearestInt()); askRepaint (vuArea().toNearestInt()); }
    // DRIVE : s'allume quand le préampli est poussé (montée 0,45, retombée lente)
    const float ht = pw ? proc.heat.load() : 0.0f;
    const float hl = ht >= heatLed ? jmin (ht, heatLed + jmax (0.01f, (ht - heatLed) * 0.45f))
                                   : jmax (ht, heatLed - jmax (0.005f, (heatLed - ht) * 0.12f));
    if (hl != heatLed) { heatLed = hl; askRepaint (haloArea (1).expanded (2).toNearestInt()); }

    // échelle physique de l'écran (vérifiée au plus toutes les 250 ms), caches reconstruits par le timer
    if (t - lastScaleCheck > 0.25)
    {
        lastScaleCheck = t;
        physScale = jmax (1.0f, (float) Component::getApproximateScaleFactorForComponent (this));
    }
    for (auto& k : knobs) k->tick (physScale);
    if (staticW != getWidth() || staticH != getHeight() || std::abs (staticScale - physScale) > 0.01f)
    {
        if (++staticSettle >= 3) { staticSettle = 0; buildCaches (physScale); repaint(); }
    }
    else staticSettle = 0;
}
