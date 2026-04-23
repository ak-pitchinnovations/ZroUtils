#include "ProcessingEngine.h"

namespace zroutil {

ProcessingEngine::ProcessingEngine() = default;
ProcessingEngine::~ProcessingEngine() = default;

void ProcessingEngine::prepare(double sampleRate, int samplesPerBlock, int channels)
{
    baseSampleRate = sampleRate;
    numChannels = channels;

    doubleBuffer.setSize(channels, samplesPerBlock);

    for (int i = 0; i < 3; ++i)
    {
        oversamplers[i] = std::make_unique<juce::dsp::Oversampling<double>>(
            channels, i,
            juce::dsp::Oversampling<double>::filterHalfBandPolyphaseIIR, true);
        oversamplers[i]->initProcessing(static_cast<size_t>(samplesPerBlock));
    }

    svf.prepare(sampleRate);
    compressor.prepare(sampleRate);
    stutterizer.prepare(sampleRate, samplesPerBlock);

    constexpr double smoothTime = 0.02;

    // Filter smoothing
    smoothedCutoff.reset(sampleRate, smoothTime);
    smoothedResonance.reset(sampleRate, smoothTime);
    smoothedFilterDrive.reset(sampleRate, smoothTime);
    smoothedLpGain.reset(sampleRate, smoothTime);
    smoothedHpGain.reset(sampleRate, smoothTime);
    smoothedDryGain.reset(sampleRate, smoothTime);

    smoothedCutoff.setCurrentAndTargetValue(1000.0);
    smoothedResonance.setCurrentAndTargetValue(0.0);
    smoothedFilterDrive.setCurrentAndTargetValue(0.0);
    smoothedLpGain.setCurrentAndTargetValue(0.0);
    smoothedHpGain.setCurrentAndTargetValue(0.0);
    smoothedDryGain.setCurrentAndTargetValue(1.0);

    // Distortion smoothing
    smoothedDistDrive.reset(sampleRate, smoothTime);
    smoothedDistMix.reset(sampleRate, smoothTime);

    smoothedDistDrive.setCurrentAndTargetValue(0.0);
    smoothedDistMix.setCurrentAndTargetValue(1.0);

    // Gain smoothing
    smoothedInputGain.reset(sampleRate, smoothTime);
    smoothedOutputGain.reset(sampleRate, smoothTime);
    smoothedInputGain.setCurrentAndTargetValue(1.0);
    smoothedOutputGain.setCurrentAndTargetValue(1.0);

    // Compressor smoothing
    smoothedCompThreshold.reset(sampleRate, smoothTime);
    smoothedCompRatio.reset(sampleRate, smoothTime);
    smoothedCompAttack.reset(sampleRate, smoothTime);
    smoothedCompRelease.reset(sampleRate, smoothTime);
    smoothedCompMakeup.reset(sampleRate, smoothTime);
    smoothedCompMix.reset(sampleRate, smoothTime);

    smoothedCompThreshold.setCurrentAndTargetValue(0.0);
    smoothedCompRatio.setCurrentAndTargetValue(1.0);
    smoothedCompAttack.setCurrentAndTargetValue(10.0);
    smoothedCompRelease.setCurrentAndTargetValue(100.0);
    smoothedCompMakeup.setCurrentAndTargetValue(0.0);
    smoothedCompMix.setCurrentAndTargetValue(1.0);

    // Stutterizer smoothing
    smoothedStutterMix.reset(sampleRate, smoothTime);
    smoothedStutterMix.setCurrentAndTargetValue(1.0);

    reset();
}

void ProcessingEngine::reset()
{
    svf.reset();
    distortion.reset();
    compressor.reset();
    stutterizer.reset();
    for (auto& os : oversamplers)
        if (os) os->reset();
}

ProcessingEngine::DjFilterMapping ProcessingEngine::mapFilterPosition(double position) const
{
    DjFilterMapping m{};

    constexpr double bypassCenter = 0.5;
    constexpr double bypassHalfWidth = 0.05;
    constexpr double fadeWidth = 0.05;

    constexpr double lpEnd = bypassCenter - bypassHalfWidth - fadeWidth;
    constexpr double lpFadeEnd = bypassCenter - bypassHalfWidth;
    constexpr double hpFadeStart = bypassCenter + bypassHalfWidth;
    constexpr double hpStart = bypassCenter + bypassHalfWidth + fadeWidth;

    constexpr double logMin = 2.995732; // ln(20)
    constexpr double logMax = 9.903488; // ln(20000)

    if (position < lpEnd)
    {
        const double t = position / lpEnd;
        m.cutoffHz = std::exp(logMin + t * (logMax - logMin));
        m.lpGain = 1.0;
        m.hpGain = 0.0;
        m.dryGain = 0.0;
    }
    else if (position < lpFadeEnd)
    {
        const double t = (position - lpEnd) / fadeWidth;
        m.cutoffHz = 20000.0;
        m.lpGain = 1.0 - t;
        m.hpGain = 0.0;
        m.dryGain = t;
    }
    else if (position <= hpFadeStart)
    {
        m.cutoffHz = 1000.0;
        m.lpGain = 0.0;
        m.hpGain = 0.0;
        m.dryGain = 1.0;
    }
    else if (position < hpStart)
    {
        const double t = (position - hpFadeStart) / fadeWidth;
        m.cutoffHz = 20.0;
        m.hpGain = t;
        m.lpGain = 0.0;
        m.dryGain = 1.0 - t;
    }
    else
    {
        const double t = (position - hpStart) / (1.0 - hpStart);
        m.cutoffHz = std::exp(logMin + t * (logMax - logMin));
        m.hpGain = 1.0;
        m.lpGain = 0.0;
        m.dryGain = 0.0;
    }

    return m;
}

double ProcessingEngine::processFilterSample(int ch, double input, double cutoff,
                                              double res, double filterDrv,
                                              double lpG, double hpG, double dryG)
{
    svf.updateCoefficients(cutoff, res);
    auto outputs = svf.processSample(ch, input, filterDrv);
    return outputs.low * lpG + outputs.high * hpG + input * dryG;
}

double ProcessingEngine::processDistortionSample(int ch, double input,
                                                   dsp::DistortionType type,
                                                   double distDrv, double distMix)
{
    if (distDrv < 0.001 && distMix < 0.001)
        return input;

    return distortion.processSample(ch, input, type, distDrv, distMix);
}

double ProcessingEngine::processCompressorSample(int ch, double input,
                                                   dsp::CompressorAlgorithm algo,
                                                   double threshold, double ratio,
                                                   double makeup, double mix)
{
    // Bypass when ratio=1:1 and mix is zero
    if (ratio <= 1.001 && mix < 0.001)
        return input;

    return compressor.processSample(ch, input, algo, threshold, ratio, makeup, mix);
}

double ProcessingEngine::processStutterSample(int ch, double input, double mix)
{
    if (mix < 0.001)
        return input;

    return stutterizer.processSample(ch, input, mix);
}

int ProcessingEngine::getLatencySamples() const
{
    if (oversamplers[currentOversamplingIndex])
        return static_cast<int>(
            std::ceil(oversamplers[currentOversamplingIndex]->getLatencyInSamples()));
    return 0;
}

void ProcessingEngine::processBlock(juce::AudioBuffer<float>& buffer,
                                     const Parameters& params)
{
    const int numSamples = buffer.getNumSamples();
    const int channels = buffer.getNumChannels();

    const int osIdx = std::clamp(params.oversamplingIndex, 0, 2);
    currentOversamplingIndex = osIdx;

    // Map DJ knob
    auto mapping = mapFilterPosition(static_cast<double>(params.filterPosition));

    // Set smoothed targets — filter
    smoothedCutoff.setTargetValue(mapping.cutoffHz);
    smoothedResonance.setTargetValue(static_cast<double>(params.resonance));
    smoothedFilterDrive.setTargetValue(static_cast<double>(params.filterDrive));
    smoothedLpGain.setTargetValue(mapping.lpGain);
    smoothedHpGain.setTargetValue(mapping.hpGain);
    smoothedDryGain.setTargetValue(mapping.dryGain);

    // Set smoothed targets — gains (dB to linear)
    smoothedInputGain.setTargetValue(std::pow(10.0, static_cast<double>(params.inputGainDb) / 20.0));
    smoothedOutputGain.setTargetValue(std::pow(10.0, static_cast<double>(params.outputGainDb) / 20.0));

    // Set smoothed targets — distortion
    smoothedDistDrive.setTargetValue(static_cast<double>(params.distortionDrive));
    smoothedDistMix.setTargetValue(static_cast<double>(params.distortionMix));

    // Set smoothed targets — compressor
    smoothedCompThreshold.setTargetValue(static_cast<double>(params.compThreshold));
    smoothedCompRatio.setTargetValue(static_cast<double>(params.compRatio));
    smoothedCompAttack.setTargetValue(static_cast<double>(params.compAttack));
    smoothedCompRelease.setTargetValue(static_cast<double>(params.compRelease));
    smoothedCompMakeup.setTargetValue(static_cast<double>(params.compMakeup));
    smoothedCompMix.setTargetValue(static_cast<double>(params.compMix));

    // Set smoothed targets — stutterizer
    smoothedStutterMix.setTargetValue(static_cast<double>(params.stutterMix));

    const auto distType = static_cast<dsp::DistortionType>(
        std::clamp(params.distortionType, 0, static_cast<int>(dsp::DistortionType::NumTypes) - 1));
    const auto compAlgo = static_cast<dsp::CompressorAlgorithm>(
        std::clamp(params.compAlgorithm, 0, static_cast<int>(dsp::CompressorAlgorithm::NumTypes) - 1));
    const int orderIdx = std::clamp(params.chainOrder, 0, 23);
    const bool filterBypassed  = params.filterBypass;
    const bool distBypassed    = params.distBypass;
    const bool compBypassed    = params.compBypass;
    const bool stutterBypassed = params.stutterBypass;

    // Float to double
    doubleBuffer.setSize(channels, numSamples, false, false, true);
    for (int ch = 0; ch < channels; ++ch)
    {
        const float* src = buffer.getReadPointer(ch);
        double* dst = doubleBuffer.getWritePointer(ch);
        for (int i = 0; i < numSamples; ++i)
            dst[i] = static_cast<double>(src[i]);
    }

    juce::dsp::AudioBlock<double> block(doubleBuffer);

    const auto osFactor = oversamplers[osIdx]->getOversamplingFactor();
    const double effectiveSampleRate = baseSampleRate * static_cast<double>(osFactor);
    svf.sampleRate = effectiveSampleRate;

    // Update stutterizer rate
    if (params.stutterMode == 0) // Free Hz
        stutterizer.updateRate(static_cast<double>(params.stutterRate), effectiveSampleRate);
    else // Tempo Sync
        stutterizer.updateRateFromTempo(params.stutterDivision, params.bpm, effectiveSampleRate);

    if (osIdx > 0)
    {
        auto osBlock = oversamplers[osIdx]->processSamplesUp(block);
        const int osNumSamples = static_cast<int>(osBlock.getNumSamples());

        constexpr int kCoeffInterval = 32;

        for (int start = 0; start < osNumSamples; start += kCoeffInterval)
        {
            const int end = std::min(start + kCoeffInterval, osNumSamples);
            const int baseSamplesInChunk = std::max(1, (end - start) / static_cast<int>(osFactor));

            double cutoff{}, res{}, fDrv{}, lpG{}, hpG{}, dryG{}, dDrv{}, dMix{};
            double cThresh{}, cRatio{}, cAtk{}, cRel{}, cMakeup{}, cMix{};
            double sMix{};
            double inGain{}, outGain{};

            for (int s = 0; s < baseSamplesInChunk; ++s)
            {
                cutoff  = smoothedCutoff.getNextValue();
                res     = smoothedResonance.getNextValue();
                fDrv    = smoothedFilterDrive.getNextValue();
                lpG     = smoothedLpGain.getNextValue();
                hpG     = smoothedHpGain.getNextValue();
                dryG    = smoothedDryGain.getNextValue();
                dDrv    = smoothedDistDrive.getNextValue();
                dMix    = smoothedDistMix.getNextValue();
                cThresh = smoothedCompThreshold.getNextValue();
                cRatio  = smoothedCompRatio.getNextValue();
                cAtk    = smoothedCompAttack.getNextValue();
                cRel    = smoothedCompRelease.getNextValue();
                cMakeup = smoothedCompMakeup.getNextValue();
                cMix    = smoothedCompMix.getNextValue();
                sMix    = smoothedStutterMix.getNextValue();
                inGain  = smoothedInputGain.getNextValue();
                outGain = smoothedOutputGain.getNextValue();
            }

            svf.updateCoefficients(cutoff, res);
            compressor.updateCoefficients(cAtk, cRel, effectiveSampleRate);

            for (int i = start; i < end; ++i)
            {
                for (int ch = 0; ch < channels; ++ch)
                {
                    double* data = osBlock.getChannelPointer(static_cast<size_t>(ch));
                    double sample = data[i] * inGain;

                    // 4-module chain dispatch
                    for (int slot = 0; slot < 4; ++slot)
                    {
                        switch (chainOrders[orderIdx][slot])
                        {
                            case Module::Filter:
                                if (!filterBypassed)
                                {
                                    auto outs = svf.processSample(ch, sample, fDrv);
                                    sample = outs.low * lpG + outs.high * hpG + sample * dryG;
                                }
                                break;
                            case Module::Distortion:
                                if (!distBypassed)
                                    sample = processDistortionSample(ch, sample, distType, dDrv, dMix);
                                break;
                            case Module::Compressor:
                                if (!compBypassed)
                                    sample = processCompressorSample(ch, sample, compAlgo,
                                                                      cThresh, cRatio, cMakeup, cMix);
                                break;
                            case Module::Stutterizer:
                                if (!stutterBypassed)
                                    sample = processStutterSample(ch, sample, sMix);
                                break;
                        }
                    }

                    data[i] = sample * outGain;
                }
            }
        }

        oversamplers[osIdx]->processSamplesDown(block);
    }
    else
    {
        for (int i = 0; i < numSamples; ++i)
        {
            const double cutoff  = smoothedCutoff.getNextValue();
            const double res     = smoothedResonance.getNextValue();
            const double fDrv    = smoothedFilterDrive.getNextValue();
            const double lpG     = smoothedLpGain.getNextValue();
            const double hpG     = smoothedHpGain.getNextValue();
            const double dryG    = smoothedDryGain.getNextValue();
            const double dDrv    = smoothedDistDrive.getNextValue();
            const double dMix    = smoothedDistMix.getNextValue();
            const double cThresh = smoothedCompThreshold.getNextValue();
            const double cRatio  = smoothedCompRatio.getNextValue();
            const double cAtk    = smoothedCompAttack.getNextValue();
            const double cRel    = smoothedCompRelease.getNextValue();
            const double cMakeup = smoothedCompMakeup.getNextValue();
            const double cMix    = smoothedCompMix.getNextValue();
            const double sMix    = smoothedStutterMix.getNextValue();
            const double inGain  = smoothedInputGain.getNextValue();
            const double outGain = smoothedOutputGain.getNextValue();

            svf.updateCoefficients(cutoff, res);
            compressor.updateCoefficients(cAtk, cRel, effectiveSampleRate);

            for (int ch = 0; ch < channels; ++ch)
            {
                double* data = doubleBuffer.getWritePointer(ch);
                double sample = data[i] * inGain;

                // 4-module chain dispatch
                for (int slot = 0; slot < 4; ++slot)
                {
                    switch (chainOrders[orderIdx][slot])
                    {
                        case Module::Filter:
                            if (!filterBypassed)
                            {
                                auto outs = svf.processSample(ch, sample, fDrv);
                                sample = outs.low * lpG + outs.high * hpG + sample * dryG;
                            }
                            break;
                        case Module::Distortion:
                            if (!distBypassed)
                                sample = processDistortionSample(ch, sample, distType, dDrv, dMix);
                            break;
                        case Module::Compressor:
                            if (!compBypassed)
                                sample = processCompressorSample(ch, sample, compAlgo,
                                                                  cThresh, cRatio, cMakeup, cMix);
                            break;
                        case Module::Stutterizer:
                            if (!stutterBypassed)
                                sample = processStutterSample(ch, sample, sMix);
                            break;
                    }
                }

                data[i] = sample * outGain;
            }
        }
    }

    // Double to float
    for (int ch = 0; ch < channels; ++ch)
    {
        const double* src = doubleBuffer.getReadPointer(ch);
        float* dst = buffer.getWritePointer(ch);
        for (int i = 0; i < numSamples; ++i)
            dst[i] = static_cast<float>(src[i]);
    }
}

} // namespace zroutil
