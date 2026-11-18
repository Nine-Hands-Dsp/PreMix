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


// ---------------------------------------------------------------- audit qualité (repliement, MIX, CPU)
static double bh (int i, int N) { const double t = 2 * MathConstants<double>::pi * i / (N - 1); return 0.35875 - 0.48829 * std::cos (t) + 0.14128 * std::cos (2 * t) - 0.01168 * std::cos (3 * t); }
static double aliasDb (const AudioBuffer<float>& y, double f0, double fs)
{
    const int order = 15, N = 1 << order;
    dsp::FFT fft (order);
    std::vector<float> d ((size_t) N * 2, 0.0f);
    const int a = y.getNumSamples() - N;
    for (int i = 0; i < N; ++i) d[(size_t) i] = y.getSample (0, a + i) * (float) bh (i, N);
    fft.performFrequencyOnlyForwardTransform (d.data());
    double harm = 0, alias = 0;
    for (int b = 2; b < N / 2; ++b)
    {
        const double f = b * fs / N, p = (double) d[(size_t) b] * d[(size_t) b];
        const double k = f / f0, dk = std::abs (k - std::round (k)) * f0;
        if (f < 20.0) continue;
        if (dk < 8.0 * fs / N) harm += p;
        else if (f < 20000.0) alias += p;
    }
    return 10.0 * std::log10 (alias / harm + 1e-30);
}

static void osProbe (double fs, bool integer)
{
    dsp::Oversampling<float> o (2, 2, dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
    o.setUsingIntegerLatency (integer);
    o.initProcessing (256);
    std::cout << "   OS seul (" << (integer ? "entier" : "brut") << ", latence " << o.getLatencyInSamples() << ") :";
    for (double f : { 1000.0, 10000.0, 19000.0 })
    {
        o.reset();
        auto z = sine (f, -20, 0.5, fs); auto ref = z;
        for (int s0 = 0; s0 + 256 <= z.getNumSamples(); s0 += 256)
        {
            float* ch[2] = { z.getWritePointer (0) + s0, z.getWritePointer (1) + s0 };
            dsp::AudioBlock<float> b (ch, 2, 256);
            o.processSamplesUp (b); o.processSamplesDown (b);
        }
        const int a0 = (int) (0.25 * fs), L = 8192;
        std::complex<double> so = 0, si = 0;
        for (int i = 0; i < L; ++i) { const auto e = std::exp (std::complex<double> (0, -2 * MathConstants<double>::pi * f * (a0 + i) / fs)); so += (double) z.getSample (0, a0 + i) * e; si += (double) ref.getSample (0, a0 + i) * e; }
        double ph = std::arg (so / si); if (ph > 0) ph -= 2 * MathConstants<double>::pi;
        double d = -ph / (2 * MathConstants<double>::pi * f) * fs; const double per = fs / f; while (d < o.getLatencyInSamples() - per / 2) d += per; while (d > o.getLatencyInSamples() + per / 2) d -= per;
        std::cout << "  " << f << " Hz " << d;
    }
    std::cout << "\n";
}

static void osSearch()
{
    using O = dsp::Oversampling<float>;
    for (float t1u : { 0.05f, 0.045f, 0.04f, 0.035f })
        for (float t1d : { 0.06f, 0.055f, 0.05f, 0.045f, 0.04f })
            for (float t2 : { 0.10f, 0.12f })
            {
                O o (2);
                o.addOversamplingStage (O::filterHalfBandFIREquiripple, t1u, -90.0f, t1d, -75.0f);
                o.addOversamplingStage (O::filterHalfBandFIREquiripple, t2, -100.0f, t2 * 1.2f, -85.0f);
                o.initProcessing (256);
                const double L = o.getLatencyInSamples();
                if (std::abs (L - std::round (L)) < 1e-6) std::cout << "   entier : up " << t1u << " down " << t1d << " st2 " << t2 << " -> " << L << "\n";
            }
}

static void audit (PreMixProcessor& p, double fs)
{


    const char* nm[6] = { "Tube", "Transistor", "Op-Amp", "Vintage", "CRISP", "Digital" };
    {
        dsp::Oversampling<float> o (2, 2, dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
        o.initProcessing (256);
        std::cout.precision (10);
        std::cout << "== latence brute du suréchantillonnage : " << o.getLatencyInSamples() << " echantillons\n";
    }
    {
        p.loadFactoryPreset (0); p.setParam ("model", 5); p.setParam ("xfmr", 0); p.setParam ("os", 1);
        p.prepareToPlay (fs, 256);
        AudioBuffer<float> y (2, 4096); y.clear(); y.setSample (0, 1000, 1.0f); y.setSample (1, 1000, 1.0f); run (p, y);
        int pk = 0; for (int i = 0; i < 4096; ++i) if (std::abs (y.getSample (0, i)) > std::abs (y.getSample (0, pk))) pk = i;
        const double a = y.getSample (0, pk - 1), b = y.getSample (0, pk), c = y.getSample (0, pk + 1);
        for (double f : { 1000.0, 10000.0, 19000.0 })
        {
            p.prepareToPlay (fs, 256);
            auto z = sine (f, -20, 0.5, fs); auto ref = z; run (p, z);
            const int a0 = (int) (0.25 * fs), L = 8192;
            std::complex<double> so = 0, si = 0;
            for (int i = 0; i < L; ++i) { const auto e = std::exp (std::complex<double> (0, -2 * MathConstants<double>::pi * f * (a0 + i) / fs)); so += (double) z.getSample (0, a0 + i) * e; si += (double) ref.getSample (0, a0 + i) * e; }
            double ph = std::arg (so / si); if (ph > 0) ph -= 2 * MathConstants<double>::pi;
            // retard modulo une période : on affiche le retard compatible avec ~61 échantillons
            double d = -ph / (2 * MathConstants<double>::pi * f) * fs; const double per = fs / f; while (d < 55) d += per; while (d > 67) d -= per;
            std::cout << "   retard de groupe a " << f << " Hz : " << d << "\n";
        }
        std::cout << "== impulsion : pic a " << pk - 1000 << " + " << 0.5 * (a - c) / (a - 2 * b + c) << " echantillons (latence annoncee " << p.getLatencySamples() << ")\n";
    }
    {
        // robustesse : bruit blanc à +12 dBFS, INPUT +24, puis continu, puis silence (dénormaux)
        Random rnd (7); bool ok = true; float worst = 0;
        for (int os : { 1, 0 }) for (int m = 0; m < 6; ++m) for (int bus : { 0, 1 })
        {
            p.loadFactoryPreset (0); p.setParam ("model", (float) m); p.setParam ("input", 24); p.setParam ("os", (float) os); p.setParam ("bus", (float) bus);
            p.setParam ("low", 12); p.setParam ("high", 12); p.setParam ("hpf", 400);
            p.prepareToPlay (fs, 256);
            AudioBuffer<float> y (2, 48000);
            for (int i = 0; i < 48000; ++i) for (int c = 0; c < 2; ++c)
                y.setSample (c, i, i < 16000 ? 4.0f * (rnd.nextFloat() * 2 - 1) : (i < 32000 ? 0.5f : 0.0f));
            run (p, y);
            for (int i = 0; i < 48000; ++i) for (int c = 0; c < 2; ++c) { const float v = y.getSample (c, i); if (! std::isfinite (v)) ok = false; worst = jmax (worst, std::abs (v)); }
        }
        std::cout << "== robustesse (bruit +12 dBFS, continu, silence ; 6 consoles x OS x BUS) : " << (ok ? "aucun NaN / inf" : "ERREUR : NaN") << ", crete max " << worst << "\n";
    }
    std::cout << "== repliement (bruit non harmonique 20 Hz-20 kHz / harmoniques), sinus 7 kHz -18 dBFS, INPUT +24 ==\n";
    for (int os : { 1, 0 })
    {
        std::cout << (os ? "  4x : " : "  1x : ");
        for (int m = 0; m < 5; ++m)
        {
            p.loadFactoryPreset (0);
            p.setParam ("model", (float) m); p.setParam ("input", 24); p.setParam ("os", (float) os);
            p.prepareToPlay (fs, 256);
            auto y = sine (7000.0, -18, 1.2, fs); run (p, y);
            std::cout << nm[m] << " " << String (aliasDb (y, 7000.0, fs), 1) << " dB   ";
        }
        std::cout << "\n";
    }
    std::cout << "== MIX 50 % en console Digital sans XFMR (doit etre plat) ==\n  ";
    p.loadFactoryPreset (0); p.setParam ("model", 5); p.setParam ("xfmr", 0); p.setParam ("mix", 50); p.setParam ("os", 1);
    for (double f : { 1000.0, 5000.0, 10000.0, 15000.0, 19000.0 })
    {
        p.prepareToPlay (fs, 256);
        auto y = sine (f, -20, 0.6, fs); run (p, y);
        std::cout << String (f, 0) << " Hz : " << String (Decibels::gainToDecibels (comp (y, 0, (int) (0.3 * fs), 8192, f, fs), -140.0) + 20.0, 2) << "   ";
    }
    std::cout << "\n== Digital sans XFMR, MIX 100 % (seul le suréchantillonnage) ==\n  ";
    p.setParam ("mix", 100);
    for (double f : { 10000.0, 15000.0, 17000.0, 19000.0, 20000.0 })
    {
        p.prepareToPlay (fs, 256);
        auto y = sine (f, -20, 0.6, fs); run (p, y);
        std::cout << String (f, 0) << " Hz : " << String (Decibels::gainToDecibels (comp (y, 0, (int) (0.3 * fs), 8192, f, fs), -140.0) + 20.0, 2) << "   ";
    }
    std::cout << "\n== charge processeur (stereo 48 kHz, 4x, BUS + XFMR) ==\n  ";
    for (int m = 0; m < 6; ++m)
    {
        p.loadFactoryPreset (0); p.setParam ("model", (float) m); p.setParam ("bus", 1); p.setParam ("os", 1);
        p.setParam ("hpf", 60); p.setParam ("low", 2); p.setParam ("high", 2); p.setParam ("mix", 80);
        p.prepareToPlay (fs, 256);
        auto y = sine (440.0, -12, 10.0, fs);
        const auto t0 = Time::getHighResolutionTicks(); run (p, y); const auto t1 = Time::getHighResolutionTicks();
        std::cout << nm[m] << " " << String (100.0 * Time::highResolutionTicksToSeconds (t1 - t0) / 10.0, 2) << " %   ";
    }
    std::cout << "\n  1x : ";
    for (int m = 0; m < 6; ++m)
    {
        p.loadFactoryPreset (0); p.setParam ("model", (float) m); p.setParam ("bus", 1); p.setParam ("os", 0);
        p.setParam ("hpf", 60); p.setParam ("low", 2); p.setParam ("high", 2); p.setParam ("mix", 80);
        p.prepareToPlay (fs, 256);
        auto y = sine (440.0, -12, 10.0, fs);
        const auto t0 = Time::getHighResolutionTicks(); run (p, y); const auto t1 = Time::getHighResolutionTicks();
        std::cout << nm[m] << " " << String (100.0 * Time::highResolutionTicksToSeconds (t1 - t0) / 10.0, 2) << " %   ";
    }
    std::cout << "\n";
    p.loadFactoryPreset (0); p.setParam ("os", 1);
}

int main()
{
    ScopedJuceInitialiser_GUI init;
    const double fs = SystemStats::getEnvironmentVariable ("PREMIX_FS", "48000").getDoubleValue();
    PreMixProcessor p;
    p.prepareToPlay (fs, 256);
    MessageManager::getInstance()->runDispatchLoopUntil (50);
    audit (p, fs);
    if (SystemStats::getEnvironmentVariable ("PREMIX_AUDIT_ONLY", "").isNotEmpty()) return 0;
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
    std::cout << "== fer (Vintage, -18 dBFS) : H3 a 40 Hz / a 1 kHz, INPUT 0 puis +12 ==\n";
    for (int xf : { 1, 0, 2, 3 })
    {
        set (p, "model", 3); set (p, "input", xf >= 2 ? 0.0f : 12.0f); const int xfOn = xf % 2 == 0 ? 1 : 0; set (p, "xfmr", (float) xfOn); set (p, "bus", 0);
        double r[2];
        int k = 0;
        for (double f : { 40.0, 1000.0 })
        {
            p.prepareToPlay (fs, 256);
            auto y = sine (f, -18, 1.5, fs); run (p, y);
            const int a = (int) (0.6 * fs), L = 38400;
            r[k++] = Decibels::gainToDecibels (comp (y, 0, a, L, 3 * f, fs) / comp (y, 0, a, L, f, fs), -140.0);
        }
        std::cout << "  INPUT " << (xf >= 2 ? "0  " : "+12") << " XFMR " << (xfOn ? "on " : "off") << " : 40 Hz " << String (r[0], 1) << " dB   1 kHz " << String (r[1], 1) << " dB\n";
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
    ed.buildStatic (1.0f); snap (ed, "PreMix_apercu.png", 1.0f);
    ed.buildStatic (2.0f); snap (ed, "PreMix_apercu_2x.png", 2.0f);
    ed.showStatus ("INPUT   +8.0 dB"); ed.statusAlpha = 1.0f; ed.repaint();
    snap (ed, "PreMix_status_2x.png", 2.0f);
    ed.statusTime = -10; ed.statusAlpha = 0; ed.repaint();
    set (p, "model", 4); set (p, "bus", 1);
    for (int i = 0; i < 20; ++i) { auto z = sine (1000, -14, 0.02, fs); run (p, z); ed.timerCallback(); }
    ed.statusTime = -10; ed.statusAlpha = 0; ed.repaint();
    ed.buildStatic (1.0f); snap (ed, "PreMix_apercu_crisp.png", 1.0f);
    ed.setSize (960, 300);
    ed.buildStatic (1.0f); snap (ed, "PreMix_60.png", 1.0f);
    return 0;
}
