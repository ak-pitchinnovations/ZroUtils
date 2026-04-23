#pragma once

#include <cmath>
#include <algorithm>

namespace zroutil {
namespace dsp {

// VCA compressor algorithm selector
enum class CompressorAlgorithm
{
    Clean = 0,  // SSL bus comp style: feed-forward, peak, hard knee
    Punch,      // Adaptive attack: faster for louder peaks, transient-preserving
    Glue,       // Feedback topology, soft knee, program-dependent release
    Crush,      // Aggressive limiter: ultra-fast attack, high ratio
    NumTypes
};

// Top-quality VCA compressor engine.
// Pure C++17, no JUCE dependency. All processing at double precision.
// Supports 4 algorithm characters with per-sample processing.
//
// Call updateCoefficients() once per coefficient chunk (not per sample).
// Call processSample() per sample per channel.
struct VCACompressor
{
    // Pre-computed envelope follower coefficients
    double attackCoeff  = 0.0;
    double releaseCoeff = 0.0;

    // Per-channel state (support up to 2 channels)
    double envState[2]    = {};  // envelope follower state (dB of gain reduction)
    double prevOutput[2]  = {};  // for feedback topology (Glue mode)
    double prevInputAbs[2]= {};  // for adaptive attack (Punch mode)

    double sampleRate = 44100.0;

    void prepare(double newSampleRate)
    {
        sampleRate = newSampleRate;
        reset();
    }

    void reset()
    {
        envState[0] = envState[1] = 0.0;
        prevOutput[0] = prevOutput[1] = 0.0;
        prevInputAbs[0] = prevInputAbs[1] = 0.0;
    }

    // Pre-compute attack/release coefficients. Call once per chunk.
    void updateCoefficients(double attackMs, double releaseMs, double currentSampleRate)
    {
        sampleRate = currentSampleRate;
        // One-pole exponential coefficients
        // coeff = exp(-1 / (time_s * sampleRate))
        // Larger coeff = slower response
        const double attackTimeSec  = std::max(attackMs * 0.001, 0.0001);
        const double releaseTimeSec = std::max(releaseMs * 0.001, 0.001);
        attackCoeff  = std::exp(-1.0 / (attackTimeSec * sampleRate));
        releaseCoeff = std::exp(-1.0 / (releaseTimeSec * sampleRate));
    }

    // Process a single sample.
    // thresholdDb: -60 to 0
    // ratio:       1 to 20 (or higher for Crush)
    // makeupDb:    0 to 30
    // mix:         0 to 1 (dry/wet)
    [[nodiscard]] double processSample(int channel, double input,
                                        CompressorAlgorithm algo,
                                        double thresholdDb, double ratio,
                                        double makeupDb, double mix)
    {
        switch (algo)
        {
            case CompressorAlgorithm::Clean:
                return processClean(channel, input, thresholdDb, ratio, makeupDb, mix);
            case CompressorAlgorithm::Punch:
                return processPunch(channel, input, thresholdDb, ratio, makeupDb, mix);
            case CompressorAlgorithm::Glue:
                return processGlue(channel, input, thresholdDb, ratio, makeupDb, mix);
            case CompressorAlgorithm::Crush:
                return processCrush(channel, input, thresholdDb, ratio, makeupDb, mix);
            case CompressorAlgorithm::NumTypes:
            default:
                return input;
        }
    }

private:
    // ---------------------------------------------------------------
    // Shared utility
    // ---------------------------------------------------------------

    static double gainToDb(double gain)
    {
        return 20.0 * std::log10(std::max(gain, 1e-20));
    }

    static double dbToGain(double db)
    {
        return std::pow(10.0, db / 20.0);
    }

    // Hard knee gain computer: returns dB of gain reduction (positive = more reduction)
    static double gainComputerHardKnee(double inputDb, double thresholdDb, double ratio)
    {
        const double overDb = inputDb - thresholdDb;
        if (overDb <= 0.0)
            return 0.0;
        return overDb * (1.0 - 1.0 / ratio);
    }

    // Soft knee gain computer: smooth transition around threshold
    static double gainComputerSoftKnee(double inputDb, double thresholdDb,
                                        double ratio, double kneeWidthDb)
    {
        const double halfKnee = kneeWidthDb * 0.5;
        const double overDb = inputDb - thresholdDb;

        if (overDb <= -halfKnee)
            return 0.0;

        if (overDb >= halfKnee)
            return overDb * (1.0 - 1.0 / ratio);

        // Within knee: quadratic interpolation
        const double x = overDb + halfKnee;
        return (1.0 - 1.0 / ratio) * x * x / (2.0 * kneeWidthDb);
    }

    // Apply envelope follower: smooths the gain reduction signal
    double applyEnvelope(int channel, double targetGrDb, double atkCoeff, double relCoeff) const
    {
        // Attack = gain reduction increasing (target > current)
        // Release = gain reduction decreasing (target < current)
        if (targetGrDb > envState[channel])
            return atkCoeff * envState[channel] + (1.0 - atkCoeff) * targetGrDb;
        else
            return relCoeff * envState[channel] + (1.0 - relCoeff) * targetGrDb;
    }

    // Apply gain reduction + makeup + mix
    static double applyGain(double input, double grDb, double makeupDb, double mix)
    {
        const double gainLinear = dbToGain(-grDb + makeupDb);
        const double wet = input * gainLinear;
        return input + mix * (wet - input);
    }

    // ---------------------------------------------------------------
    // Algorithm: Clean (SSL bus comp style)
    // Feed-forward, peak detection, hard knee
    // ---------------------------------------------------------------

    double processClean(int ch, double input, double thresholdDb,
                        double ratio, double makeupDb, double mix)
    {
        // Peak detection from input
        const double inputDb = gainToDb(std::abs(input));

        // Hard knee gain computation
        const double targetGrDb = gainComputerHardKnee(inputDb, thresholdDb, ratio);

        // Envelope follower
        envState[ch] = applyEnvelope(ch, targetGrDb, attackCoeff, releaseCoeff);

        return applyGain(input, envState[ch], makeupDb, mix);
    }

    // ---------------------------------------------------------------
    // Algorithm: Punch (adaptive attack)
    // Feed-forward, peak detection, hard knee
    // Attack speeds up with louder transients
    // ---------------------------------------------------------------

    double processPunch(int ch, double input, double thresholdDb,
                        double ratio, double makeupDb, double mix)
    {
        const double inputAbs = std::abs(input);
        const double inputDb = gainToDb(inputAbs);

        // Hard knee gain computation
        const double targetGrDb = gainComputerHardKnee(inputDb, thresholdDb, ratio);

        // Adaptive attack: faster for loud transients
        // Compute transient factor based on how fast the level is rising
        const double transientDelta = std::max(0.0, inputAbs - prevInputAbs[ch]);
        prevInputAbs[ch] = inputAbs;

        // Scale attack coefficient: more transient = less smoothing = faster attack
        // transientFactor goes from 0 (no transient) to ~1 (big transient)
        const double transientFactor = std::min(1.0, transientDelta * 8.0);

        // Blend between normal attack and instant (no smoothing)
        const double adaptiveAttack = attackCoeff * (1.0 - transientFactor * 0.7);

        // Envelope follower with adaptive attack
        envState[ch] = applyEnvelope(ch, targetGrDb, adaptiveAttack, releaseCoeff);

        return applyGain(input, envState[ch], makeupDb, mix);
    }

    // ---------------------------------------------------------------
    // Algorithm: Glue (feedback, soft knee, program-dependent release)
    // Feedback topology: detection from output, not input
    // Soft knee (6 dB), program-dependent release
    // ---------------------------------------------------------------

    double processGlue(int ch, double input, double thresholdDb,
                       double ratio, double makeupDb, double mix)
    {
        // Feedback topology: detect from previous output
        const double detectionLevel = std::abs(prevOutput[ch]);
        const double detectionDb = gainToDb(detectionLevel);

        // Soft knee gain computation (6 dB knee width)
        constexpr double kneeWidth = 6.0;
        const double targetGrDb = gainComputerSoftKnee(detectionDb, thresholdDb,
                                                         ratio, kneeWidth);

        // Program-dependent release: deeper compression = slower release
        // This creates the "glue" feel — sustained compression decays slowly
        const double depthFactor = std::min(1.0, envState[ch] / 12.0);
        const double progRelease = releaseCoeff + (1.0 - releaseCoeff) * depthFactor * 0.5;

        // Envelope follower
        envState[ch] = applyEnvelope(ch, targetGrDb, attackCoeff, progRelease);

        // Apply gain and store output for feedback
        const double output = applyGain(input, envState[ch], makeupDb, mix);
        prevOutput[ch] = output;

        return output;
    }

    // ---------------------------------------------------------------
    // Algorithm: Crush (aggressive limiter)
    // Feed-forward, peak detection, hard knee
    // Ultra-fast attack (max 0.1ms), effective ratio ≥ 20:1
    // ---------------------------------------------------------------

    double processCrush(int ch, double input, double thresholdDb,
                        double ratio, double makeupDb, double mix)
    {
        const double inputDb = gainToDb(std::abs(input));

        // Force high ratio for limiter behavior (at least 20:1)
        const double effectiveRatio = std::max(ratio, 20.0);

        // Hard knee gain computation with aggressive ratio
        const double targetGrDb = gainComputerHardKnee(inputDb, thresholdDb, effectiveRatio);

        // Ultra-fast attack: clamp to 0.1ms max
        // Compute a very fast attack coefficient
        const double crushAttackTime = std::min(0.0001, 1.0 / (sampleRate * 0.5)); // 0.1ms or faster
        const double crushAttack = std::exp(-1.0 / (crushAttackTime * sampleRate));

        // Use the faster of user attack or crush attack
        const double effectiveAttack = std::min(attackCoeff, crushAttack);

        // Envelope follower
        envState[ch] = applyEnvelope(ch, targetGrDb, effectiveAttack, releaseCoeff);

        return applyGain(input, envState[ch], makeupDb, mix);
    }
};

} // namespace dsp
} // namespace zroutil
