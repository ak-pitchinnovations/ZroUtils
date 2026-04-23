#pragma once

#include <JuceHeader.h>
#include "DSP/ProcessingEngine.h"
#include "UI/AudioBufferFifo.h"

class ZroUtilsProcessor : public juce::AudioProcessor
{
public:
    ZroUtilsProcessor();
    ~ZroUtilsProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Lock-free FIFOs for waveform display
    AudioBufferFifo inputWaveformFifo{4096};
    AudioBufferFifo outputWaveformFifo{4096};

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    zroutil::ProcessingEngine engine;

    // Cached atomic parameter pointers — filter
    std::atomic<float>* filterPositionParam = nullptr;
    std::atomic<float>* resonanceParam = nullptr;
    std::atomic<float>* filterDriveParam = nullptr;

    // Cached atomic parameter pointers — distortion
    std::atomic<float>* distortionTypeParam = nullptr;
    std::atomic<float>* distortionDriveParam = nullptr;
    std::atomic<float>* distortionMixParam = nullptr;

    // Cached atomic parameter pointers — compressor
    std::atomic<float>* compAlgorithmParam = nullptr;
    std::atomic<float>* compThresholdParam = nullptr;
    std::atomic<float>* compRatioParam = nullptr;
    std::atomic<float>* compAttackParam = nullptr;
    std::atomic<float>* compReleaseParam = nullptr;
    std::atomic<float>* compMakeupParam = nullptr;
    std::atomic<float>* compMixParam = nullptr;

    // Cached atomic parameter pointers — stutterizer
    std::atomic<float>* stutterModeParam     = nullptr;
    std::atomic<float>* stutterRateParam     = nullptr;
    std::atomic<float>* stutterDivisionParam = nullptr;
    std::atomic<float>* stutterMixParam      = nullptr;

    // Cached atomic parameter pointers — gains
    std::atomic<float>* inputGainParam = nullptr;
    std::atomic<float>* outputGainParam = nullptr;

    // Cached atomic parameter pointers — bypass
    std::atomic<float>* pluginBypassParam = nullptr;
    std::atomic<float>* filterBypassParam = nullptr;
    std::atomic<float>* distBypassParam = nullptr;
    std::atomic<float>* compBypassParam = nullptr;
    std::atomic<float>* stutterBypassParam = nullptr;

    // Cached atomic parameter pointers — routing / global
    std::atomic<float>* chainOrderParam = nullptr;
    std::atomic<float>* oversamplingParam = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ZroUtilsProcessor)
};
