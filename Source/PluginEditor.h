#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class ZroUtilsLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ZroUtilsLookAndFeel();

    juce::Typeface::Ptr getTypefaceForFont(const juce::Font& font) override;

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override;

    void drawButtonText(juce::Graphics& g, juce::TextButton& button,
                         bool shouldDrawButtonAsHighlighted,
                         bool shouldDrawButtonAsDown) override;

private:
    juce::Typeface::Ptr latoRegular;
    juce::Typeface::Ptr latoBold;
};

// A draggable module panel
class ModulePanel : public juce::Component
{
public:
    ModulePanel();

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

    juce::String title;
    juce::Colour accentColor;
    bool isDragging = false;
    int dragOffsetX = 0;
    int slotIndex = 0;   // 0..3
    int moduleType = 0;  // 0=filter, 1=distortion, 2=compressor, 3=stutterizer
    bool bypassed = false;

    std::function<void(int fromSlot, int toSlot)> onSwapRequested;
};

class ZroUtilsEditor : public juce::AudioProcessorEditor,
                       private juce::AudioProcessorValueTreeState::Listener,
                       private juce::Timer
{
public:
    explicit ZroUtilsEditor(ZroUtilsProcessor& p);
    ~ZroUtilsEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    int findNearestSlot(int pixelX) const;
    void swapModulesInSlots(int slotA, int slotB);

    // Fluid drag animation
    void beginDrag(ModulePanel* panel);
    void updateDragPreview(ModulePanel* panel);
    void endDrag(ModulePanel* panel);

private:
    void timerCallback() override;
    void parameterChanged(const juce::String& parameterID, float newValue) override;
    void layoutPanels(bool animate);

    void layoutFilterControls();
    void layoutDistortionControls();
    void layoutCompressorControls();
    void layoutStutterControls();

    void drainFifo(AudioBufferFifo& fifo, std::array<float, 512>& displayBuffer);
    void paintWaveform(juce::Graphics& g,
                       const std::array<float, 512>& samples,
                       juce::Rectangle<int> bounds,
                       juce::Colour accentColor);

    // Convert between moduleOrder array and chain index (0-23)
    static int moduleOrderToChainIndex(const std::array<int, 4>& order);
    static std::array<int, 4> chainIndexToModuleOrder(int idx);

    ZroUtilsProcessor& processorRef;
    ZroUtilsLookAndFeel lookAndFeel;

    // Display buffers
    std::array<float, 512> inputDisplayBuffer{};
    std::array<float, 512> outputDisplayBuffer{};

    // Waveform pixel bounds
    juce::Rectangle<int> inputWaveformBounds;
    juce::Rectangle<int> outputWaveformBounds;

    // Four draggable panels
    ModulePanel filterPanel;
    ModulePanel distortionPanel;
    ModulePanel compressorPanel;
    ModulePanel stutterizerPanel;

    // Module order: moduleOrder[slot] = module index (0=filter, 1=dist, 2=comp, 3=stutter)
    std::array<int, 4> moduleOrder = {0, 1, 2, 3};

    // Slot X positions (computed in resized)
    int slotX[4] = {};
    int panelW = 280;

    // Filter controls (children of filterPanel)
    juce::Slider filterKnob;
    juce::Label filterLabel;
    juce::Slider resonanceKnob;
    juce::Label resonanceLabel;
    juce::Slider filterDriveKnob;
    juce::Label filterDriveLabel;

    // Distortion controls (children of distortionPanel)
    juce::ComboBox distTypeBox;
    juce::Label distTypeLabel;
    juce::Slider distDriveKnob;
    juce::Label distDriveLabel;
    juce::Slider distMixKnob;
    juce::Label distMixLabel;

    // Compressor controls (children of compressorPanel)
    juce::ComboBox compAlgoBox;
    juce::Label compAlgoLabel;
    juce::Slider compThresholdKnob;
    juce::Label compThresholdLabel;
    juce::Slider compRatioKnob;
    juce::Label compRatioLabel;
    juce::Slider compAttackKnob;
    juce::Label compAttackLabel;
    juce::Slider compReleaseKnob;
    juce::Label compReleaseLabel;
    juce::Slider compMakeupKnob;
    juce::Label compMakeupLabel;
    juce::Slider compMixKnob;
    juce::Label compMixLabel;

    // Stutterizer controls (children of stutterizerPanel)
    juce::ComboBox stutterModeBox;
    juce::Label stutterModeLabel;
    juce::Slider stutterRateKnob;
    juce::Label stutterRateLabel;
    juce::ComboBox stutterDivisionBox;
    juce::Label stutterDivisionLabel;
    juce::Slider stutterMixKnob;
    juce::Label stutterMixLabel;

    // Input / Output gain (flanking the panels)
    juce::Slider inputGainKnob;
    juce::Label inputGainLabel;
    juce::Slider outputGainKnob;
    juce::Label outputGainLabel;

    // Bypass buttons
    juce::TextButton pluginBypassBtn;
    juce::TextButton filterBypassBtn;
    juce::TextButton distBypassBtn;
    juce::TextButton compBypassBtn;
    juce::TextButton stutterBypassBtn;

    // Global controls
    juce::ComboBox oversamplingBox;
    juce::Label oversamplingLabel;

    // Hidden combo for APVTS binding
    juce::ComboBox chainOrderBox;

    // Attachments
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<SliderAttachment> filterAttachment;
    std::unique_ptr<SliderAttachment> resonanceAttachment;
    std::unique_ptr<SliderAttachment> filterDriveAttachment;
    std::unique_ptr<ComboBoxAttachment> distTypeAttachment;
    std::unique_ptr<SliderAttachment> distDriveAttachment;
    std::unique_ptr<SliderAttachment> distMixAttachment;
    std::unique_ptr<ComboBoxAttachment> compAlgoAttachment;
    std::unique_ptr<SliderAttachment> compThresholdAttachment;
    std::unique_ptr<SliderAttachment> compRatioAttachment;
    std::unique_ptr<SliderAttachment> compAttackAttachment;
    std::unique_ptr<SliderAttachment> compReleaseAttachment;
    std::unique_ptr<SliderAttachment> compMakeupAttachment;
    std::unique_ptr<SliderAttachment> compMixAttachment;
    std::unique_ptr<ComboBoxAttachment> stutterModeAttachment;
    std::unique_ptr<SliderAttachment> stutterRateAttachment;
    std::unique_ptr<ComboBoxAttachment> stutterDivisionAttachment;
    std::unique_ptr<SliderAttachment> stutterMixAttachment;
    std::unique_ptr<SliderAttachment> inputGainAttachment;
    std::unique_ptr<SliderAttachment> outputGainAttachment;

    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<ButtonAttachment> pluginBypassAttachment;
    std::unique_ptr<ButtonAttachment> filterBypassAttachment;
    std::unique_ptr<ButtonAttachment> distBypassAttachment;
    std::unique_ptr<ButtonAttachment> compBypassAttachment;
    std::unique_ptr<ButtonAttachment> stutterBypassAttachment;

    std::unique_ptr<ComboBoxAttachment> chainOrderAttachment;
    std::unique_ptr<ComboBoxAttachment> oversamplingAttachment;

    juce::ComponentAnimator animator;

    // Fluid drag state
    ModulePanel* draggingPanel = nullptr;
    std::array<int, 4> previewOrder = {0, 1, 2, 3};
    int dragTargetSlot = -1;
    bool suppressLayoutOnParamChange = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ZroUtilsEditor)
};
