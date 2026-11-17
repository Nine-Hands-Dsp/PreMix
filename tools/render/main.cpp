// Outil hors plugin (tools/render) : mesures du moteur de PreMix et captures de l'interface
#include "PluginEditor.h"
#include <complex>
using namespace juce;

static void snap (Component& c, const String& name, float scale)
{
    auto img = c.createComponentSnapshot (c.getLocalBounds(), true, scale);
    File out = File::getCurrentWorkingDirectory().getChildFile (name);
    out.deleteFile();
    FileOutputStream os (out); PNGImageFormat png; png.writeImageToStream (img, os);
    std::cout << "ecrit " << out.getFullPathName() << " (" << img.getWidth() << "x" << img.getHeight() << ")\n";
}

static void set (PreMixProcessor& p, const char* id, float v) { p.setParam (id, v); }

static void run (PreMixProcessor& p, AudioBuffer<float>& y)
{
    MidiBuffer m;
    for (int s0 = 0; s0 < y.getNumSamples(); s0 += 256)
    {
        AudioBuffer<float> blk (y.getArrayOfWritePointers(), 2, s0, jmin (256, y.getNumSamples() - s0));
        p.processBlock (blk, m);
    }
}

static AudioBuffer<float> sine (double f, double dbfs, double secs, double fs)
{
    const int N = (int) (secs * fs);
    AudioBuffer<float> y (2, N);
    const double a = Decibels::decibelsToGain (dbfs, -200.0);
    for (int n = 0; n < N; ++n) { const float v = (float) (a * std::sin (2 * MathConstants<double>::pi * f * n / fs)); y.setSample (0, n, v); y.setSample (1, n, v); }
    return y;
}

// amplitude d'une composante (DFT sur une fenêtre de Hann, fréquence exacte)
static double comp (const AudioBuffer<float>& y, int ch, int a, int len, double f, double fs)
{
    std::complex<double> s = 0;
    double wsum = 0;
    for (int i = 0; i < len; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (2 * MathConstants<double>::pi * i / (len - 1));
        s += w * (double) y.getSample (ch, a + i) * std::exp (std::complex<double> (0, -2 * MathConstants<double>::pi * f * (a + i) / fs));
        wsum += w;
    }
    return 2.0 * std::abs (s) / wsum;
}

int main()
{
    ScopedJuceInitialiser_GUI init;
    const double fs = 48000.0;
    PreMixProcessor p;
    p.prepareToPlay (fs, 256);
    MessageManager::getInstance()->runDispatchLoopUntil (50);
    const char* names[6] = { "Tube      ", "Transistor", "Op-Amp    ", "Vintage   ", "Crisp", "Digital   " };

    // 1. harmoniques à 1 kHz selon le niveau poussé dans la console (INPUT)
    std::cout << "== harmoniques H2 / H3 (dB sous le fondamental), sinus 1 kHz a -18 dBFS, XFMR on, Track, 4x ==\n";
    for (int m = 0; m < 6; ++m)
    {
        std::cout << names[m];
        for (float in : { 0.0f, 6.0f, 12.0f, 18.0f, 24.0f })
        {
            set (p, "model", (float) m); set (p, "input", in); set (p, "output", 0); set (p, "bus", 0); set (p, "xfmr", 1);
            p.prepareToPlay (fs, 256);
            auto y = sine (1000, -18, 0.6, fs); run (p, y);
            const int a = (int) (0.3 * fs), L = 8192;
            const double f1 = comp (y, 0, a, L, 1000, fs), h2 = comp (y, 0, a, L, 2000, fs), h3 = comp (y, 0, a, L, 3000, fs);
            std::cout << "  in+" << (int) in << ": " << String (Decibels::gainToDecibels (h2 / f1, -140.0), 0) << "/" << String (Decibels::gainToDecibels (h3 / f1, -140.0), 0)
                      << " g" << String (Decibels::gainToDecibels (f1, -140.0) + 18.0 - in, 1);
        }
        std::cout << "\n";
    }
    // 2. le fer : harmonique 3 à 40 Hz contre 1 kHz (Vintage), XFMR on / off
    std::cout << "== fer (Vintage, INPUT +12, -18 dBFS) : H3 a 40 Hz / a 1 kHz ==\n";
    for (int xf : { 1, 0 })
    {
        set (p, "model", 3); set (p, "input", 12); set (p, "xfmr", (float) xf); set (p, "bus", 0);
        double r[2];
        int k = 0;
        for (double f : { 40.0, 1000.0 })
        {
            p.prepareToPlay (fs, 256);
            auto y = sine (f, -18, 1.5, fs); run (p, y);
            const int a = (int) (0.6 * fs), L = 38400;
            r[k++] = Decibels::gainToDecibels (comp (y, 0, a, L, 3 * f, fs) / comp (y, 0, a, L, f, fs), -140.0);
        }
        std::cout << "  XFMR " << (xf ? "on " : "off") << " : 40 Hz " << String (r[0], 1) << " dB   1 kHz " << String (r[1], 1) << " dB\n";
    }
    // 3. réponse en fréquence de chaque console (bas niveau, INPUT 0)
    std::cout << "== reponse (dB) a -30 dBFS, XFMR on, Track ==\n";
    const double fr[] = { 20, 35, 60, 100, 1000, 5000, 10000, 16000, 20000 };
    std::cout << "            "; for (double f : fr) std::cout << String (f, 0).paddedLeft (' ', 7); std::cout << "\n";
    for (int m = 0; m < 6; ++m)
    {
        std::cout << names[m] << "  ";
        set (p, "model", (float) m); set (p, "input", 0); set (p, "xfmr", 1); set (p, "bus", 0);
        for (double f : fr)
        {
            p.prepareToPlay (fs, 256);
            auto y = sine (f, -30, 0.8, fs); run (p, y);
            const int a = (int) (0.4 * fs), L = 16000;
            std::cout << String (Decibels::gainToDecibels (comp (y, 0, a, L, f, fs), -140.0) + 30.0, 2).paddedLeft (' ', 7);
        }
        std::cout << "\n";
    }
    // 4. correcteurs : LOW / HIGH +6 dB, Vintage contre Crisp (dépassement des plateaux)
    std::cout << "== LOW +6 / HIGH +6 : Vintage puis CRISP ==\n";
    const double fe[] = { 30, 60, 100, 200, 400, 2000, 5000, 8000, 12000, 18000 };
    for (int m : { 3, 4 })
    {
        set (p, "model", (float) m); set (p, "low", 6); set (p, "high", 6); set (p, "xfmr", 0);
        std::cout << names[m] << "  ";
        for (double f : fe)
        {
            p.prepareToPlay (fs, 256);
            auto y = sine (f, -30, 0.8, fs); run (p, y);
            std::cout << String (f, 0) << ":" << String (Decibels::gainToDecibels (comp (y, 0, (int) (0.4 * fs), 16000, f, fs), -140.0) + 30.0, 1) << " ";
        }
        std::cout << "\n";
    }
    set (p, "low", 0); set (p, "high", 0); set (p, "xfmr", 1);
    // 5. HPF 100 Hz : pente Vintage (12 dB/oct) contre Crisp (18 dB/oct)
    std::cout << "== HPF 100 Hz : 50 / 25 Hz ==\n";
    for (int m : { 3, 4 })
    {
        set (p, "model", (float) m); set (p, "hpf", 100);
        std::cout << names[m];
        for (double f : { 100.0, 50.0, 25.0 })
        {
            p.prepareToPlay (fs, 256);
            auto y = sine (f, -30, 1.0, fs); run (p, y);
            std::cout << "  " << String (f, 0) << ":" << String (Decibels::gainToDecibels (comp (y, 0, (int) (0.5 * fs), 24000, f, fs), -140.0) + 30.0, 1);
        }
        std::cout << "\n";
    }
    set (p, "hpf", 20);
    // 6. mode BUS : diaphonie (signal à gauche seulement, 10 kHz)
    std::cout << "== BUS : diaphonie a 10 kHz / 100 Hz (gauche seule) ==\n";
    for (int m : { 3, 4, 5 })
    {
        set (p, "model", (float) m); set (p, "bus", 1); set (p, "input", 0);
        for (double f : { 10000.0, 100.0 })
        {
            p.prepareToPlay (fs, 256);
            auto y = sine (f, -18, 0.6, fs); y.clear (1, 0, y.getNumSamples()); run (p, y);
            const int a = (int) (0.3 * fs), L = 8192;
            std::cout << names[m] << " " << String (f, 0) << " Hz : " << String (Decibels::gainToDecibels (comp (y, 1, a, L, f, fs) / comp (y, 0, a, L, f, fs), -200.0), 1) << " dB\n";
        }
    }
    set (p, "bus", 0);
    // 7. changement de console en cours de lecture : pas de saut
    {
        set (p, "model", 3); set (p, "input", 12); p.prepareToPlay (fs, 256);
        auto y = sine (220, -12, 1.0, fs);
        MidiBuffer mb; float worst = 0; float prev = 0;
        for (int s0 = 0; s0 < y.getNumSamples(); s0 += 256)
        {
            if (s0 == 24000) set (p, "model", 4);
            if (s0 == 36000) set (p, "bus", 1);
            AudioBuffer<float> blk (y.getArrayOfWritePointers(), 2, s0, jmin (256, y.getNumSamples() - s0));
            p.processBlock (blk, mb);
        }
        for (int i = 1000; i < y.getNumSamples(); ++i) { const float d = std::abs (y.getSample (0, i) - prev); prev = y.getSample (0, i); if (i > 1001) worst = jmax (worst, d); }
        std::cout << "== changement Vintage -> Crisp -> BUS : plus grand pas entre echantillons " << worst << " (sinus 220 Hz : ~"
                  << (float) (Decibels::decibelsToGain (0.0) * 2 * MathConstants<double>::pi * 220 / fs) << ")\n";
    }
    // 8. latence annoncée
    set (p, "os", 1); p.prepareToPlay (fs, 256); std::cout << "latence 4x : " << p.getLatencySamples() << " echantillons\n";

    // captures
    p.loadFactoryPreset (0);
    set (p, "input", 8); set (p, "output", -6); set (p, "high", 2); set (p, "low", 1); set (p, "hpf", 60);
    p.prepareToPlay (fs, 256);
    auto y = sine (1000, -18, 0.5, fs); run (p, y);
    MessageManager::getInstance()->runDispatchLoopUntil (50);
    PreMixEditor ed (p);
    ed.setSize (1600, 500);
    for (int i = 0; i < 40; ++i) { auto z = sine (1000, -26, 0.02, fs); run (p, z); ed.timerCallback(); }
    ed.statusTime = -10; ed.statusAlpha = 0;
    snap (ed, "PreMix_apercu.png", 1.0f);
    snap (ed, "PreMix_apercu_2x.png", 2.0f);
    ed.showStatus ("INPUT   +8.0 dB"); ed.statusAlpha = 1.0f; ed.repaint();
    snap (ed, "PreMix_status_2x.png", 2.0f);
    ed.statusTime = -10; ed.statusAlpha = 0; ed.repaint();
    set (p, "model", 4); set (p, "bus", 1);
    for (int i = 0; i < 20; ++i) { auto z = sine (1000, -14, 0.02, fs); run (p, z); ed.timerCallback(); }
    ed.statusTime = -10; ed.statusAlpha = 0; ed.repaint();
    snap (ed, "PreMix_apercu_crisp.png", 1.0f);
    ed.setSize (960, 300);
    snap (ed, "PreMix_60.png", 1.0f);
    return 0;
}
