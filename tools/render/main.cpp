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
    //==================================================================== 1.1.3 : contrôle audio et aiguille
    {
        auto runBs = [] (PreMixProcessor& q, AudioBuffer<float>& y, int bs)
        {
            MidiBuffer m;
            for (int s0 = 0; s0 < y.getNumSamples(); s0 += bs)
            {
                AudioBuffer<float> blk (y.getArrayOfWritePointers(), y.getNumChannels(), s0, jmin (bs, y.getNumSamples() - s0));
                q.processBlock (blk, m);
            }
        };
        // ---------- VU : étalonnage (0 VU = sinus -18 dBFS), quelle que soit la fréquence et la taille des blocs
        std::cout << "== VU : sinus -18 dBFS, lecture stabilisee (moyenne / min / max sur 1 s, interface 30 i/s) ==\n";
        auto vuRun = [&] (double f, int bs, double db, double secs, std::vector<float>* trace, int meter, double inDb)
        {
            PreMixProcessor q; q.prepareToPlay (fs, bs);
            q.setParam ("model", 5); q.setParam ("xfmr", 0); q.setParam ("input", (float) inDb); q.setParam ("autogain", 1);
            q.meterMode = meter; q.prepareToPlay (fs, bs);
            pmvu::LevelReader rd; rd.sync (meter == 0 ? q.inTap : q.outTap); pmvu::VuNeedle nd;
            const int frame = (int) (fs / 30.0);
            const int N = (int) (secs * fs);
            AudioBuffer<float> y (2, N);
            const double a = Decibels::decibelsToGain (db, -300.0);
            for (int n = 0; n < N; ++n) { const float v = (float) (a * std::sin (2 * MathConstants<double>::pi * f * n / fs)); y.setSample (0, n, v); y.setSample (1, n, v); }
            float mn = 1e9f, mx = -1e9f; double sum = 0; int cnt = 0;
            MidiBuffer m; int pos = 0, nextFrame = frame;
            while (pos < N)
            {
                const int len = jmin (bs, N - pos);
                AudioBuffer<float> blk (y.getArrayOfWritePointers(), 2, pos, len);
                q.processBlock (blk, m); pos += len;
                while (pos >= nextFrame)
                {
                    nd.step (rd.read (meter == 0 ? q.inTap : q.outTap, 1.0 / 30.0), 1.0 / 30.0);
                    if (trace) trace->push_back (nd.vu());
                    if (nextFrame > N - (int) fs) { mn = jmin (mn, nd.vu()); mx = jmax (mx, nd.vu()); sum += nd.vu(); ++cnt; }
                    nextFrame += frame;
                }
            }
            return std::array<float, 3> { cnt ? (float) (sum / cnt) : -99.f, mn, mx };
        };
        for (double f : { 40.0, 100.0, 1000.0, 10000.0 })
        {
            std::cout << "  " << String (f, 0).paddedRight (' ', 6) << "Hz :";
            for (int bs : { 32, 64, 256, 2048 })
            {
                auto r = vuRun (f, bs, -18, 3.0, nullptr, 1, 0);
                std::cout << "  bloc " << bs << " " << String (r[0], 2) << " (" << String (r[1], 2) << "/" << String (r[2], 2) << ")";
            }
            std::cout << "\n";
        }
        {
            auto a = vuRun (1000, 256, -28, 3.0, nullptr, 1, 0), b = vuRun (1000, 256, -15, 3.0, nullptr, 1, 0);
            auto c = vuRun (1000, 256, -18, 3.0, nullptr, 0, 6), d = vuRun (1000, 256, -18, 3.0, nullptr, 1, 6);
            std::cout << "  -28 dBFS : " << String (a[0], 2) << " VU (attendu -10)   -15 dBFS : " << String (b[0], 2) << " VU (attendu +3)\n"
                      << "  (param input = " << PreMixProcessor().apvts.getRawParameterValue ("input")->load() << ")\n"
                      << "  INPUT +6, AUTO GAIN : VU INPUT " << String (c[0], 2) << " (attendu +6)   VU OUTPUT " << String (d[0], 2) << " (attendu ~0)\n";
        }
        // ---------- VU : ballistique (montée, dépassement, retombée)
        {
            std::vector<float> tr;
            PreMixProcessor q; q.setParam ("model", 5); q.setParam ("xfmr", 0); q.prepareToPlay (fs, 128);
            pmvu::LevelReader rd; rd.sync (q.outTap); pmvu::VuNeedle nd;
            const int frame = (int) (fs / 30.0), N = (int) (3.0 * fs);
            AudioBuffer<float> y (2, N);
            const double a = Decibels::decibelsToGain (-18.0);
            for (int n = 0; n < N; ++n) { const float v = n < (int) fs ? 0.0f : (n < 2 * (int) fs ? (float) (a * std::sin (2 * MathConstants<double>::pi * 1000 * n / fs)) : 0.0f); y.setSample (0, n, v); y.setSample (1, n, v); }
            MidiBuffer m; int pos = 0, nextFrame = frame;
            std::vector<double> volt;
            while (pos < N)
            {
                const int len = jmin (128, N - pos);
                AudioBuffer<float> blk (y.getArrayOfWritePointers(), 2, pos, len); q.processBlock (blk, m); pos += len;
                while (pos >= nextFrame) { nd.step (rd.read (q.outTap, 1.0 / 30.0), 1.0 / 30.0); volt.push_back (nd.p); tr.push_back (nd.vu()); nextFrame += frame; }
            }
            int on = 30, t99 = -1, tdown = -1; double over = 0;
            for (int i = on; i < 60; ++i) { if (t99 < 0 && volt[(size_t) i] >= 0.99) t99 = i - on; over = jmax (over, volt[(size_t) i]); }
            for (int i = 60; i < (int) tr.size(); ++i) if (tdown < 0 && tr[(size_t) i] < -20.0f) tdown = i - 60;
            std::cout << "== VU : ballistique (marche 0 -> 0 VU, puis silence) ==\n  99 % atteint en " << (t99 * 1000 / 30) << " ms (norme : 300 ms)"
                      << ", depassement " << String ((over - 1.0) * 100.0, 2) << " % (norme 1 a 1,5 %)"
                      << ", retour sous -20 VU en " << (tdown * 1000 / 30) << " ms\n";
            std::cout << "  trace (VU, 1 image sur 2) :";
            for (int i = on - 2; i < on + 22; i += 2) std::cout << " " << String (tr[(size_t) i], 1);
            std::cout << "\n";
        }
        // ---------- ancien calcul (max des blocs, lissage en dB) pour comparaison
        {
            std::cout << "== ancien VU (1.1.2) : sinus -18 dBFS, lecture stabilisee ==\n";
            for (double f : { 40.0, 1000.0 })
                for (int bs : { 32, 256 })
                {
                    const int frame = (int) (fs / 30.0), N = (int) (2 * fs);
                    double vdb = -20, sum = 0; int cnt = 0;
                    for (int s0 = 0; s0 + frame <= N; s0 += frame)
                    {
                        double mx = 0;
                        for (int b = s0; b < s0 + frame; b += bs)
                        {
                            double e = 0; const int len = jmin (bs, s0 + frame - b);
                            for (int i = 0; i < len; ++i) { const double v = Decibels::decibelsToGain (-18.0) * std::sin (2 * MathConstants<double>::pi * f * (b + i) / fs); e += v * v; }
                            mx = jmax (mx, std::sqrt (e / len));
                        }
                        vdb += (Decibels::gainToDecibels (mx * 1.41421356, -60.0) + 18.0 - vdb) * 0.3;
                        if (s0 > N / 2) { sum += vdb; ++cnt; }
                    }
                    std::cout << "  " << f << " Hz, bloc " << bs << " : " << String (sum / cnt, 2) << " VU\n";
                }
        }
        // ---------- audio : POWER coupé = signal d'origine (retardé de la latence annoncée), à l'échantillon près
        {
            PreMixProcessor q; q.setParam ("power", 0); q.setParam ("input", 12); q.prepareToPlay (fs, 256);
            auto x = sine (440, -12, 1.0, fs); auto y = x; runBs (q, y, 256);
            const int L = q.getLatencySamples(); double err = 0;
            for (int i = (int) (0.2 * fs); i < x.getNumSamples(); ++i) err = jmax (err, (double) std::abs (y.getSample (0, i) - x.getSample (0, i - L)));
            std::cout << "== audio : POWER coupe = original retarde de " << L << " ech. : ecart max " << Decibels::gainToDecibels (err, -200.0) << " dB\n";
        }
        // ---------- audio : clics lors des bascules (sinus 220 Hz -18 dBFS, plus grand pas entre échantillons)
        {
            std::cout << "== audio : clics aux bascules (plus grand pas / pas naturel du sinus) ==\n ";
            const double natural = Decibels::decibelsToGain (-18.0) * 2 * MathConstants<double>::pi * 220 / fs;
            for (auto* id : { "power", "os", "autogain", "xfmr", "bus", "model", "mix", "input" })
            {
                PreMixProcessor q; q.setParam ("model", 3); q.prepareToPlay (fs, 256);
                auto y = sine (220, -18, 1.5, fs);
                MidiBuffer m; double worst = 0; float prev = 0;
                for (int s0 = 0; s0 < y.getNumSamples(); s0 += 256)
                {
                    if (s0 == 256 * 150) { if (String (id) == "model") q.setParam ("model", 4); else if (String (id) == "mix") q.setParam ("mix", 0); else if (String (id) == "input") q.setParam ("input", 12);
                                           else q.setParam (id, q.apvts.getRawParameterValue (id)->load() > 0.5f ? 0.0f : 1.0f); }
                    AudioBuffer<float> blk (y.getArrayOfWritePointers(), 2, s0, jmin (256, y.getNumSamples() - s0)); q.processBlock (blk, m);
                    for (int i = 0; i < blk.getNumSamples(); ++i) { const float v = blk.getSample (0, i); if (s0 > 256 * 40) worst = jmax (worst, (double) std::abs (v - prev)); prev = v; }
                }
                std::cout << " " << id << " " << String (worst / natural, 2);
            }
            std::cout << "  (1.00 = aucun clic ; INPUT +12 : x4 attendu)\n";
        }
        // ---------- audio : indépendance vis-à-vis de la taille des blocs et du mono
        {
            auto ref = sine (1000, -12, 0.8, fs), b2 = ref, b3 = ref;
            PreMixProcessor q1, q2, q3;
            for (auto* q : { &q1, &q2, &q3 }) { q->setParam ("model", 3); q->setParam ("input", 10); }
            q1.prepareToPlay (fs, 4096); q2.prepareToPlay (fs, 4096); q3.prepareToPlay (fs, 4096);
            runBs (q1, ref, 512); runBs (q2, b2, 17); runBs (q3, b3, 1);
            double e2 = 0, e3 = 0;
            for (int i = (int) (0.3 * fs); i < ref.getNumSamples(); ++i) { e2 = jmax (e2, (double) std::abs (ref.getSample (0, i) - b2.getSample (0, i))); e3 = jmax (e3, (double) std::abs (ref.getSample (0, i) - b3.getSample (0, i))); }
            AudioBuffer<float> mono (1, (int) (0.5 * fs));
            for (int n = 0; n < mono.getNumSamples(); ++n) mono.setSample (0, n, 0.25f * (float) std::sin (2 * MathConstants<double>::pi * 1000 * n / fs));
            PreMixProcessor qm; qm.setParam ("model", 4); qm.prepareToPlay (fs, 256); runBs (qm, mono, 256);
            bool ok = true; for (int n = 0; n < mono.getNumSamples(); ++n) if (! std::isfinite (mono.getSample (0, n))) ok = false;
            std::cout << "== audio : blocs de 17 / 1 echantillon vs 512 : ecart " << String (Decibels::gainToDecibels (e2, -200.0), 1) << " / "
                      << String (Decibels::gainToDecibels (e3, -200.0), 1) << " dB ; mono : " << (ok ? "ok" : "ERREUR") << "\n";
        }
        // ---------- audio : fréquences d'échantillonnage (latence annoncée = mesurée, réponse à 20 kHz, H2)
        {
            std::cout << "== audio : frequences d'echantillonnage (Vintage, 4X demande) ==\n";
            for (double r : { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 })
            {
                PreMixProcessor q; q.setParam ("model", 3); q.setParam ("xfmr", 0); q.prepareToPlay (r, 512);
                AudioBuffer<float> imp (2, (int) r / 2); imp.clear(); imp.setSample (0, 1000, 0.01f); imp.setSample (1, 1000, 0.01f);
                runBs (q, imp, 512);
                int pk = 0; float pv = 0; for (int i = 0; i < imp.getNumSamples(); ++i) if (std::abs (imp.getSample (0, i)) > pv) { pv = std::abs (imp.getSample (0, i)); pk = i; }
                PreMixProcessor q2; q2.setParam ("model", 3); q2.setParam ("xfmr", 0); q2.prepareToPlay (r, 512);
                auto y = sine (19000, -30, 0.6, r); runBs (q2, y, 512);
                const double g = Decibels::gainToDecibels (comp (y, 0, (int) (0.3 * r), 8192, 19000, r), -140.0) + 30.0;
                std::cout << "  " << String (r / 1000.0, 1) << " kHz : OS x" << q.osFactorShown.load() << ", latence annoncee " << q.getLatencySamples()
                          << " / mesuree " << (pk - 1000) << ", 19 kHz " << String (g, 2) << " dB\n";
            }
        }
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
    auto settle = [&] (int n, double db)
    {
        for (int i = 0; i < n; ++i) { auto z = sine (1000, db, 0.02, fs); run (p, z); ed.lastVuTime = Time::getMillisecondCounterHiRes() * 0.001 - 0.02; ed.timerCallback(); }
    };
    // pleine résolution du design (3600 x 1080), dans l'état du rendu de référence :
    // potards à 50 %, TUBE / TRACK / 4X / AUTO actifs, transformateur coupé, VU à 0 VU
    for (auto* id : { "input", "output", "hpf", "low", "mix", "high" })
        if (auto* q = p.apvts.getParameter (id)) q->setValueNotifyingHost (0.5f);
    set (p, "model", 0); set (p, "bus", 0); set (p, "autogain", 1); set (p, "xfmr", 0); set (p, "os", 1);
    p.prepareToPlay (fs, 256);
    ed.setSize (3600, 1080);
    ed.physScale = 1.0f;
    settle (60, -18);
    ed.statusTime = -10; ed.buildCaches (1.0f);
    for (auto& k : ed.knobs) for (int i = 0; i < 4; ++i) k->tick (1.0f);
    ed.repaint();
    snap (ed, "PreMix_3600.png", 1.0f);
    std::cout << "VU affiche : " << ed.vuDb << " VU\n";
    p.loadFactoryPreset (0);
    set (p, "input", 8); set (p, "output", -6); set (p, "high", 2); set (p, "low", 1); set (p, "hpf", 60);
    p.prepareToPlay (fs, 256);
    // fenêtre à 100 % (1600 x 480), écran HiDPI (x2)
    ed.setSize (1600, 480);
    settle (6, -26);
    ed.statusTime = -10; ed.buildCaches (2.0f);
    for (auto& k : ed.knobs) for (int i = 0; i < 4; ++i) k->tick (2.0f);
    snap (ed, "PreMix_apercu_2x.png", 2.0f);
    ed.showStatus ("INPUT   +8.0 dB"); ed.repaint();
    snap (ed, "PreMix_status_2x.png", 2.0f);
    ed.statusTime = -10;
    set (p, "model", 4); set (p, "bus", 1);
    settle (20, -14);
    ed.statusTime = -10; ed.repaint();
    snap (ed, "PreMix_apercu_crisp_2x.png", 2.0f);
    // taille par défaut (« 60 % » : 960 x 288)
    ed.setSize (960, 288);
    settle (4, -14);
    ed.statusTime = -10; ed.buildCaches (1.0f);
    for (auto& k : ed.knobs) for (int i = 0; i < 4; ++i) k->tick (1.0f);
    snap (ed, "PreMix_60.png", 1.0f);
    ed.setSize (1600, 480);
    settle (4, -14);
    ed.statusTime = -10; ed.buildCaches (1.0f);
    for (auto& k : ed.knobs) for (int i = 0; i < 4; ++i) k->tick (1.0f);
    snap (ed, "PreMix_100.png", 1.0f);
    // 1.1.4 : VU en mode entrée (libellé INPUT) et bouton VINTAGE pressé, à 2x
    {
        ed.setSize (1600, 480); ed.buildCaches (2.0f);
        p.meterMode = 0; ed.pressAmt[3] = 1.0f; ed.pressAmt[9] = 1.0f;
        snap (ed, "PreMix_input_press_2x.png", 2.0f);
        p.meterMode = 1; ed.pressAmt[3] = 0.0f; ed.pressAmt[9] = 0.0f;
        ed.buildCaches (1.0f);
    }

    // menu clic droit : arbre complet + rendu du sous-menu Plugin size (et Default size)
    {
        auto menu = ed.buildContextMenu();
        std::function<void (const PopupMenu&, int)> dump = [&] (const PopupMenu& pm, int depth)
        {
            for (PopupMenu::MenuItemIterator it (pm); it.next();)
            {
                auto& item = it.getItem();
                if (item.isSeparator) { std::cout << String::repeatedString ("  ", depth) << "----\n"; continue; }
                if (item.customComponent != nullptr) { std::cout << String::repeatedString ("  ", depth) << "[en-tete]\n"; continue; }
                std::cout << String::repeatedString ("  ", depth) << (item.isTicked ? "[x] " : "    ") << item.text << (item.subMenu ? "  >" : "") << "\n";
                if (item.subMenu && (item.text == "Plugin size" || item.text.startsWith ("Default size"))) dump (*item.subMenu, depth + 1);
            }
        };
        dump (menu, 0);
        auto renderMenu = [&] (const PopupMenu& pm, const char* file)
        {
            std::vector<PopupMenu::Item> items;
            for (PopupMenu::MenuItemIterator it (pm); it.next();) items.push_back (it.getItem());
            int w = 0, h = 14;
            for (auto& it : items) { int iw = 0, ih = 0; ed.menuLnf.getIdealPopupMenuItemSize (it.text, it.isSeparator, 24, iw, ih); w = jmax (w, iw + 30); h += ih; }
            Image img (Image::ARGB, w * 2, h * 2, true);
            Graphics g (img); g.addTransform (AffineTransform::scale (2.0f));
            ed.menuLnf.drawPopupMenuBackground (g, w, h);
            int y = 7;
            for (auto& it : items)
            {
                int iw = 0, ih = 0; ed.menuLnf.getIdealPopupMenuItemSize (it.text, it.isSeparator, 24, iw, ih);
                ed.menuLnf.drawPopupMenuItem (g, { 7, y, w - 14, ih }, it.isSeparator, true, false, it.isTicked, it.subMenu != nullptr, it.text, {}, nullptr, nullptr);
                y += ih;
            }
            File (String ("/tmp/shots2/") + file).deleteFile();
            FileOutputStream os (File (String ("/tmp/shots2/") + file)); PNGImageFormat().writeImageToStream (img, os);
            std::cout << "ecrit " << file << "\n";
        };
        for (PopupMenu::MenuItemIterator it (menu); it.next();)
            if (it.getItem().text == "Plugin size" && it.getItem().subMenu)
            {
                renderMenu (*it.getItem().subMenu, "menu_size.png");
                for (PopupMenu::MenuItemIterator j (*it.getItem().subMenu); j.next();)
                    if (j.getItem().subMenu) renderMenu (*j.getItem().subMenu, "menu_default.png");
            }
    }

    // anti-scintillement : (a) VU et écran identiques que la ligne d'état soit affichée ou non ; (b) deux dessins identiques ;
    // (c) après les flèches de presets : nom affiché, pas d'étoile, pas de ligne d'état
    {
        ed.setSize (1600, 480); ed.buildCaches (1.0f);
        for (auto& k : ed.knobs) for (int i = 0; i < 4; ++i) k->tick (1.0f);
        auto grab = [&] { return ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f); };
        auto same = [] (const Image& a, const Image& b, Rectangle<int> r)
        {
            int worst = 0;
            for (int y = r.getY(); y < r.getBottom(); ++y)
                for (int x = r.getX(); x < r.getRight(); ++x)
                {
                    const auto ca = a.getPixelAt (x, y), cb = b.getPixelAt (x, y);
                    worst = jmax (worst, std::abs (ca.getRed() - cb.getRed()), std::abs (ca.getGreen() - cb.getGreen()), std::abs (ca.getBlue() - cb.getBlue()));
                }
            return worst;
        };
        ed.statusTime = -10; ed.vuDb = -3.0f;
        const Image i0 = grab();
        ed.showStatus ("INPUT   +3.0 dB");
        const Image i1 = grab();
        const auto vu = ed.vuArea().toNearestInt(), led = ed.haloArea (0).toNearestInt().expanded (4);
        std::cout << "anti-scintillement (a) VU avec / sans ligne d'etat : ecart max " << same (i0, i1, vu)
                  << " ; LED : " << same (i0, i1, led) << "\n";
        const Image i2 = grab();
        std::cout << "anti-scintillement (b) deux dessins successifs : ecart max " << same (i1, i2, ed.getLocalBounds()) << "\n";
        ed.prevNextPreset (1); ed.timerCallback();
        std::cout << "anti-scintillement (c) apres fleche : preset '" << p.presetName << "', etoile " << (p.presetDirty.load() ? "oui" : "non")
                  << ", ligne d'etat " << (Time::getMillisecondCounterHiRes() * 0.001 - ed.statusTime < 2.5 ? "OUI (erreur)" : "non") << "\n";
        ed.knobs[0]->mouseWheelMove (MouseEvent (Desktop::getInstance().getMainMouseSource(), {}, {}, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                                 ed.knobs[0].get(), ed.knobs[0].get(), Time(), {}, Time(), 1, false), MouseWheelDetails { 0.0f, 1.0f, false, false, false });
        ed.timerCallback();
        std::cout << "apres un reglage : etoile " << (p.presetDirty.load() ? "oui" : "non (le processeur la met a la sauvegarde)")
                  << ", ligne d'etat " << (Time::getMillisecondCounterHiRes() * 0.001 - ed.statusTime < 2.5 ? "oui" : "NON (erreur)") << " : " << ed.status << "\n";
        // flou de mouvement : un grand saut de valeur, puis retour au net
        auto* in = p.apvts.getParameter ("input");
        in->setValueNotifyingHost (0.95f);
        ed.knobs[0]->tick (1.0f);
        snap (*ed.knobs[0], "knob_blur.png", 2.0f);
        for (int i = 0; i < 12; ++i) ed.knobs[0]->tick (1.0f);
        snap (*ed.knobs[0], "knob_net.png", 2.0f);
    }
    return 0;
}
