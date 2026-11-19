// Test voor SpectralSplitter: sinustonen erin, kijken of ze aan de juiste kant uitkomen.
// Bouwen met:  cmake -B build -DWAGITA_BUILD_TESTS=ON && cmake --build build --target SplitterTests

#include "../Source/SpectralSplitter.h"
#include <cstdio>

namespace
{
    int failures = 0;

    void check (bool ok, const char* what)
    {
        std::printf ("%s  %s\n", ok ? "OK  " : "FOUT", what);
        if (! ok)
            ++failures;
    }

    struct Result { float rmsL, rmsR, maxErrVsCentre; };

    // Speelt een sinus af in onregelmatige blokgroottes en meet het RMS-niveau links/rechts
    // nadat de latency en één FFT-frame voorbij zijn.
    Result run (float freq, const SplitSettings& s, double sr = 48000.0)
    {
        SpectralSplitter sp;
        sp.prepare (sr);
        sp.setSettings (s);

        const int total = (int) sr * 2;
        std::vector<float> in ((size_t) total), L ((size_t) total), R ((size_t) total);
        for (int i = 0; i < total; ++i)
            in[(size_t) i] = 0.5f * std::sin (juce::MathConstants<float>::twoPi * freq * (float) i / (float) sr);

        const int blocks[] = { 333, 64, 1024, 17, 512 };
        for (int done = 0, b = 0; done < total; ++b)
        {
            const int n = std::min (blocks[b % 5], total - done);
            sp.process (in.data() + done, L.data() + done, R.data() + done, n);
            done += n;
        }

        const int lat = sp.getLatencySamples();
        const int start = lat * 2;
        double sl = 0, sr2 = 0;
        float maxErr = 0.0f;
        for (int i = start; i < total; ++i)
        {
            sl  += (double) L[(size_t) i] * L[(size_t) i];
            sr2 += (double) R[(size_t) i] * R[(size_t) i];
            // Ter controle bij breedte 0: L moet gelijk zijn aan 0,707 × de vertraagde input.
            maxErr = std::max (maxErr, std::abs (L[(size_t) i] - 0.70710678f * in[(size_t) (i - lat)]));
        }
        const double n = total - start;
        return { (float) std::sqrt (sl / n), (float) std::sqrt (sr2 / n), maxErr };
    }

    float dB (float x) { return 20.0f * std::log10 (std::max (x, 1.0e-9f)); }

    void expectSide (float freq, const SplitSettings& s, bool left, const char* label)
    {
        const auto r = run (freq, s);
        const float diff = dB (r.rmsL) - dB (r.rmsR);
        char msg[200];
        std::snprintf (msg, sizeof (msg), "%-34s %8.2f Hz → L %6.1f dB  R %6.1f dB  (verwacht %s)",
                       label, (double) freq, (double) dB (r.rmsL), (double) dB (r.rmsR), left ? "links" : "rechts");
        check (left ? diff > 30.0f : diff < -30.0f, msg);
    }
}

int main()
{
    SplitSettings hz;
    hz.mode = SplitSettings::Mode::hertz;
    hz.stepHz = 1000.0f;
    expectSide (500.0f,  hz, true,  "Hz-modus, stap 1000 Hz");
    expectSide (1500.0f, hz, false, "Hz-modus, stap 1000 Hz");
    expectSide (2500.0f, hz, true,  "Hz-modus, stap 1000 Hz");
    expectSide (7500.0f, hz, false, "Hz-modus, stap 1000 Hz");

    hz.stepHz = 50.0f;
    expectSide (125.0f, hz, true,  "Hz-modus, stap 50 Hz");
    expectSide (175.0f, hz, false, "Hz-modus, stap 50 Hz");

    SplitSettings semi; // standaard: 1 halve toon
    expectSide (440.0f,    semi, true,  "halve tonen, stap 1 (A4)");
    expectSide (466.164f,  semi, false, "halve tonen, stap 1 (A#4)");
    expectSide (493.883f,  semi, true,  "halve tonen, stap 1 (B4)");
    expectSide (1760.0f,   semi, true,  "halve tonen, stap 1 (A6)");
    expectSide (1864.66f,  semi, false, "halve tonen, stap 1 (A#6)");

    semi.swap = true;
    expectSide (440.0f, semi, false, "halve tonen, L/R gewisseld (A4)");
    semi.swap = false;

    semi.stepSemitones = 12.0f; // octaafbanden: A4 links, A5 rechts
    expectSide (440.0f, semi, true,  "halve tonen, stap 12 (A4)");
    expectSide (880.0f, semi, false, "halve tonen, stap 12 (A5)");

    {
        // Breedte 0: perfecte mono, L = R = -3 dB, sample-nauwkeurig vertraagd met de gemelde latency.
        SplitSettings mono;
        mono.width = 0.0f;
        const auto r = run (1234.0f, mono);
        char msg[160];
        std::snprintf (msg, sizeof (msg), "breedte 0: L = R, max. afwijking %.6f", (double) r.maxErrVsCentre);
        check (r.maxErrVsCentre < 1.0e-3f && std::abs (r.rmsL - r.rmsR) < 1.0e-4f, msg);
    }
    {
        // Stap 1 Hz is fijner dan een FFT-bin (~6 Hz): moet netjes naar het midden gaan, zonder gat.
        SplitSettings tiny;
        tiny.mode = SplitSettings::Mode::hertz;
        tiny.stepHz = 1.0f;
        const auto r = run (1003.3f, tiny);
        const float sum = r.rmsL * r.rmsL + r.rmsR * r.rmsR; // vermogen hoort ~behouden te blijven
        char msg[160];
        std::snprintf (msg, sizeof (msg), "stap 1 Hz: midden (L %.1f dB, R %.1f dB)", (double) dB (r.rmsL), (double) dB (r.rmsR));
        check (std::abs (dB (r.rmsL) - dB (r.rmsR)) < 3.0f && sum > 0.5f * 0.125f, msg);
    }

    std::printf ("\n%s (%d fout)\n", failures == 0 ? "ALLE TESTS GESLAAGD" : "TESTS MISLUKT", failures);
    return failures == 0 ? 0 : 1;
}
