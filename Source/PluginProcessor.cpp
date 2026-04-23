#include "PluginProcessor.h"
#include "PluginEditor.h"

ZroUtilsProcessor::ZroUtilsProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    // Filter
    filterPositionParam  = apvts.getRawParameterValue("filterPosition");
    resonanceParam       = apvts.getRawParameterValue("resonance");
    filterDriveParam     = apvts.getRawParameterValue("filterDrive");

    // Distortion
    distortionTypeParam  = apvts.getRawParameterValue("distortionType");
    distortionDriveParam = apvts.getRawParameterValue("distortionDrive");
    distortionMixParam   = apvts.getRawParameterValue("distortionMix");

    // Compressor
    compAlgorithmParam   = apvts.getRawParameterValue("compAlgorithm");
    compThresholdParam   = apvts.getRawParameterValue("compThreshold");
    compRatioParam       = apvts.getRawParameterValue("compRatio");
    compAttackParam      = apvts.getRawParameterValue("compAttack");
    compReleaseParam     = apvts.getRawParameterValue("compRelease");
    compMakeupParam      = apvts.getRawParameterValue("compMakeup");
    compMixParam         = apvts.getRawParameterValue("compMix");

    // Gains
    inputGainParam       = apvts.getRawParameterValue("inputGain");
    outputGainParam      = apvts.getRawParameterValue("outputGain");

    // Stutterizer
    stutterModeParam     = apvts.getRawParameterValue("stutterMode");
    stutterRateParam     = apvts.getRawParameterValue("stutterRate");
    stutterDivisionParam = apvts.getRawParameterValue("stutterDivision");
    stutterMixParam      = apvts.getRawParameterValue("stutterMix");

    // Bypass
    pluginBypassParam    = apvts.getRawParameterValue("pluginBypass");
    filterBypassParam    = apvts.getRawParameterValue("filterBypass");
    distBypassParam      = apvts.getRawParameterValue("distBypass");
    compBypassParam      = apvts.getRawParameterValue("compBypass");
    stutterBypassParam   = apvts.getRawParameterValue("stutterBypass");

    // Routing / global
    chainOrderParam      = apvts.getRawParameterValue("chainOrder");
    oversamplingParam    = apvts.getRawParameterValue("oversampling");
}

ZroUtilsProcessor::~ZroUtilsProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout
ZroUtilsProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // --- Filter parameters ---
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"filterPosition", 1},
        "Filter",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.5f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"resonance", 1},
        "Resonance",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"filterDrive", 1},
        "Filter Drive",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.0f));

    // --- Distortion parameters ---
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"distortionType", 1},
        "Distortion Type",
        juce::StringArray{"Soft Clip", "Hard Clip", "Tape", "Foldback",
                          "Sine", "Bitcrush", "Rectify", "Diode"},
        0));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"distortionDrive", 1},
        "Distortion Drive",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"distortionMix", 1},
        "Distortion Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        1.0f));

    // --- Compressor parameters ---
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"compAlgorithm", 1},
        "Compressor Algorithm",
        juce::StringArray{"Clean", "Punch", "Glue", "Crush"},
        0));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"compThreshold", 1},
        "Compressor Threshold",
        juce::NormalisableRange<float>(-60.0f, 0.0f, 0.1f),
        0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"compRatio", 1},
        "Compressor Ratio",
        juce::NormalisableRange<float>(1.0f, 20.0f, 0.1f, 0.5f),
        1.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"compAttack", 1},
        "Compressor Attack",
        juce::NormalisableRange<float>(0.1f, 100.0f, 0.1f, 0.4f),
        10.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"compRelease", 1},
        "Compressor Release",
        juce::NormalisableRange<float>(10.0f, 1000.0f, 1.0f, 0.4f),
        100.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"compMakeup", 1},
        "Compressor Makeup",
        juce::NormalisableRange<float>(0.0f, 30.0f, 0.1f),
        0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"compMix", 1},
        "Compressor Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        1.0f));

    // --- Stutterizer parameters ---
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"stutterMode", 1},
        "Stutter Mode",
        juce::StringArray{"Free", "Sync"},
        0));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"stutterRate", 1},
        "Stutter Rate",
        juce::NormalisableRange<float>(0.5f, 40.0f, 0.01f, 0.4f),
        4.0f));

    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"stutterDivision", 1},
        "Stutter Division",
        juce::StringArray{"1/1", "1/2", "1/4", "1/8", "1/16", "1/32"},
        3));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"stutterMix", 1},
        "Stutter Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        1.0f));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{"stutterBypass", 1},
        "Stutter Bypass",
        false));

    // --- Input / Output Gain ---
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"inputGain", 1},
        "Input Gain",
        juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f),
        0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"outputGain", 1},
        "Output Gain",
        juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f),
        0.0f));

    // --- Bypass ---
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{"pluginBypass", 1},
        "Plugin Bypass",
        false));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{"filterBypass", 1},
        "Filter Bypass",
        false));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{"distBypass", 1},
        "Distortion Bypass",
        false));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{"compBypass", 1},
        "Compressor Bypass",
        false));

    // --- Routing (24 permutations of 4 modules) ---
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"chainOrder", 3},
        "Chain Order",
        juce::StringArray{
            "F>D>C>S", "F>D>S>C", "F>C>D>S", "F>C>S>D", "F>S>D>C", "F>S>C>D",
            "D>F>C>S", "D>F>S>C", "D>C>F>S", "D>C>S>F", "D>S>F>C", "D>S>C>F",
            "C>F>D>S", "C>F>S>D", "C>D>F>S", "C>D>S>F", "C>S>F>D", "C>S>D>F",
            "S>F>D>C", "S>F>C>D", "S>D>F>C", "S>D>C>F", "S>C>F>D", "S>C>D>F"},
        0));

    // --- Global ---
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"oversampling", 1},
        "Oversampling",
        juce::StringArray{"1x", "2x", "4x"},
        1));

    return layout;
}

void ZroUtilsProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    engine.prepare(sampleRate, samplesPerBlock, getTotalNumOutputChannels());
    setLatencySamples(engine.getLatencySamples());
    inputWaveformFifo.reset();
    outputWaveformFifo.reset();
}

void ZroUtilsProcessor::releaseResources()
{
    engine.reset();
}

bool ZroUtilsProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& mainOutput = layouts.getMainOutputChannelSet();
    const auto& mainInput = layouts.getMainInputChannelSet();

    if (mainOutput != juce::AudioChannelSet::mono()
        && mainOutput != juce::AudioChannelSet::stereo())
        return false;

    return mainOutput == mainInput;
}

void ZroUtilsProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                      juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto totalNumInputChannels = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    if (buffer.getNumSamples() == 0)
        return;

    // Capture input waveform (before processing)
    inputWaveformFifo.pushStereoAsMono(buffer, buffer.getNumSamples());

    const bool pluginBypassed = pluginBypassParam->load() > 0.5f;

    if (!pluginBypassed)
    {
        zroutil::ProcessingEngine::Parameters params;

        // Filter
        params.filterPosition  = filterPositionParam->load();
        params.resonance       = resonanceParam->load();
        params.filterDrive     = filterDriveParam->load();

        // Distortion
        params.distortionType  = static_cast<int>(distortionTypeParam->load());
        params.distortionDrive = distortionDriveParam->load();
        params.distortionMix   = distortionMixParam->load();

        // Compressor
        params.compAlgorithm   = static_cast<int>(compAlgorithmParam->load());
        params.compThreshold   = compThresholdParam->load();
        params.compRatio       = compRatioParam->load();
        params.compAttack      = compAttackParam->load();
        params.compRelease     = compReleaseParam->load();
        params.compMakeup      = compMakeupParam->load();
        params.compMix         = compMixParam->load();

        // Gains
        params.inputGainDb   = inputGainParam->load();
        params.outputGainDb  = outputGainParam->load();

        // Stutterizer
        params.stutterMode     = static_cast<int>(stutterModeParam->load());
        params.stutterRate     = stutterRateParam->load();
        params.stutterDivision = static_cast<int>(stutterDivisionParam->load());
        params.stutterMix      = stutterMixParam->load();

        // Module bypass
        params.filterBypass  = filterBypassParam->load() > 0.5f;
        params.distBypass    = distBypassParam->load() > 0.5f;
        params.compBypass    = compBypassParam->load() > 0.5f;
        params.stutterBypass = stutterBypassParam->load() > 0.5f;

        // BPM from host playhead
        if (auto* playHead = getPlayHead())
        {
            if (auto posInfo = playHead->getPosition())
            {
                if (auto bpm = posInfo->getBpm())
                    params.bpm = *bpm;
            }
        }

        // Routing / global
        params.chainOrder        = static_cast<int>(chainOrderParam->load());
        params.oversamplingIndex = static_cast<int>(oversamplingParam->load());

        engine.processBlock(buffer, params);
        setLatencySamples(engine.getLatencySamples());
    }

    // Capture output waveform (after processing)
    outputWaveformFifo.pushStereoAsMono(buffer, buffer.getNumSamples());
}

void ZroUtilsProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    auto xml = state.createXml();
    copyXmlToBinary(*xml, destData);
}

void ZroUtilsProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary(data, sizeInBytes);
    if (xml && xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

const juce::String ZroUtilsProcessor::getName() const { return "ZRO Chain"; }
bool ZroUtilsProcessor::acceptsMidi() const { return false; }
bool ZroUtilsProcessor::producesMidi() const { return false; }
double ZroUtilsProcessor::getTailLengthSeconds() const { return 0.0; }
int ZroUtilsProcessor::getNumPrograms() { return 1; }
int ZroUtilsProcessor::getCurrentProgram() { return 0; }
void ZroUtilsProcessor::setCurrentProgram(int) {}
const juce::String ZroUtilsProcessor::getProgramName(int) { return {}; }
void ZroUtilsProcessor::changeProgramName(int, const juce::String&) {}
bool ZroUtilsProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* ZroUtilsProcessor::createEditor()
{
    return new ZroUtilsEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ZroUtilsProcessor();
}
