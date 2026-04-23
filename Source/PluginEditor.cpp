#include "PluginEditor.h"
#include "BinaryData.h"

namespace colors {
    // Neutral dark gray hierarchy
    static const juce::Colour deepBg       {0xff1e1e22};
    static const juce::Colour background   {0xff2a2a2e};
    static const juce::Colour panelBg      {0xff242428};
    static const juce::Colour panelHover   {0xff303034};
    static const juce::Colour knobBody     {0xff333338};
    static const juce::Colour knobRing     {0xff404046};
    static const juce::Colour controlTrack {0xff3a3a40};
    static const juce::Colour border       {0xff4a4a52};

    // Accents
    static const juce::Colour lpColor      {0xffe63e8c};  // Filter LP: magenta-pink
    static const juce::Colour hpColor      {0xff56c8d8};  // Filter HP: cyan
    static const juce::Colour distColor    {0xffe88a3a};  // Distortion: warm orange
    static const juce::Colour compColor    {0xff40c8a0};  // Compressor: teal-green
    static const juce::Colour stuttColor   {0xff9b59b6};  // Stutter: purple/violet

    // Text
    static const juce::Colour textPrimary  {0xffd8d8dc};
    static const juce::Colour textSecondary{0xff8e8e98};
    static const juce::Colour textMuted    {0xff5a5a64};
    static const juce::Colour thumbColor   {0xffc8c8d0};
}

// --- LookAndFeel ---

ZroUtilsLookAndFeel::ZroUtilsLookAndFeel()
{
    latoRegular = juce::Typeface::createSystemTypefaceFor(
        BinaryData::LatoRegular_ttf, BinaryData::LatoRegular_ttfSize);
    latoBold = juce::Typeface::createSystemTypefaceFor(
        BinaryData::LatoBold_ttf, BinaryData::LatoBold_ttfSize);

    setColour(juce::Slider::rotarySliderFillColourId, colors::lpColor);
    setColour(juce::Slider::rotarySliderOutlineColourId, colors::controlTrack);
    setColour(juce::Slider::thumbColourId, colors::thumbColor);
    setColour(juce::Label::textColourId, colors::textSecondary);
    setColour(juce::ComboBox::backgroundColourId, colors::knobBody);
    setColour(juce::ComboBox::textColourId, colors::textPrimary);
    setColour(juce::ComboBox::outlineColourId, colors::border);
    setColour(juce::PopupMenu::backgroundColourId, colors::panelBg);
    setColour(juce::PopupMenu::textColourId, colors::textPrimary);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, colors::controlTrack);
    setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
}

juce::Typeface::Ptr ZroUtilsLookAndFeel::getTypefaceForFont(const juce::Font& font)
{
    if (font.isBold())
        return latoBold;
    return latoRegular;
}

void ZroUtilsLookAndFeel::drawRotarySlider(
    juce::Graphics& g, int x, int y, int width, int height,
    float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
    juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(4.0f);
    const auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) / 2.0f;
    const auto centreX = bounds.getCentreX();
    const auto centreY = bounds.getCentreY();
    const auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    const bool isFilterKnob = slider.getName() == "Filter";
    const bool isDistKnob = slider.getName().startsWith("Dist");
    const bool isCompKnob = slider.getName().startsWith("Comp");
    const bool isStutterKnob = slider.getName().startsWith("Stutter");
    const bool isGainKnob = slider.getName() == "InGain" || slider.getName() == "OutGain";
    const float midAngle = (rotaryStartAngle + rotaryEndAngle) * 0.5f;

    juce::Colour accentColor;
    if (isFilterKnob)
        accentColor = (angle < midAngle) ? colors::lpColor : colors::hpColor;
    else if (isDistKnob)
        accentColor = colors::distColor;
    else if (isCompKnob)
        accentColor = colors::compColor;
    else if (isStutterKnob)
        accentColor = colors::stuttColor;
    else if (isGainKnob)
        accentColor = colors::textSecondary;
    else
        accentColor = colors::lpColor;

    const float outerRadius = radius - 2.0f;
    const float arcWidth = radius * 0.12f;
    const float arcRadius = outerRadius - arcWidth * 0.5f;
    const float bodyRadius = outerRadius - arcWidth - 2.0f;

    // Drop shadow
    {
        juce::ColourGradient shadowGrad(
            juce::Colours::black.withAlpha(0.35f), centreX, centreY + bodyRadius * 0.3f,
            juce::Colours::transparentBlack, centreX, centreY + outerRadius + 6.0f, true);
        g.setGradientFill(shadowGrad);
        g.fillEllipse(centreX - outerRadius - 2.0f, centreY - outerRadius + 2.0f,
                      (outerRadius + 2.0f) * 2.0f, (outerRadius + 2.0f) * 2.0f);
    }

    // Outer ring
    g.setColour(colors::knobRing);
    g.fillEllipse(centreX - outerRadius, centreY - outerRadius,
                  outerRadius * 2.0f, outerRadius * 2.0f);

    // Background arc track
    {
        juce::Path trackPath;
        trackPath.addCentredArc(centreX, centreY, arcRadius, arcRadius,
                                 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(colors::deepBg.withAlpha(0.6f));
        g.strokePath(trackPath, juce::PathStrokeType(arcWidth,
            juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Colored fill arc
    {
        float arcStart, arcEnd;
        if (isFilterKnob) { arcStart = midAngle; arcEnd = angle; }
        else              { arcStart = rotaryStartAngle; arcEnd = angle; }

        if (std::abs(arcEnd - arcStart) > 0.02f)
        {
            juce::Path fillPath;
            fillPath.addCentredArc(centreX, centreY, arcRadius, arcRadius,
                                    0.0f, arcStart, arcEnd, true);
            g.setColour(accentColor);
            g.strokePath(fillPath, juce::PathStrokeType(arcWidth,
                juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }

    // Tick dots
    {
        const int numTicks = 11;
        g.setColour(colors::textMuted.withAlpha(0.35f));
        for (int i = 0; i <= numTicks; ++i)
        {
            const float tickAngle = rotaryStartAngle +
                (static_cast<float>(i) / static_cast<float>(numTicks)) * (rotaryEndAngle - rotaryStartAngle);
            const float dotDist = outerRadius + 3.0f;
            const float dx = centreX + dotDist * std::cos(tickAngle - juce::MathConstants<float>::halfPi);
            const float dy = centreY + dotDist * std::sin(tickAngle - juce::MathConstants<float>::halfPi);
            g.fillEllipse(dx - 1.2f, dy - 1.2f, 2.4f, 2.4f);
        }
    }

    // Knob body (3D convex)
    {
        juce::ColourGradient bevelGrad(
            colors::knobBody.brighter(0.12f), centreX, centreY - bodyRadius * 0.6f,
            colors::knobBody.darker(0.25f), centreX, centreY + bodyRadius * 0.6f, false);
        g.setGradientFill(bevelGrad);
        g.fillEllipse(centreX - bodyRadius, centreY - bodyRadius,
                      bodyRadius * 2.0f, bodyRadius * 2.0f);

        const float innerR = bodyRadius * 0.88f;
        juce::ColourGradient bodyGrad(
            colors::knobBody.brighter(0.18f), centreX, centreY - innerR * 0.5f,
            colors::knobBody.darker(0.1f), centreX, centreY + innerR * 0.7f, false);
        g.setGradientFill(bodyGrad);
        g.fillEllipse(centreX - innerR, centreY - innerR, innerR * 2.0f, innerR * 2.0f);

        const float hlR = bodyRadius * 0.55f;
        juce::ColourGradient hlGrad(
            juce::Colours::white.withAlpha(0.06f), centreX - bodyRadius * 0.2f, centreY - bodyRadius * 0.3f,
            juce::Colours::transparentWhite, centreX + bodyRadius * 0.1f, centreY + bodyRadius * 0.1f, true);
        g.setGradientFill(hlGrad);
        g.fillEllipse(centreX - hlR, centreY - hlR, hlR * 2.0f, hlR * 2.0f);
    }

    // Pointer line
    {
        const float pointerLength = bodyRadius * 0.75f;
        const float pointerStartR = bodyRadius * 0.15f;
        const float cosA = std::cos(angle - juce::MathConstants<float>::halfPi);
        const float sinA = std::sin(angle - juce::MathConstants<float>::halfPi);
        const float x1 = centreX + pointerStartR * cosA;
        const float y1 = centreY + pointerStartR * sinA;
        const float x2 = centreX + pointerLength * cosA;
        const float y2 = centreY + pointerLength * sinA;

        g.setColour(accentColor.withAlpha(0.15f));
        g.drawLine(x1, y1, x2, y2, 4.0f);
        g.setColour(colors::thumbColor);
        g.drawLine(x1, y1, x2, y2, 1.8f);
        g.setColour(accentColor.withAlpha(0.8f));
        g.fillEllipse(x2 - 2.2f, y2 - 2.2f, 4.4f, 4.4f);
    }

    // Filter center dot
    if (isFilterKnob)
    {
        const float dotX = centreX + arcRadius * std::cos(midAngle - juce::MathConstants<float>::halfPi);
        const float dotY = centreY + arcRadius * std::sin(midAngle - juce::MathConstants<float>::halfPi);
        g.setColour(colors::textSecondary.withAlpha(0.5f));
        g.fillEllipse(dotX - 2.0f, dotY - 2.0f, 4.0f, 4.0f);
    }

    // Hover glow
    if (slider.isMouseOverOrDragging())
    {
        g.setColour(accentColor.withAlpha(0.06f));
        g.fillEllipse(centreX - outerRadius - 4.0f, centreY - outerRadius - 4.0f,
                      (outerRadius + 4.0f) * 2.0f, (outerRadius + 4.0f) * 2.0f);
    }
}

void ZroUtilsLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                                 const juce::Colour&,
                                                 bool isHighlighted, bool /*isDown*/)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(1.5f);

    if (button.getClickingTogglesState())
    {
        bool bypassed = button.getToggleState();
        auto activeColor = button.findColour(juce::TextButton::buttonColourId);

        if (bounds.getWidth() <= 22.0f)
        {
            // Small circle indicator (module bypass)
            auto r = std::min(bounds.getWidth(), bounds.getHeight()) / 2.0f - 1.0f;
            auto cx = bounds.getCentreX();
            auto cy = bounds.getCentreY();

            if (bypassed)
            {
                g.setColour(colors::textMuted.withAlpha(0.3f));
                g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 1.2f);
            }
            else
            {
                g.setColour(activeColor.withAlpha(isHighlighted ? 0.95f : 0.75f));
                g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
            }
        }
        else
        {
            // Pill-shaped toggle (plugin bypass)
            if (bypassed)
            {
                g.setColour(colors::textMuted.withAlpha(0.2f));
                g.fillRoundedRectangle(bounds, 5.0f);
                g.setColour(colors::textMuted.withAlpha(0.35f));
                g.drawRoundedRectangle(bounds, 5.0f, 1.0f);
            }
            else
            {
                g.setColour(activeColor.withAlpha(isHighlighted ? 0.3f : 0.2f));
                g.fillRoundedRectangle(bounds, 5.0f);
                g.setColour(activeColor.withAlpha(0.5f));
                g.drawRoundedRectangle(bounds, 5.0f, 1.0f);
            }
        }
        return;
    }

    LookAndFeel_V4::drawButtonBackground(g, button,
        button.findColour(juce::TextButton::buttonColourId), isHighlighted, false);
}

void ZroUtilsLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button,
                                           bool, bool)
{
    if (button.getClickingTogglesState())
    {
        bool bypassed = button.getToggleState();
        g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
        g.setColour(bypassed ? colors::textMuted : colors::textPrimary);
        g.drawText(button.getButtonText(), button.getLocalBounds(),
                   juce::Justification::centred);
        return;
    }
    LookAndFeel_V4::drawButtonText(g, button, false, false);
}

// --- ModulePanel ---

ModulePanel::ModulePanel()
{
    setMouseCursor(juce::MouseCursor::DraggingHandCursor);
}

void ModulePanel::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Enhanced shadow when dragging (lifted feel)
    if (isDragging)
    {
        juce::DropShadow shadow(juce::Colours::black.withAlpha(0.65f), 24, {0, 10});
        shadow.drawForRectangle(g, getLocalBounds());
    }
    else
    {
        juce::DropShadow shadow(juce::Colours::black.withAlpha(0.45f), 10, {0, 4});
        shadow.drawForRectangle(g, getLocalBounds());
    }

    // Panel background — brighter when dragging
    auto bgColor = isDragging ? colors::panelHover.brighter(0.06f) : colors::panelBg;
    juce::ColourGradient panelGrad(bgColor, 0, bounds.getY(),
        bgColor.darker(0.06f), 0, bounds.getBottom(), false);
    g.setGradientFill(panelGrad);
    g.fillRoundedRectangle(bounds, 8.0f);

    // Border — accent glow when dragging, subtle otherwise
    if (isDragging)
    {
        g.setColour(accentColor.withAlpha(0.45f));
        g.drawRoundedRectangle(bounds.reduced(0.5f), 8.0f, 1.5f);
    }
    else
    {
        g.setColour(colors::border.withAlpha(0.3f));
        g.drawRoundedRectangle(bounds.reduced(0.5f), 8.0f, 1.0f);
    }

    // Accent left bar
    juce::Path leftBar;
    leftBar.addRoundedRectangle(bounds.getX(), bounds.getY(), 3.0f, bounds.getHeight(),
                                 8.0f, 0.0f, true, false, true, false);
    g.setColour(accentColor.withAlpha(0.7f));
    g.fillPath(leftBar);

    // Title
    g.setColour(accentColor);
    g.setFont(juce::Font(juce::FontOptions(15.0f, juce::Font::bold)));
    g.drawText(title, 14, 8, getWidth() - 28, 18, juce::Justification::centredLeft);

    // Drag dots — brighter when dragging
    g.setColour(isDragging ? colors::textSecondary.withAlpha(0.6f)
                           : colors::textMuted.withAlpha(0.4f));
    const float cx = getWidth() - 18.0f;
    for (int row = 0; row < 3; ++row)
        for (int col = 0; col < 2; ++col)
            g.fillEllipse(cx + col * 5.0f, 11.0f + row * 5.0f, 2.0f, 2.0f);

    // Bypass dimming overlay
    if (bypassed && !isDragging)
    {
        g.setColour(juce::Colours::black.withAlpha(0.35f));
        g.fillRoundedRectangle(bounds.withTrimmedTop(26.0f), 8.0f);
    }
}

void ModulePanel::mouseDown(const juce::MouseEvent& e)
{
    if (e.y < 28)
    {
        isDragging = true;
        dragOffsetX = e.x;
        toFront(true);

        if (auto* editor = dynamic_cast<ZroUtilsEditor*>(getParentComponent()))
            editor->beginDrag(this);

        // Lift: shift up 6px
        setTopLeftPosition(getX(), getY() - 6);
        repaint();
    }
}

void ModulePanel::mouseDrag(const juce::MouseEvent& e)
{
    if (!isDragging) return;
    auto* parent = getParentComponent();
    if (!parent) return;

    auto posInParent = e.getEventRelativeTo(parent).getPosition();
    int newX = posInParent.x - dragOffsetX;
    newX = std::clamp(newX, 0, parent->getWidth() - getWidth());
    setTopLeftPosition(newX, 50 - 6);  // panelY(50) minus lift(6)

    if (auto* editor = dynamic_cast<ZroUtilsEditor*>(parent))
        editor->updateDragPreview(this);
}

void ModulePanel::mouseUp(const juce::MouseEvent&)
{
    if (!isDragging) return;
    isDragging = false;

    if (auto* editor = dynamic_cast<ZroUtilsEditor*>(getParentComponent()))
        editor->endDrag(this);

    repaint();
}

// --- Chain order mapping ---

int ZroUtilsEditor::moduleOrderToChainIndex(const std::array<int, 4>& order)
{
    static constexpr std::array<int, 4> perms[24] = {
        {0,1,2,3},{0,1,3,2},{0,2,1,3},{0,2,3,1},{0,3,1,2},{0,3,2,1},
        {1,0,2,3},{1,0,3,2},{1,2,0,3},{1,2,3,0},{1,3,0,2},{1,3,2,0},
        {2,0,1,3},{2,0,3,1},{2,1,0,3},{2,1,3,0},{2,3,0,1},{2,3,1,0},
        {3,0,1,2},{3,0,2,1},{3,1,0,2},{3,1,2,0},{3,2,0,1},{3,2,1,0},
    };
    for (int i = 0; i < 24; ++i)
        if (perms[i] == order) return i;
    return 0;
}

std::array<int, 4> ZroUtilsEditor::chainIndexToModuleOrder(int idx)
{
    static constexpr std::array<int, 4> perms[24] = {
        {0,1,2,3},{0,1,3,2},{0,2,1,3},{0,2,3,1},{0,3,1,2},{0,3,2,1},
        {1,0,2,3},{1,0,3,2},{1,2,0,3},{1,2,3,0},{1,3,0,2},{1,3,2,0},
        {2,0,1,3},{2,0,3,1},{2,1,0,3},{2,1,3,0},{2,3,0,1},{2,3,1,0},
        {3,0,1,2},{3,0,2,1},{3,1,0,2},{3,1,2,0},{3,2,0,1},{3,2,1,0},
    };
    return perms[std::clamp(idx, 0, 23)];
}

int ZroUtilsEditor::findNearestSlot(int pixelX) const
{
    int bestSlot = 0;
    int bestDist = std::abs(pixelX - (slotX[0] + panelW / 2));

    for (int i = 1; i < 4; ++i)
    {
        int dist = std::abs(pixelX - (slotX[i] + panelW / 2));
        if (dist < bestDist)
        {
            bestDist = dist;
            bestSlot = i;
        }
    }
    return bestSlot;
}

void ZroUtilsEditor::swapModulesInSlots(int slotA, int slotB)
{
    std::swap(moduleOrder[static_cast<size_t>(slotA)],
              moduleOrder[static_cast<size_t>(slotB)]);
    int newChainIndex = moduleOrderToChainIndex(moduleOrder);
    chainOrderBox.setSelectedItemIndex(newChainIndex, juce::sendNotification);
}

// --- Fluid drag animation ---

void ZroUtilsEditor::beginDrag(ModulePanel* panel)
{
    draggingPanel = panel;
    previewOrder = moduleOrder;
    dragTargetSlot = panel->slotIndex;
    panel->toFront(true);
    repaint();  // draw drop placeholder
}

void ZroUtilsEditor::updateDragPreview(ModulePanel* panel)
{
    if (panel != draggingPanel) return;

    const int panelCenterX = panel->getX() + panel->getWidth() / 2;
    const int targetSlot = findNearestSlot(panelCenterX);

    if (targetSlot == dragTargetSlot) return;  // no change
    dragTargetSlot = targetSlot;

    // Build new preview order: remove dragged module, insert at target slot
    const int draggedModule = panel->moduleType;

    // Collect the other three modules in their current preview order
    int remaining[3];
    int ri = 0;
    for (int i = 0; i < 4; ++i)
        if (previewOrder[static_cast<size_t>(i)] != draggedModule)
            remaining[ri++] = previewOrder[static_cast<size_t>(i)];

    // Insert dragged module at target slot
    int ni = 0;
    for (int i = 0; i < 4; ++i)
    {
        if (i == targetSlot)
            previewOrder[static_cast<size_t>(i)] = draggedModule;
        else
            previewOrder[static_cast<size_t>(i)] = remaining[ni++];
    }

    // Animate non-dragged panels to their preview slot positions
    ModulePanel* panels[4] = {&filterPanel, &distortionPanel, &compressorPanel, &stutterizerPanel};
    constexpr int panelH = 230;
    constexpr int panelY = 50;

    for (int slot = 0; slot < 4; ++slot)
    {
        int moduleIdx = previewOrder[static_cast<size_t>(slot)];
        auto* p = panels[moduleIdx];
        p->slotIndex = slot;

        if (p == draggingPanel) continue;  // don't move the dragged one

        auto targetBounds = juce::Rectangle<int>(slotX[slot], panelY, panelW, panelH);
        animator.animateComponent(p, targetBounds, 1.0f, 200, false, 0.6, 1.0);
    }

    repaint();  // update drop placeholder position
}

void ZroUtilsEditor::endDrag(ModulePanel* panel)
{
    if (panel != draggingPanel) return;

    // Commit the preview order
    moduleOrder = previewOrder;

    // Suppress the layoutPanels call triggered by parameterChanged
    suppressLayoutOnParamChange = true;
    int newChainIndex = moduleOrderToChainIndex(moduleOrder);
    chainOrderBox.setSelectedItemIndex(newChainIndex, juce::sendNotification);

    // Animate the dragged panel to its final slot position (snap back)
    constexpr int panelH = 230;
    constexpr int panelY = 50;
    int finalSlot = panel->slotIndex;
    auto targetBounds = juce::Rectangle<int>(slotX[finalSlot], panelY, panelW, panelH);
    animator.animateComponent(panel, targetBounds, 1.0f, 250, false, 0.5, 1.0);

    // Update titles and colors for all panels
    ModulePanel* panels[4] = {&filterPanel, &distortionPanel, &compressorPanel, &stutterizerPanel};
    juce::Colour panelColors[4] = {colors::lpColor, colors::distColor, colors::compColor, colors::stuttColor};
    juce::String moduleNames[4] = {"Filter", "Distortion", "Compressor", "Stutter"};

    for (int slot = 0; slot < 4; ++slot)
    {
        int moduleIdx = moduleOrder[static_cast<size_t>(slot)];
        auto* p = panels[moduleIdx];
        p->title = juce::String(slot + 1) + ": " + moduleNames[moduleIdx];
        p->accentColor = panelColors[moduleIdx];
        p->repaint();
    }

    draggingPanel = nullptr;
    dragTargetSlot = -1;
    repaint();  // clear drop placeholder, redraw arrows
}

// --- Editor ---

ZroUtilsEditor::ZroUtilsEditor(ZroUtilsProcessor& p)
    : AudioProcessorEditor(&p), processorRef(p)
{
    setLookAndFeel(&lookAndFeel);
    setOpaque(true);
    setSize(1340, 420);

    addAndMakeVisible(filterPanel);
    addAndMakeVisible(distortionPanel);
    addAndMakeVisible(compressorPanel);
    addAndMakeVisible(stutterizerPanel);

    filterPanel.moduleType = 0;
    distortionPanel.moduleType = 1;
    compressorPanel.moduleType = 2;
    stutterizerPanel.moduleType = 3;

    auto setupKnob = [](juce::Component& parent, juce::Slider& knob, juce::Label& label,
                          const juce::String& name, const juce::String& labelText)
    {
        knob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        knob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        knob.setName(name);
        parent.addAndMakeVisible(knob);

        label.setText(labelText, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setFont(juce::Font(juce::FontOptions(12.0f)));
        parent.addAndMakeVisible(label);
    };

    // Filter controls
    setupKnob(filterPanel, filterKnob, filterLabel, "Filter", "Filter");
    filterLabel.setFont(juce::Font(juce::FontOptions(13.0f)));
    setupKnob(filterPanel, resonanceKnob, resonanceLabel, "Resonance", "Reso");
    setupKnob(filterPanel, filterDriveKnob, filterDriveLabel, "FilterDrive", "Drive");

    // Distortion controls
    distTypeBox.addItem("Soft Clip", 1);
    distTypeBox.addItem("Hard Clip", 2);
    distTypeBox.addItem("Tape", 3);
    distTypeBox.addItem("Foldback", 4);
    distTypeBox.addItem("Sine", 5);
    distTypeBox.addItem("Bitcrush", 6);
    distTypeBox.addItem("Rectify", 7);
    distTypeBox.addItem("Diode", 8);
    distortionPanel.addAndMakeVisible(distTypeBox);

    distTypeLabel.setText("Type", juce::dontSendNotification);
    distTypeLabel.setJustificationType(juce::Justification::centred);
    distTypeLabel.setFont(juce::Font(juce::FontOptions(12.0f)));
    distortionPanel.addAndMakeVisible(distTypeLabel);

    setupKnob(distortionPanel, distDriveKnob, distDriveLabel, "DistDrive", "Drive");
    setupKnob(distortionPanel, distMixKnob, distMixLabel, "DistMix", "Mix");

    // Compressor controls
    compAlgoBox.addItem("Clean", 1);
    compAlgoBox.addItem("Punch", 2);
    compAlgoBox.addItem("Glue", 3);
    compAlgoBox.addItem("Crush", 4);
    compressorPanel.addAndMakeVisible(compAlgoBox);

    compAlgoLabel.setText("Algo", juce::dontSendNotification);
    compAlgoLabel.setJustificationType(juce::Justification::centred);
    compAlgoLabel.setFont(juce::Font(juce::FontOptions(12.0f)));
    compressorPanel.addAndMakeVisible(compAlgoLabel);

    setupKnob(compressorPanel, compThresholdKnob, compThresholdLabel, "CompThresh", "Thresh");
    setupKnob(compressorPanel, compRatioKnob, compRatioLabel, "CompRatio", "Ratio");
    setupKnob(compressorPanel, compAttackKnob, compAttackLabel, "CompAttack", "Attack");
    setupKnob(compressorPanel, compReleaseKnob, compReleaseLabel, "CompRelease", "Release");
    setupKnob(compressorPanel, compMakeupKnob, compMakeupLabel, "CompMakeup", "Makeup");
    setupKnob(compressorPanel, compMixKnob, compMixLabel, "CompMix", "Mix");

    // Stutterizer controls
    stutterModeBox.addItem("Free", 1);
    stutterModeBox.addItem("Sync", 2);
    stutterizerPanel.addAndMakeVisible(stutterModeBox);

    stutterModeLabel.setText("Mode", juce::dontSendNotification);
    stutterModeLabel.setJustificationType(juce::Justification::centred);
    stutterModeLabel.setFont(juce::Font(juce::FontOptions(12.0f)));
    stutterizerPanel.addAndMakeVisible(stutterModeLabel);

    setupKnob(stutterizerPanel, stutterRateKnob, stutterRateLabel, "StutterRate", "Rate");
    setupKnob(stutterizerPanel, stutterMixKnob, stutterMixLabel, "StutterMix", "Mix");

    stutterDivisionBox.addItem("1/1", 1);
    stutterDivisionBox.addItem("1/2", 2);
    stutterDivisionBox.addItem("1/4", 3);
    stutterDivisionBox.addItem("1/8", 4);
    stutterDivisionBox.addItem("1/16", 5);
    stutterDivisionBox.addItem("1/32", 6);
    stutterizerPanel.addAndMakeVisible(stutterDivisionBox);

    stutterDivisionLabel.setText("Div", juce::dontSendNotification);
    stutterDivisionLabel.setJustificationType(juce::Justification::centred);
    stutterDivisionLabel.setFont(juce::Font(juce::FontOptions(12.0f)));
    stutterizerPanel.addAndMakeVisible(stutterDivisionLabel);

    // Input/Output gain knobs (children of editor, on side strips)
    inputGainKnob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    inputGainKnob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    inputGainKnob.setName("InGain");
    addAndMakeVisible(inputGainKnob);
    inputGainLabel.setText("In", juce::dontSendNotification);
    inputGainLabel.setJustificationType(juce::Justification::centred);
    inputGainLabel.setFont(juce::Font(juce::FontOptions(12.0f)));
    addAndMakeVisible(inputGainLabel);

    outputGainKnob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    outputGainKnob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    outputGainKnob.setName("OutGain");
    addAndMakeVisible(outputGainKnob);
    outputGainLabel.setText("Out", juce::dontSendNotification);
    outputGainLabel.setJustificationType(juce::Justification::centred);
    outputGainLabel.setFont(juce::Font(juce::FontOptions(12.0f)));
    addAndMakeVisible(outputGainLabel);

    // Bypass buttons
    pluginBypassBtn.setButtonText("Bypass");
    pluginBypassBtn.setClickingTogglesState(true);
    pluginBypassBtn.setColour(juce::TextButton::buttonColourId, colors::textPrimary);
    addAndMakeVisible(pluginBypassBtn);

    filterBypassBtn.setClickingTogglesState(true);
    filterBypassBtn.setColour(juce::TextButton::buttonColourId, colors::lpColor);
    filterPanel.addAndMakeVisible(filterBypassBtn);

    distBypassBtn.setClickingTogglesState(true);
    distBypassBtn.setColour(juce::TextButton::buttonColourId, colors::distColor);
    distortionPanel.addAndMakeVisible(distBypassBtn);

    compBypassBtn.setClickingTogglesState(true);
    compBypassBtn.setColour(juce::TextButton::buttonColourId, colors::compColor);
    compressorPanel.addAndMakeVisible(compBypassBtn);

    stutterBypassBtn.setClickingTogglesState(true);
    stutterBypassBtn.setColour(juce::TextButton::buttonColourId, colors::stuttColor);
    stutterizerPanel.addAndMakeVisible(stutterBypassBtn);

    // Global controls
    oversamplingBox.addItem("1x", 1);
    oversamplingBox.addItem("2x", 2);
    oversamplingBox.addItem("4x", 3);
    addAndMakeVisible(oversamplingBox);

    oversamplingLabel.setText("OS", juce::dontSendNotification);
    oversamplingLabel.setJustificationType(juce::Justification::centred);
    oversamplingLabel.setFont(juce::Font(juce::FontOptions(12.0f)));
    addAndMakeVisible(oversamplingLabel);

    // Hidden chain order combo (24 permutations)
    chainOrderBox.addItem("F>D>C>S", 1);
    chainOrderBox.addItem("F>D>S>C", 2);
    chainOrderBox.addItem("F>C>D>S", 3);
    chainOrderBox.addItem("F>C>S>D", 4);
    chainOrderBox.addItem("F>S>D>C", 5);
    chainOrderBox.addItem("F>S>C>D", 6);
    chainOrderBox.addItem("D>F>C>S", 7);
    chainOrderBox.addItem("D>F>S>C", 8);
    chainOrderBox.addItem("D>C>F>S", 9);
    chainOrderBox.addItem("D>C>S>F", 10);
    chainOrderBox.addItem("D>S>F>C", 11);
    chainOrderBox.addItem("D>S>C>F", 12);
    chainOrderBox.addItem("C>F>D>S", 13);
    chainOrderBox.addItem("C>F>S>D", 14);
    chainOrderBox.addItem("C>D>F>S", 15);
    chainOrderBox.addItem("C>D>S>F", 16);
    chainOrderBox.addItem("C>S>F>D", 17);
    chainOrderBox.addItem("C>S>D>F", 18);
    chainOrderBox.addItem("S>F>D>C", 19);
    chainOrderBox.addItem("S>F>C>D", 20);
    chainOrderBox.addItem("S>D>F>C", 21);
    chainOrderBox.addItem("S>D>C>F", 22);
    chainOrderBox.addItem("S>C>F>D", 23);
    chainOrderBox.addItem("S>C>D>F", 24);
    chainOrderBox.setVisible(false);
    addAndMakeVisible(chainOrderBox);

    // Panel swap callbacks
    auto swapCallback = [this](int fromSlot, int toSlot) {
        swapModulesInSlots(fromSlot, toSlot);
    };
    filterPanel.onSwapRequested = swapCallback;
    distortionPanel.onSwapRequested = swapCallback;
    compressorPanel.onSwapRequested = swapCallback;
    stutterizerPanel.onSwapRequested = swapCallback;

    // Attachments — filter
    filterAttachment = std::make_unique<SliderAttachment>(processorRef.apvts, "filterPosition", filterKnob);
    resonanceAttachment = std::make_unique<SliderAttachment>(processorRef.apvts, "resonance", resonanceKnob);
    filterDriveAttachment = std::make_unique<SliderAttachment>(processorRef.apvts, "filterDrive", filterDriveKnob);

    // Attachments — distortion
    distTypeAttachment = std::make_unique<ComboBoxAttachment>(processorRef.apvts, "distortionType", distTypeBox);
    distDriveAttachment = std::make_unique<SliderAttachment>(processorRef.apvts, "distortionDrive", distDriveKnob);
    distMixAttachment = std::make_unique<SliderAttachment>(processorRef.apvts, "distortionMix", distMixKnob);

    // Attachments — compressor
    compAlgoAttachment = std::make_unique<ComboBoxAttachment>(processorRef.apvts, "compAlgorithm", compAlgoBox);
    compThresholdAttachment = std::make_unique<SliderAttachment>(processorRef.apvts, "compThreshold", compThresholdKnob);
    compRatioAttachment = std::make_unique<SliderAttachment>(processorRef.apvts, "compRatio", compRatioKnob);
    compAttackAttachment = std::make_unique<SliderAttachment>(processorRef.apvts, "compAttack", compAttackKnob);
    compReleaseAttachment = std::make_unique<SliderAttachment>(processorRef.apvts, "compRelease", compReleaseKnob);
    compMakeupAttachment = std::make_unique<SliderAttachment>(processorRef.apvts, "compMakeup", compMakeupKnob);
    compMixAttachment = std::make_unique<SliderAttachment>(processorRef.apvts, "compMix", compMixKnob);

    // Attachments — stutterizer
    stutterModeAttachment = std::make_unique<ComboBoxAttachment>(processorRef.apvts, "stutterMode", stutterModeBox);
    stutterRateAttachment = std::make_unique<SliderAttachment>(processorRef.apvts, "stutterRate", stutterRateKnob);
    stutterDivisionAttachment = std::make_unique<ComboBoxAttachment>(processorRef.apvts, "stutterDivision", stutterDivisionBox);
    stutterMixAttachment = std::make_unique<SliderAttachment>(processorRef.apvts, "stutterMix", stutterMixKnob);

    // Attachments — gains
    inputGainAttachment = std::make_unique<SliderAttachment>(processorRef.apvts, "inputGain", inputGainKnob);
    outputGainAttachment = std::make_unique<SliderAttachment>(processorRef.apvts, "outputGain", outputGainKnob);

    // Attachments — bypass
    pluginBypassAttachment = std::make_unique<ButtonAttachment>(processorRef.apvts, "pluginBypass", pluginBypassBtn);
    filterBypassAttachment = std::make_unique<ButtonAttachment>(processorRef.apvts, "filterBypass", filterBypassBtn);
    distBypassAttachment = std::make_unique<ButtonAttachment>(processorRef.apvts, "distBypass", distBypassBtn);
    compBypassAttachment = std::make_unique<ButtonAttachment>(processorRef.apvts, "compBypass", compBypassBtn);
    stutterBypassAttachment = std::make_unique<ButtonAttachment>(processorRef.apvts, "stutterBypass", stutterBypassBtn);

    // Attachments — routing / global
    chainOrderAttachment = std::make_unique<ComboBoxAttachment>(processorRef.apvts, "chainOrder", chainOrderBox);
    oversamplingAttachment = std::make_unique<ComboBoxAttachment>(processorRef.apvts, "oversampling", oversamplingBox);

    // Listen for chain order changes
    processorRef.apvts.addParameterListener("chainOrder", this);
    processorRef.apvts.addParameterListener("stutterMode", this);
    int initChainIdx = static_cast<int>(processorRef.apvts.getRawParameterValue("chainOrder")->load());
    moduleOrder = chainIndexToModuleOrder(initChainIdx);

    // Initial mode visibility toggle
    {
        const bool isFreeMode = processorRef.apvts.getRawParameterValue("stutterMode")->load() < 0.5f;
        stutterRateKnob.setVisible(isFreeMode);
        stutterRateLabel.setVisible(isFreeMode);
        stutterDivisionBox.setVisible(!isFreeMode);
        stutterDivisionLabel.setVisible(!isFreeMode);
    }

    startTimerHz(30);
}

ZroUtilsEditor::~ZroUtilsEditor()
{
    stopTimer();
    processorRef.apvts.removeParameterListener("chainOrder", this);
    processorRef.apvts.removeParameterListener("stutterMode", this);
    setLookAndFeel(nullptr);
}

// --- Timer ---

void ZroUtilsEditor::timerCallback()
{
    drainFifo(processorRef.inputWaveformFifo, inputDisplayBuffer);
    drainFifo(processorRef.outputWaveformFifo, outputDisplayBuffer);
    repaint(inputWaveformBounds);
    repaint(outputWaveformBounds);

    // Update bypass visual state
    bool fb = processorRef.apvts.getRawParameterValue("filterBypass")->load() > 0.5f;
    bool db = processorRef.apvts.getRawParameterValue("distBypass")->load() > 0.5f;
    bool cb = processorRef.apvts.getRawParameterValue("compBypass")->load() > 0.5f;
    bool sb = processorRef.apvts.getRawParameterValue("stutterBypass")->load() > 0.5f;
    if (fb != filterPanel.bypassed)   { filterPanel.bypassed = fb;      filterPanel.repaint(); }
    if (db != distortionPanel.bypassed) { distortionPanel.bypassed = db; distortionPanel.repaint(); }
    if (cb != compressorPanel.bypassed) { compressorPanel.bypassed = cb; compressorPanel.repaint(); }
    if (sb != stutterizerPanel.bypassed) { stutterizerPanel.bypassed = sb; stutterizerPanel.repaint(); }

    // Mode visibility toggle
    {
        const bool isFreeMode = processorRef.apvts.getRawParameterValue("stutterMode")->load() < 0.5f;
        if (stutterRateKnob.isVisible() != isFreeMode)
        {
            stutterRateKnob.setVisible(isFreeMode);
            stutterRateLabel.setVisible(isFreeMode);
            stutterDivisionBox.setVisible(!isFreeMode);
            stutterDivisionLabel.setVisible(!isFreeMode);
        }
    }
}

void ZroUtilsEditor::drainFifo(AudioBufferFifo& fifo, std::array<float, 512>& displayBuffer)
{
    float tempBuffer[4096];
    const int numRead = fifo.pop(tempBuffer, 4096);
    if (numRead >= 512)
        std::memcpy(displayBuffer.data(), tempBuffer + numRead - 512, 512 * sizeof(float));
    else if (numRead > 0)
    {
        const int shift = 512 - numRead;
        std::memmove(displayBuffer.data(), displayBuffer.data() + numRead,
                     static_cast<size_t>(shift) * sizeof(float));
        std::memcpy(displayBuffer.data() + shift, tempBuffer,
                    static_cast<size_t>(numRead) * sizeof(float));
    }
}

// --- Waveform painting ---

void ZroUtilsEditor::paintWaveform(juce::Graphics& g,
                                    const std::array<float, 512>& samples,
                                    juce::Rectangle<int> bounds,
                                    juce::Colour accentColor)
{
    const auto area = bounds.toFloat().reduced(2.0f);
    const float w = area.getWidth();
    const float h = area.getHeight();
    const float midY = area.getCentreY();
    const float left = area.getX();
    const float amplitude = h * 0.42f;
    const int numSamples = 512;

    juce::Path wavePath;
    for (int i = 0; i < numSamples; ++i)
    {
        const float xPos = left + (static_cast<float>(i) / static_cast<float>(numSamples - 1)) * w;
        const float yPos = midY - samples[static_cast<size_t>(i)] * amplitude;
        if (i == 0) wavePath.startNewSubPath(xPos, yPos);
        else        wavePath.lineTo(xPos, yPos);
    }

    juce::Path fillPath(wavePath);
    fillPath.lineTo(left + w, midY);
    fillPath.lineTo(left, midY);
    fillPath.closeSubPath();

    // Gradient fill
    g.setGradientFill(juce::ColourGradient(
        accentColor.withAlpha(0.22f), left, midY - amplitude,
        accentColor.withAlpha(0.0f),  left, midY, false));
    g.fillPath(fillPath);
    g.setGradientFill(juce::ColourGradient(
        accentColor.withAlpha(0.0f),  left, midY,
        accentColor.withAlpha(0.15f), left, midY + amplitude, false));
    g.fillPath(fillPath);

    // Glow
    g.setColour(accentColor.withAlpha(0.07f));
    g.strokePath(wavePath, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Edge
    g.setGradientFill(juce::ColourGradient(
        accentColor.withAlpha(0.85f), left, 0,
        accentColor.brighter(0.2f).withAlpha(0.85f), left + w, 0, false));
    g.strokePath(wavePath, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

// --- Parameter listener ---

void ZroUtilsEditor::parameterChanged(const juce::String& parameterID, float newValue)
{
    if (parameterID == "chainOrder")
    {
        moduleOrder = chainIndexToModuleOrder(static_cast<int>(newValue));

        if (suppressLayoutOnParamChange)
        {
            suppressLayoutOnParamChange = false;
            return;  // endDrag is handling the animation
        }

        juce::MessageManager::callAsync([this] { layoutPanels(true); repaint(); });
    }

    if (parameterID == "stutterMode")
    {
        const bool isFreeMode = newValue < 0.5f;
        juce::MessageManager::callAsync([this, isFreeMode] {
            stutterRateKnob.setVisible(isFreeMode);
            stutterRateLabel.setVisible(isFreeMode);
            stutterDivisionBox.setVisible(!isFreeMode);
            stutterDivisionLabel.setVisible(!isFreeMode);
        });
    }
}

// --- Layout ---

void ZroUtilsEditor::layoutPanels(bool animate)
{
    const int panelH = 230;
    const int panelY = 50;

    ModulePanel* panels[4] = {&filterPanel, &distortionPanel, &compressorPanel, &stutterizerPanel};
    juce::Colour panelColors[4] = {colors::lpColor, colors::distColor, colors::compColor, colors::stuttColor};
    juce::String moduleNames[4] = {"Filter", "Distortion", "Compressor", "Stutter"};

    for (int slot = 0; slot < 4; ++slot)
    {
        int moduleIdx = moduleOrder[static_cast<size_t>(slot)];
        auto* panel = panels[moduleIdx];
        panel->slotIndex = slot;

        panel->title = juce::String(slot + 1) + ": " + moduleNames[moduleIdx];
        panel->accentColor = panelColors[moduleIdx];

        auto targetBounds = juce::Rectangle<int>(slotX[slot], panelY, panelW, panelH);

        if (animate && !panel->isDragging)
            animator.animateComponent(panel, targetBounds, 1.0f, 200, false, 0.8, 1.0);
        else
            panel->setBounds(targetBounds);
    }

    layoutFilterControls();
    layoutDistortionControls();
    layoutCompressorControls();
    layoutStutterControls();

    filterPanel.repaint();
    distortionPanel.repaint();
    compressorPanel.repaint();
    stutterizerPanel.repaint();
}

void ZroUtilsEditor::layoutFilterControls()
{
    const int pw = panelW;
    filterBypassBtn.setBounds(pw - 42, 5, 18, 18);
    filterKnob.setBounds((pw - 90) / 2, 28, 90, 82);
    filterLabel.setBounds((pw - 50) / 2, 110, 50, 14);

    const int sk = 48;
    const int row2Y = 130;
    resonanceKnob.setBounds(pw / 4 - sk / 2, row2Y, sk, sk);
    filterDriveKnob.setBounds(3 * pw / 4 - sk / 2, row2Y, sk, sk);
    resonanceLabel.setBounds(resonanceKnob.getX() - 4, resonanceKnob.getBottom(), sk + 8, 12);
    filterDriveLabel.setBounds(filterDriveKnob.getX() - 4, filterDriveKnob.getBottom(), sk + 8, 12);
}

void ZroUtilsEditor::layoutDistortionControls()
{
    const int pw = panelW;
    distBypassBtn.setBounds(pw - 42, 5, 18, 18);
    distTypeLabel.setBounds(pw / 2 - 90, 30, 30, 20);
    distTypeBox.setBounds(pw / 2 - 56, 30, 120, 22);

    const int sk = 52;
    const int row2Y = 64;
    distDriveKnob.setBounds(pw / 4 - sk / 2, row2Y, sk, sk);
    distMixKnob.setBounds(3 * pw / 4 - sk / 2, row2Y, sk, sk);
    distDriveLabel.setBounds(distDriveKnob.getX() - 4, distDriveKnob.getBottom(), sk + 8, 12);
    distMixLabel.setBounds(distMixKnob.getX() - 4, distMixKnob.getBottom(), sk + 8, 12);
}

void ZroUtilsEditor::layoutCompressorControls()
{
    const int pw = panelW;
    compBypassBtn.setBounds(pw - 42, 5, 18, 18);

    // Row 1: Algorithm combo
    compAlgoLabel.setBounds(pw / 2 - 90, 30, 30, 20);
    compAlgoBox.setBounds(pw / 2 - 56, 30, 120, 22);

    // Row 2: Threshold + Ratio (main knobs)
    const int mk = 52;
    const int row2Y = 60;
    compThresholdKnob.setBounds(pw / 4 - mk / 2, row2Y, mk, mk);
    compRatioKnob.setBounds(3 * pw / 4 - mk / 2, row2Y, mk, mk);
    compThresholdLabel.setBounds(compThresholdKnob.getX() - 6, compThresholdKnob.getBottom(), mk + 12, 12);
    compRatioLabel.setBounds(compRatioKnob.getX() - 4, compRatioKnob.getBottom(), mk + 8, 12);

    // Row 3: Attack, Release, Makeup, Mix (4 small knobs)
    const int sk = 42;
    const int row3Y = 140;
    const int spacing = pw / 5;
    compAttackKnob.setBounds(spacing * 1 - sk / 2, row3Y, sk, sk);
    compReleaseKnob.setBounds(spacing * 2 - sk / 2, row3Y, sk, sk);
    compMakeupKnob.setBounds(spacing * 3 - sk / 2, row3Y, sk, sk);
    compMixKnob.setBounds(spacing * 4 - sk / 2, row3Y, sk, sk);
    compAttackLabel.setBounds(compAttackKnob.getX() - 4, compAttackKnob.getBottom(), sk + 8, 12);
    compReleaseLabel.setBounds(compReleaseKnob.getX() - 4, compReleaseKnob.getBottom(), sk + 8, 12);
    compMakeupLabel.setBounds(compMakeupKnob.getX() - 4, compMakeupKnob.getBottom(), sk + 8, 12);
    compMixLabel.setBounds(compMixKnob.getX() - 4, compMixKnob.getBottom(), sk + 8, 12);
}

void ZroUtilsEditor::layoutStutterControls()
{
    const int pw = panelW;
    stutterBypassBtn.setBounds(pw - 42, 5, 18, 18);

    // Row 1: Mode selector
    stutterModeLabel.setBounds(pw/2 - 80, 30, 35, 20);
    stutterModeBox.setBounds(pw/2 - 42, 30, 100, 22);

    // Row 2: Rate knob (Free mode) / Division combo (Sync mode) + Mix knob
    const int sk = 52;
    stutterRateKnob.setBounds(pw/4 - sk/2, 64, sk, sk);
    stutterRateLabel.setBounds(stutterRateKnob.getX() - 4, stutterRateKnob.getBottom(), sk + 8, 12);

    stutterDivisionLabel.setBounds(pw/4 - 50, 75, 30, 20);
    stutterDivisionBox.setBounds(pw/4 - 16, 72, 80, 22);

    stutterMixKnob.setBounds(3*pw/4 - sk/2, 64, sk, sk);
    stutterMixLabel.setBounds(stutterMixKnob.getX() - 4, stutterMixKnob.getBottom(), sk + 8, 12);
}

// --- Paint ---

void ZroUtilsEditor::paint(juce::Graphics& g)
{
    g.fillAll(colors::background);

    // Title bar
    {
        juce::ColourGradient titleGrad(
            colors::background.brighter(0.03f), 0, 0,
            colors::background, 0, 46, false);
        g.setGradientFill(titleGrad);
        g.fillRect(0, 0, getWidth(), 46);

        g.setColour(colors::border.withAlpha(0.25f));
        g.drawHorizontalLine(46, 0.0f, static_cast<float>(getWidth()));
    }

    g.setColour(colors::textPrimary);
    g.setFont(juce::Font(juce::FontOptions(20.0f, juce::Font::bold)));
    g.drawText("ZRO Chain", 56, 8, 200, 26, juce::Justification::centredLeft);

    g.setFont(juce::Font(juce::FontOptions(10.0f)));
    g.setColour(colors::textMuted);
    g.drawText("ZROLOGIC", 56, 28, 80, 14, juce::Justification::centredLeft);

    // Gain strip subtle backgrounds
    {
        auto leftStrip = juce::Rectangle<float>(2.0f, 50.0f, 48.0f, 230.0f);
        auto rightStrip = juce::Rectangle<float>(static_cast<float>(getWidth() - 50), 50.0f, 48.0f, 230.0f);

        g.setColour(colors::deepBg.withAlpha(0.3f));
        g.fillRoundedRectangle(leftStrip, 6.0f);
        g.fillRoundedRectangle(rightStrip, 6.0f);
    }

    // Arrows between panels
    for (int i = 0; i < 3; ++i)
    {
        const int gapCenterX = slotX[i] + panelW + 6; // center of gap between panels
        const int arrowY = 50 + 115;

        g.setColour(colors::textMuted.withAlpha(0.5f));
        juce::Path arrow;
        arrow.addArrow({static_cast<float>(gapCenterX - 5), static_cast<float>(arrowY),
                        static_cast<float>(gapCenterX + 5), static_cast<float>(arrowY)},
                       1.2f, 5.0f, 4.0f);
        g.fillPath(arrow);
    }

    // Drop placeholder during drag
    if (draggingPanel != nullptr && dragTargetSlot >= 0 && dragTargetSlot < 4)
    {
        auto placeholderBounds = juce::Rectangle<float>(
            static_cast<float>(slotX[dragTargetSlot]), 50.0f,
            static_cast<float>(panelW), 230.0f);

        // Subtle filled placeholder
        g.setColour(draggingPanel->accentColor.withAlpha(0.06f));
        g.fillRoundedRectangle(placeholderBounds, 8.0f);

        // Dashed outline effect (dotted border)
        g.setColour(draggingPanel->accentColor.withAlpha(0.2f));
        g.drawRoundedRectangle(placeholderBounds.reduced(1.0f), 8.0f, 1.5f);
    }

    // "drag to swap" hint (centered over panels region)
    {
        const int panelsCx = slotX[0] + (slotX[3] + panelW - slotX[0]) / 2;
        g.setFont(juce::Font(juce::FontOptions(10.0f)));
        g.setColour(colors::textMuted.withAlpha(0.4f));
        g.drawText("Drag to Swap", panelsCx - 40, 50 + 230 + 2, 80, 12, juce::Justification::centred);
    }

    // Waveform areas
    for (auto* wfBounds : {&inputWaveformBounds, &outputWaveformBounds})
    {
        auto area = wfBounds->toFloat();
        g.setColour(colors::deepBg);
        g.fillRoundedRectangle(area, 6.0f);

        juce::ColourGradient innerShadow(
            juce::Colours::black.withAlpha(0.18f), area.getX(), area.getY(),
            juce::Colours::transparentBlack, area.getX(), area.getY() + 8.0f, false);
        g.setGradientFill(innerShadow);
        g.fillRoundedRectangle(area.getX(), area.getY(), area.getWidth(), 10.0f, 6.0f);

        g.setColour(colors::border.withAlpha(0.1f));
        g.drawHorizontalLine(static_cast<int>(area.getCentreY()), area.getX() + 4.0f, area.getRight() - 4.0f);
    }

    paintWaveform(g, inputDisplayBuffer, inputWaveformBounds, colors::lpColor);
    paintWaveform(g, outputDisplayBuffer, outputWaveformBounds, colors::hpColor);

    for (auto* wfBounds : {&inputWaveformBounds, &outputWaveformBounds})
    {
        g.setColour(colors::border.withAlpha(0.18f));
        g.drawRoundedRectangle(wfBounds->toFloat().reduced(0.5f), 6.0f, 1.0f);
    }

    g.setFont(juce::Font(juce::FontOptions(10.0f)));
    g.setColour(colors::textMuted);
    g.drawText("Input", inputWaveformBounds.getX() + 8, inputWaveformBounds.getY() + 4, 40, 12,
               juce::Justification::centredLeft);
    g.drawText("Output", outputWaveformBounds.getX() + 8, outputWaveformBounds.getY() + 4, 50, 12,
               juce::Justification::centredLeft);
}

void ZroUtilsEditor::resized()
{
    const int w = getWidth();
    constexpr int gainStripW = 50;
    constexpr int gap = 12;
    const int panelsLeft = gainStripW + 6;
    const int panelsRight = w - gainStripW - 6;
    panelW = (panelsRight - panelsLeft - gap * 3) / 4;
    slotX[0] = panelsLeft;
    slotX[1] = panelsLeft + panelW + gap;
    slotX[2] = panelsLeft + 2 * (panelW + gap);
    slotX[3] = panelsLeft + 3 * (panelW + gap);

    layoutPanels(false);

    // Input gain strip (left side)
    inputGainKnob.setBounds(5, 130, 42, 42);
    inputGainLabel.setBounds(0, 172, 52, 14);

    // Output gain strip (right side)
    outputGainKnob.setBounds(w - 47, 130, 42, 42);
    outputGainLabel.setBounds(w - 52, 172, 52, 14);

    // Plugin bypass (title bar center)
    pluginBypassBtn.setBounds(w / 2 - 26, 12, 52, 20);

    oversamplingLabel.setBounds(w - 90, 12, 22, 20);
    oversamplingBox.setBounds(w - 68, 12, 56, 22);

    const int waveY = 295;
    const int waveH = 105;
    const int waveGap = 16;
    const int waveW = (w - 24 - waveGap) / 2;
    inputWaveformBounds  = {12, waveY, waveW, waveH};
    outputWaveformBounds = {12 + waveW + waveGap, waveY, waveW, waveH};
}
