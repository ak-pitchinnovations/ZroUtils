#pragma once

#include <cmath>
#include <algorithm>

namespace zroutil {
namespace dsp {

enum class DistortionType
{
    SoftClip = 0, // tanh tube saturation
    HardClip,     // transistor hard clip
    Tape,         // asymmetric tape bias
    Foldback,     // wavefolding
    Sine,         // sin() waveshaper
    Bitcrush,     // bit depth + sample rate reduction
    Rectify,      // full-wave rectification
    Diode,        // asymmetric diode model
    NumTypes
};

// Pure C++17 distortion engine with first-order ADAA anti-aliasing.
// No JUCE dependency. All processing at double precision.
struct DistortionEngine
{
    // Per-channel ADAA state (previous input sample)
    double prevInput[2] = {};

    // Bitcrusher state: sample-and-hold per channel
    double holdSample[2] = {};
    double holdCounter[2] = {};

    void reset()
    {
        prevInput[0] = prevInput[1] = 0.0;
        holdSample[0] = holdSample[1] = 0.0;
        holdCounter[0] = holdCounter[1] = 0.0;
    }

    // ---------------------------------------------------------------
    // Transfer functions f(x) for each distortion type
    // drive: pre-gain (1.0 to 20.0, mapped from 0-1 externally)
    // ---------------------------------------------------------------

    static double softClipF(double x, double g)
    {
        const double tg = std::tanh(g);
        return (tg > 1e-10) ? std::tanh(g * x) / tg : x;
    }

    static double hardClipF(double x, double g)
    {
        return std::clamp(g * x, -1.0, 1.0);
    }

    static double tapeF(double x, double g)
    {
        // Asymmetric: positive side saturates normally,
        // negative side saturates softer (simulates tape bias = even harmonics)
        if (x >= 0.0)
            return std::tanh(g * x);
        else
            return std::tanh(g * x * 0.8) * 1.25;
    }

    static double foldbackF(double x, double g)
    {
        return std::sin(g * x * M_PI * 0.5);
    }

    static double sineF(double x, double g)
    {
        return std::sin(g * x);
    }

    static double rectifyF(double x, double /*g*/)
    {
        return std::abs(x);
    }

    static double diodeF(double x, double g)
    {
        // Asymmetric exponential: models forward-biased diode
        const double ax = std::abs(g * x);
        return std::copysign(1.0 - std::exp(-ax), x);
    }

    // ---------------------------------------------------------------
    // Antiderivatives F(x) for first-order ADAA
    // ADAA: y[n] = (F(x[n]) - F(x[n-1])) / (x[n] - x[n-1])
    // ---------------------------------------------------------------

    static double softClipAD(double x, double g)
    {
        const double tg = std::tanh(g);
        if (tg < 1e-10 || std::abs(g) < 1e-10) return x * x * 0.5;
        // antiderivative of tanh(g*x)/tanh(g) = log(cosh(g*x)) / (g * tanh(g))
        return std::log(std::cosh(std::clamp(g * x, -50.0, 50.0))) / (g * tg);
    }

    static double hardClipAD(double x, double g)
    {
        // antiderivative of clamp(g*x, -1, 1)
        const double gx = g * x;
        if (gx <= -1.0)
            return -x;          // integral of -1
        else if (gx >= 1.0)
            return x;           // integral of 1
        else
            return g * x * x * 0.5; // integral of g*x
    }

    static double tapeAD(double x, double g)
    {
        if (x >= 0.0)
            return (std::abs(g) > 1e-10) ?
                std::log(std::cosh(std::clamp(g * x, -50.0, 50.0))) / g : x * x * 0.5;
        else
        {
            const double g2 = g * 0.8;
            return (std::abs(g2) > 1e-10) ?
                1.25 * std::log(std::cosh(std::clamp(g2 * x, -50.0, 50.0))) / g2 : x * x * 0.5;
        }
    }

    static double foldbackAD(double x, double g)
    {
        // antiderivative of sin(g*x*pi/2) = -cos(g*x*pi/2) / (g*pi/2)
        const double k = g * M_PI * 0.5;
        return (std::abs(k) > 1e-10) ? -std::cos(k * x) / k : x;
    }

    static double sineAD(double x, double g)
    {
        // antiderivative of sin(g*x) = -cos(g*x) / g
        return (std::abs(g) > 1e-10) ? -std::cos(g * x) / g : x;
    }

    static double rectifyAD(double x, double /*g*/)
    {
        // antiderivative of |x| = x*|x|/2
        return x * std::abs(x) * 0.5;
    }

    static double diodeAD(double x, double g)
    {
        // antiderivative of sign(x)*(1-exp(-|g*x|))
        // = |x| + sign(x)*exp(-|g*x|)/g
        const double ax = std::abs(x);
        const double ag = std::abs(g);
        if (ag < 1e-10) return x * x * 0.5;
        return ax + std::copysign(std::exp(-ag * ax) / ag, x);
    }

    // ---------------------------------------------------------------
    // Process a single sample with ADAA
    // ---------------------------------------------------------------

    // Map drive parameter (0-1) to gain value
    static double mapDrive(double driveParam)
    {
        // Exponential mapping: 0→1x, 0.5→~4.5x, 1→20x
        return 1.0 + 19.0 * driveParam * driveParam;
    }

    double processSample(int channel, double input, DistortionType type,
                         double driveParam, double mix)
    {
        const double g = mapDrive(driveParam);
        const double dry = input;
        double wet;

        if (type == DistortionType::Bitcrush)
        {
            // Bitcrusher: no ADAA (intentionally aliased)
            // Drive controls bit depth reduction: 0=clean, 1=extreme
            const double bits = 16.0 - driveParam * 14.0; // 16 bits to 2 bits
            const double levels = std::pow(2.0, bits);
            wet = std::round(input * levels) / levels;

            // Optional sample rate reduction at higher drive
            if (driveParam > 0.5)
            {
                const double decimation = 1.0 + (driveParam - 0.5) * 2.0 * 15.0; // 1x to 16x
                holdCounter[channel] += 1.0;
                if (holdCounter[channel] >= decimation)
                {
                    holdCounter[channel] = 0.0;
                    holdSample[channel] = wet;
                }
                wet = holdSample[channel];
            }
        }
        else
        {
            // Apply first-order ADAA for continuous waveshapers
            const double x0 = prevInput[channel];
            const double x1 = input;
            const double diff = x1 - x0;

            constexpr double epsilon = 1e-5;

            if (std::abs(diff) > epsilon)
            {
                const double F1 = antiderivative(x1, g, type);
                const double F0 = antiderivative(x0, g, type);
                wet = (F1 - F0) / diff;
            }
            else
            {
                // Fallback: direct evaluation when samples are nearly equal
                wet = transfer(x1, g, type);
            }
        }

        prevInput[channel] = input;

        // Dry/wet mix
        return dry + mix * (wet - dry);
    }

private:
    static double transfer(double x, double g, DistortionType type)
    {
        switch (type)
        {
            case DistortionType::SoftClip:  return softClipF(x, g);
            case DistortionType::HardClip:  return hardClipF(x, g);
            case DistortionType::Tape:      return tapeF(x, g);
            case DistortionType::Foldback:  return foldbackF(x, g);
            case DistortionType::Sine:      return sineF(x, g);
            case DistortionType::Rectify:   return rectifyF(x, g);
            case DistortionType::Diode:     return diodeF(x, g);
            case DistortionType::Bitcrush:
            case DistortionType::NumTypes:
            default:                        return x;
        }
    }

    static double antiderivative(double x, double g, DistortionType type)
    {
        switch (type)
        {
            case DistortionType::SoftClip:  return softClipAD(x, g);
            case DistortionType::HardClip:  return hardClipAD(x, g);
            case DistortionType::Tape:      return tapeAD(x, g);
            case DistortionType::Foldback:  return foldbackAD(x, g);
            case DistortionType::Sine:      return sineAD(x, g);
            case DistortionType::Rectify:   return rectifyAD(x, g);
            case DistortionType::Diode:     return diodeAD(x, g);
            case DistortionType::Bitcrush:
            case DistortionType::NumTypes:
            default:                        return x * x * 0.5;
        }
    }
};

} // namespace dsp
} // namespace zroutil
