#pragma once

#include <juce_dsp/juce_dsp.h>

// Instellingen van de frequentiesplitter.
struct SplitSettings
{
    enum class Mode { semitones, hertz };

    Mode  mode          = Mode::semitones;
    float stepSemitones = 1.0f;    // bandbreedte in halve tonen (muzikaal, logaritmisch)
    float stepHz        = 100.0f;  // bandbreedte in Hz (lineair)
    float width         = 1.0f;    // 0 = mono, 1 = volledig links/rechts
    bool  swap          = false;   // links en rechts omwisselen

    bool operator== (const SplitSettings& o) const noexcept
    {
        return mode == o.mode
            && juce::exactlyEqual (stepSemitones, o.stepSemitones)
            && juce::exactlyEqual (stepHz, o.stepHz)
            && juce::exactlyEqual (width, o.width)
            && swap == o.swap;
    }
    bool operator!= (const SplitSettings& o) const noexcept { return ! (*this == o); }
};

// Mono in, stereo uit: het spectrum wordt in banden van "stap" breed verdeeld;
// band 0, 2, 4 … gaat naar links, band 1, 3, 5 … naar rechts.
//
// Werkt met een STFT (FFT met overlap-add, 75% overlap, sqrt-Hann-venster).
// Een frequentieband die smaller is dan één FFT-bin kan niet meer gescheiden worden;
// zulke banden worden netjes naar het midden gemengd in plaats van rommelig te klinken.
class SpectralSplitter
{
public:
    static constexpr float referenceHz   = 440.0f; // in halve-toonmodus valt elke noot (A=440) midden in een band
    static constexpr float edgeSharpness = 4.0f;   // hoe steil de overgang tussen twee banden is

    // Ruwe panning voor frequentie f: +1 = links, -1 = rechts.
    static float rawPan (float f, const SplitSettings& s) noexcept
    {
        if (f <= 0.0f)
            return 0.0f;

        const float p = s.mode == SplitSettings::Mode::hertz
                          ? f / s.stepHz
                          : 12.0f * std::log2 (f / referenceHz) / s.stepSemitones + 0.5f;

        return juce::jlimit (-1.0f, 1.0f, edgeSharpness * std::sin (juce::MathConstants<float>::pi * p));
    }

    // Panning zoals je hem hoort: gemiddeld over de breedte van één FFT-bin, inclusief breedte en wissel.
    static float pan (float f, float binWidth, const SplitSettings& s) noexcept
    {
        constexpr int n = 8;
        float sum = 0.0f;
        for (int i = 0; i < n; ++i)
            sum += rawPan (f + binWidth * (((float) i + 0.5f) / (float) n - 0.5f), s);

        const float p = sum / (float) n * juce::jlimit (0.0f, 1.0f, s.width);
        return s.swap ? -p : p;
    }

    // FFT-grootte zo kiezen dat een bin ~6 Hz breed is, ongeacht de samplerate.
    static int fftOrderFor (double sampleRate) noexcept
    {
        int order = 13; // 8192 @ 44.1/48 kHz
        while (sampleRate / (double) (1 << order) > 6.0 && order < 16)
            ++order;
        return order;
    }

    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        const int order = fftOrderFor (sampleRate);
        fft = std::make_unique<juce::dsp::FFT> (order);
        fftSize = 1 << order;
        hopSize = fftSize / 4;

        window.resize ((size_t) fftSize);
        for (int i = 0; i < fftSize; ++i)
            window[(size_t) i] = std::sqrt (0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (float) fftSize));

        inputRing.assign ((size_t) fftSize, 0.0f);
        outRingL.assign ((size_t) fftSize, 0.0f);
        outRingR.assign ((size_t) fftSize, 0.0f);
        fftL.assign ((size_t) fftSize * 2, 0.0f);
        fftR.assign ((size_t) fftSize * 2, 0.0f);
        gainL.assign ((size_t) fftSize / 2 + 1, 0.0f);
        gainR.assign ((size_t) fftSize / 2 + 1, 0.0f);

        masksDirty = true;
        reset();
    }

    void reset()
    {
        std::fill (inputRing.begin(), inputRing.end(), 0.0f);
        std::fill (outRingL.begin(), outRingL.end(), 0.0f);
        std::fill (outRingR.begin(), outRingR.end(), 0.0f);
        pos = 0;
        hopCounter = 0;
    }

    void setSettings (const SplitSettings& s) noexcept
    {
        if (s != settings)
        {
            settings = s;
            masksDirty = true;
        }
    }

    int getLatencySamples() const noexcept { return fftSize; }
    float getBinWidthHz() const noexcept  { return (float) (sampleRate / (double) fftSize); }

    void process (const float* in, float* outL, float* outR, int numSamples) noexcept
    {
        for (int i = 0; i < numSamples; ++i)
        {
            const auto p = (size_t) pos;
            inputRing[p] = in[i];
            outL[i] = outRingL[p];
            outR[i] = outRingR[p];
            outRingL[p] = 0.0f;
            outRingR[p] = 0.0f;

            pos = (pos + 1) % fftSize;

            if (++hopCounter == hopSize)
            {
                hopCounter = 0;
                processFrame();
            }
        }
    }

private:
    void updateMasks() noexcept
    {
        const float binWidth = getBinWidthHz();
        for (size_t k = 0; k < gainL.size(); ++k)
        {
            const float pn = pan ((float) k * binWidth, binWidth, settings);
            const float theta = (1.0f - pn) * juce::MathConstants<float>::pi * 0.25f; // equal-power
            gainL[k] = std::cos (theta);
            gainR[k] = std::sin (theta);
        }
        masksDirty = false;
    }

    void processFrame() noexcept
    {
        if (masksDirty)
            updateMasks();

        // Oudste sample staat op 'pos'.
        for (int i = 0; i < fftSize; ++i)
            fftL[(size_t) i] = inputRing[(size_t) ((pos + i) % fftSize)] * window[(size_t) i];
        std::fill (fftL.begin() + fftSize, fftL.end(), 0.0f);

        fft->performRealOnlyForwardTransform (fftL.data());
        std::copy (fftL.begin(), fftL.end(), fftR.begin());

        const int half = fftSize / 2;
        for (int k = 0; k <= half; ++k)
        {
            const float gl = gainL[(size_t) k], gr = gainR[(size_t) k];
            applyGain (k, gl, gr);
            if (k > 0 && k < half)
                applyGain (fftSize - k, gl, gr); // gespiegelde (negatieve) frequentie
        }

        fft->performRealOnlyInverseTransform (fftL.data());
        fft->performRealOnlyInverseTransform (fftR.data());

        // sqrt-Hann² met 75% overlap telt op tot 2 → schalen met 0,5.
        for (int i = 0; i < fftSize; ++i)
        {
            const float w = window[(size_t) i] * 0.5f;
            const auto p = (size_t) ((pos + i) % fftSize);
            outRingL[p] += fftL[(size_t) i] * w;
            outRingR[p] += fftR[(size_t) i] * w;
        }
    }

    void applyGain (int bin, float gl, float gr) noexcept
    {
        const auto re = (size_t) bin * 2, im = re + 1;
        fftL[re] *= gl; fftL[im] *= gl;
        fftR[re] *= gr; fftR[im] *= gr;
    }

    double sampleRate = 48000.0;
    std::unique_ptr<juce::dsp::FFT> fft;
    int fftSize = 0, hopSize = 0, pos = 0, hopCounter = 0;

    std::vector<float> window, inputRing, outRingL, outRingR, fftL, fftR, gainL, gainR;

    SplitSettings settings;
    bool masksDirty = true;
};
