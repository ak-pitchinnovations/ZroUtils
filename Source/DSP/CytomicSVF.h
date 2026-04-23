#pragma once

#include <cmath>
#include <algorithm>

namespace zroutil {
namespace dsp {

// Cytomic/Simper trapezoidal-integrated State Variable Filter.
// Based on Andrew Simper's "Solving the continuous SVF equations using
// trapezoidal integration and equivalent currents" technical paper.
//
// Pure C++17, no JUCE dependency. All processing at double precision.
// Supports nonlinear tanh saturation in the feedback path for analog warmth.

struct CytomicSVF
{
    // Filter coefficients
    double a1 = 0.0;
    double a2 = 0.0;
    double a3 = 0.0;
    double k  = 2.0; // damping coefficient (stored for output mixing)

    // Per-channel integrator states (support up to 2 channels)
    double ic1eq[2] = {};
    double ic2eq[2] = {};

    double sampleRate = 44100.0;

    struct Outputs
    {
        double low;
        double band;
        double high;
    };

    void prepare(double newSampleRate)
    {
        sampleRate = newSampleRate;
        reset();
    }

    void reset()
    {
        ic1eq[0] = ic1eq[1] = 0.0;
        ic2eq[0] = ic2eq[1] = 0.0;
    }

    // Recalculate coefficients.
    // cutoffHz:  20 to sampleRate*0.499
    // resonance: 0.0 (no resonance) to 1.0 (self-oscillation)
    void updateCoefficients(double cutoffHz, double resonance)
    {
        cutoffHz = std::clamp(cutoffHz, 20.0, sampleRate * 0.499);
        resonance = std::clamp(resonance, 0.0, 1.0);

        // Frequency warping via trapezoidal integration
        const double g = std::tan(M_PI * cutoffHz / sampleRate);

        // Damping: k=2 means no resonance, k=0 means self-oscillation
        k = 2.0 - 2.0 * resonance;

        // Precomputed coefficients (Simper's paper)
        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    // Process a single sample with optional nonlinear saturation.
    // channel: 0 or 1
    // driveAmount: 0.0 = linear, 1.0 = full tanh saturation
    [[nodiscard]] Outputs processSample(int channel, double input, double driveAmount)
    {
        const double s1 = ic1eq[channel];
        const double s2 = ic2eq[channel];

        // Core SVF tick
        const double v3 = input - s2;
        double v1 = a1 * s1 + a2 * v3;
        double v2 = s2 + a2 * s1 + a3 * v3;

        // Nonlinear saturation in the feedback path.
        // tanh limits resonance peak and creates frequency-shaped harmonics.
        if (driveAmount > 0.0)
        {
            const double driveGain = 1.0 + driveAmount * 3.0;
            const double invDriveGain = 1.0 / driveGain;

            // Saturate bandpass state (tames resonance peak)
            const double v1Sat = std::tanh(v1 * driveGain) * invDriveGain;
            v1 = v1 + driveAmount * (v1Sat - v1);

            // Saturate lowpass state (prevents integrator accumulation, models supply rails)
            const double v2Sat = std::tanh(v2 * driveGain) * invDriveGain;
            v2 = v2 + driveAmount * (v2Sat - v2);
        }

        // Update integrator states (trapezoidal identity)
        ic1eq[channel] = 2.0 * v1 - s1;
        ic2eq[channel] = 2.0 * v2 - s2;

        return {
            v2,                         // low
            v1,                         // band
            input - k * v1 - v2         // high
        };
    }
};

} // namespace dsp
} // namespace zroutil
