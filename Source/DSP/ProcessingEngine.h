#pragma once

#include <JuceHeader.h>
#include "CytomicSVF.h"
#include "Distortion.h"
#include "Compressor.h"
#include "Stutterizer.h"

namespace zroutil {

class ProcessingEngine
{
public:
    ProcessingEngine();
    ~ProcessingEngine();

    void prepare(double sampleRate, int samplesPerBlock, int numChannels);
    void reset();

    // All parameters are raw 0-1 (or enum index) values.
    struct Parameters
    {
        float filterPosition = 0.5f;   // 0=LP, 0.5=bypass, 1=HP
        float resonance      = 0.0f;   // 0..1
        float filterDrive    = 0.0f;   // 0..1 (filter feedback saturation)
        int   distortionType = 0;      // DistortionType enum
        float distortionDrive = 0.0f;  // 0..1
        float distortionMix  = 1.0f;   // 0..1 dry/wet

        // Compressor
        int   compAlgorithm   = 0;      // CompressorAlgorithm enum
        float compThreshold   = 0.0f;   // dB (-60 to 0)
        float compRatio       = 1.0f;   // 1:1 to 20:1
        float compAttack      = 10.0f;  // ms (0.1 to 100)
        float compRelease     = 100.0f; // ms (10 to 1000)
        float compMakeup      = 0.0f;   // dB (0 to 30)
        float compMix         = 1.0f;   // 0..1 dry/wet

        // Stutterizer
        int   stutterMode     = 0;      // 0=Free, 1=Sync
        float stutterRate     = 4.0f;   // Hz (0.5 to 40)
        int   stutterDivision = 3;      // 0=1/1 through 5=1/32
        float stutterMix      = 1.0f;   // 0..1 dry/wet

        // Gains
        float inputGainDb     = 0.0f;   // dB (-24 to +24)
        float outputGainDb    = 0.0f;   // dB (-24 to +24)

        // Module bypass
        bool  filterBypass    = false;
        bool  distBypass      = false;
        bool  compBypass      = false;
        bool  stutterBypass   = false;

        // Tempo
        double bpm            = 120.0;

        // Routing (24 permutations of 4 modules)
        int   chainOrder      = 0;      // 0-23
        int   oversamplingIndex = 1;    // 0=1x, 1=2x, 2=4x
    };

    void processBlock(juce::AudioBuffer<float>& buffer, const Parameters& params);
    int getLatencySamples() const;

private:
    // Module identifier for chain ordering
    enum class Module { Filter = 0, Distortion = 1, Compressor = 2, Stutterizer = 3 };

    // All 24 permutations of 4 modules (lexicographic order by first module)
    static constexpr Module F = Module::Filter;
    static constexpr Module D = Module::Distortion;
    static constexpr Module C = Module::Compressor;
    static constexpr Module S = Module::Stutterizer;

    static constexpr Module chainOrders[24][4] = {
        {F,D,C,S}, {F,D,S,C}, {F,C,D,S}, {F,C,S,D}, {F,S,D,C}, {F,S,C,D},
        {D,F,C,S}, {D,F,S,C}, {D,C,F,S}, {D,C,S,F}, {D,S,F,C}, {D,S,C,F},
        {C,F,D,S}, {C,F,S,D}, {C,D,F,S}, {C,D,S,F}, {C,S,F,D}, {C,S,D,F},
        {S,F,D,C}, {S,F,C,D}, {S,D,F,C}, {S,D,C,F}, {S,C,F,D}, {S,C,D,F},
    };

    struct DjFilterMapping
    {
        double cutoffHz;
        double lpGain;
        double hpGain;
        double dryGain;
    };

    [[nodiscard]] DjFilterMapping mapFilterPosition(double position) const;

    // Process one sample through each module
    double processFilterSample(int ch, double input, double cutoff, double res,
                               double filterDrv, double lpG, double hpG, double dryG);
    double processDistortionSample(int ch, double input, dsp::DistortionType type,
                                    double distDrv, double distMix);
    double processCompressorSample(int ch, double input, dsp::CompressorAlgorithm algo,
                                    double threshold, double ratio,
                                    double makeup, double mix);
    double processStutterSample(int ch, double input, double mix);

    dsp::CytomicSVF svf;
    dsp::DistortionEngine distortion;
    dsp::VCACompressor compressor;
    dsp::Stutterizer stutterizer;

    // Smoothed parameters — filter
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Linear> smoothedCutoff;
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Linear> smoothedResonance;
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Linear> smoothedFilterDrive;
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Linear> smoothedLpGain;
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Linear> smoothedHpGain;
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Linear> smoothedDryGain;

    // Smoothed parameters — distortion
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Linear> smoothedDistDrive;
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Linear> smoothedDistMix;

    // Smoothed parameters — gains
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Linear> smoothedInputGain;
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Linear> smoothedOutputGain;

    // Smoothed parameters — stutterizer
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Linear> smoothedStutterMix;

    // Smoothed parameters — compressor
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Linear> smoothedCompThreshold;
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Linear> smoothedCompRatio;
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Linear> smoothedCompAttack;
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Linear> smoothedCompRelease;
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Linear> smoothedCompMakeup;
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Linear> smoothedCompMix;

    // Oversampling
    std::unique_ptr<juce::dsp::Oversampling<double>> oversamplers[3];
    int currentOversamplingIndex = 0;

    juce::AudioBuffer<double> doubleBuffer;
    double baseSampleRate = 44100.0;
    int numChannels = 2;
};

} // namespace zroutil
