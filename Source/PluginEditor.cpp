/*
  ============================================
  ROOMVERB - TERMINAL/TUI STYLE UI
  ============================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

// ============================================
// ASCII ROOM VISUALIZER
// ============================================

AsciiRoomVisualizer::AsciiRoomVisualizer() { startTimerHz(30); }

void AsciiRoomVisualizer::timerCallback()
{
    if (!isDragging)
    {
        rotationAngle += 0.006f;
        if (rotationAngle > juce::MathConstants<float>::twoPi)
            rotationAngle -= juce::MathConstants<float>::twoPi;
    }
    repaint();
}

void AsciiRoomVisualizer::mouseDown(const juce::MouseEvent& e) { isDragging = true; lastMousePos = e.getPosition(); }
void AsciiRoomVisualizer::mouseDrag(const juce::MouseEvent& e)
{
    auto delta = e.getPosition() - lastMousePos;
    rotationAngle += delta.x * 0.01f;
    tiltAngle = juce::jlimit(-1.2f, 0.2f, tiltAngle + delta.y * 0.01f);
    lastMousePos = e.getPosition();
}
void AsciiRoomVisualizer::mouseUp(const juce::MouseEvent&) { isDragging = false; }

AsciiRoomVisualizer::Point3D AsciiRoomVisualizer::rotateY(Point3D p, float angle)
{
    float c = std::cos(angle), s = std::sin(angle);
    return Point3D(p.x * c - p.z * s, p.y, p.x * s + p.z * c);
}

AsciiRoomVisualizer::Point3D AsciiRoomVisualizer::rotateX(Point3D p, float angle)
{
    float c = std::cos(angle), s = std::sin(angle);
    return Point3D(p.x, p.y * c - p.z * s, p.y * s + p.z * c);
}

juce::Point<float> AsciiRoomVisualizer::project(Point3D p, float cx, float cy, float scale)
{
    float dist = 10.0f, z = p.z + dist;
    if (z < 0.1f) z = 0.1f;
    float f = dist / z;
    return juce::Point<float>(cx + p.x * scale * f, cy - p.y * scale * f);
}

void AsciiRoomVisualizer::drawLine3D(juce::Graphics& g, Point3D p1, Point3D p2, float cx, float cy, float scale)
{
    Point3D r1 = rotateX(rotateY(p1, rotationAngle), tiltAngle);
    Point3D r2 = rotateX(rotateY(p2, rotationAngle), tiltAngle);
    auto s1 = project(r1, cx, cy, scale);
    auto s2 = project(r2, cx, cy, scale);
    g.drawLine(s1.x, s1.y, s2.x, s2.y, 2.0f);
}

float AsciiRoomVisualizer::applyCurveShape(float t)
{
    float skewedT = t;
    if (std::abs(curveSkew) > 0.01f)
    {
        if (curveSkew > 0) skewedT = std::pow(t, 1.0f + curveSkew * 2.0f);
        else skewedT = 1.0f - std::pow(1.0f - t, 1.0f - curveSkew * 2.0f);
    }
    float centered = (skewedT - 0.5f) * 2.0f;
    switch (curveShape)
    {
        case 0: return std::sin(skewedT * juce::MathConstants<float>::pi);
        case 1: return std::exp(-centered * centered * 3.0f);
        case 2: return skewedT < 0.8f ? skewedT / 0.8f : 1.0f - (skewedT - 0.8f) * 5.0f;
        case 3: return std::abs(std::sin(skewedT * juce::MathConstants<float>::pi * 2.0f));
        case 4: { float a = 0.5f; return 1.0f - (std::cosh(centered / a) - 1.0f) / (std::cosh(1.0f / a) - 1.0f); }
        case 5: return 1.0f / (1.0f + std::pow(std::abs(centered) * 4.0f, 3.0f));
        case 6: { int step = static_cast<int>(skewedT * 4); if (step >= 4) step = 3; return step < 2 ? (step + 1) / 2.0f : (4 - step) / 2.0f; }
        case 7: { float r = 1.0f - centered * centered; return r > 0 ? std::sqrt(r) : 0.0f; }
        default: return std::sin(skewedT * juce::MathConstants<float>::pi);
    }
}

void AsciiRoomVisualizer::drawGrid(juce::Graphics& g, float cx, float cy, float scale)
{
    g.setColour(TermColors::dimText.withAlpha(0.4f));
    float gridSize = 3.0f, y = -1.5f;
    int lines = 6;
    float spacing = gridSize / lines;
    for (int i = -lines; i <= lines; i++)
    {
        float pos = i * spacing;
        drawLine3D(g, Point3D(-gridSize, y, pos), Point3D(gridSize, y, pos), cx, cy, scale);
        drawLine3D(g, Point3D(pos, y, -gridSize), Point3D(pos, y, gridSize), cx, cy, scale);
    }
}

void AsciiRoomVisualizer::drawRoom(juce::Graphics& g, float cx, float cy, float scale)
{
    float baseSize = 2.0f;
    float hw = baseSize * (roomWidth / 25.0f + 0.5f);
    float hd = baseSize * (roomDepth / 25.0f + 0.5f);
    float h = baseSize * (roomHeight / 10.0f + 0.3f);
    float floorY = -h * 0.5f, ceilY = h * 0.5f;

    std::vector<Point3D> floor, ceil;
    int segs = numWalls;
    int subs = (wallCurvature > 0.01f || ceilCurvature > 0.01f) ? 8 : 1;

    for (int i = 0; i < segs; i++)
    {
        float a1 = (float)i / segs * juce::MathConstants<float>::twoPi;
        float a2 = (float)(i + 1) / segs * juce::MathConstants<float>::twoPi;

        // Calculate irregularity multiplier for this wall corner
        // Uses multiple sine waves for natural-looking variation
        float irregMult1 = std::sin(i * 2.7f + 0.5f);  // Primary variation
        float irregMult2 = std::sin(i * 4.3f + 1.2f) * 0.5f;  // Secondary variation
        float irregularityFactor = 1.0f + wallIrregularity * 0.5f * (irregMult1 + irregMult2);

        for (int s = 0; s < subs; s++)
        {
            float t = (float)s / subs;
            float a = a1 + (a2 - a1) * t;

            // Apply irregularity to the base radius
            float localHw = hw * irregularityFactor;
            float localHd = hd * irregularityFactor;

            // Interpolate irregularity along the wall segment for smooth transitions
            float nextIrregMult1 = std::sin((i + 1) * 2.7f + 0.5f);
            float nextIrregMult2 = std::sin((i + 1) * 4.3f + 1.2f) * 0.5f;
            float nextIrregularityFactor = 1.0f + wallIrregularity * 0.5f * (nextIrregMult1 + nextIrregMult2);
            float blendedIrreg = irregularityFactor * (1.0f - t) + nextIrregularityFactor * t;

            localHw = hw * blendedIrreg;
            localHd = hd * blendedIrreg;

            float x = std::sin(a) * localHw, z = std::cos(a) * localHd;
            float mid = (a1 + a2) * 0.5f;
            float curveAmount = applyCurveShape(t);
            float bulge = wallCurvature * 0.5f * curveAmount;
            x += std::sin(mid) * bulge * localHw;
            z += std::cos(mid) * bulge * localHd;
            floor.push_back(Point3D(x, floorY, z));
            float dome = ceilCurvature * 0.5f * h * curveAmount;
            float dist = std::sqrt(x*x + z*z) / std::max(localHw, localHd);
            ceil.push_back(Point3D(x, ceilY + dome * (1.0f - dist * dist), z));
        }
    }

    g.setColour(TermColors::foreground);
    for (size_t i = 0; i < floor.size(); i++) { size_t next = (i + 1) % floor.size(); drawLine3D(g, floor[i], floor[next], cx, cy, scale); }
    for (size_t i = 0; i < ceil.size(); i++) { size_t next = (i + 1) % ceil.size(); drawLine3D(g, ceil[i], ceil[next], cx, cy, scale); }
    for (size_t i = 0; i < floor.size(); i += subs) drawLine3D(g, floor[i], ceil[i], cx, cy, scale);
}

void AsciiRoomVisualizer::paint(juce::Graphics& g)
{
    g.fillAll(TermColors::background);
    float cx = getWidth() * 0.5f, cy = getHeight() * 0.5f;
    float scale = std::min(getWidth(), getHeight()) * 0.12f;
    drawGrid(g, cx, cy, scale);
    drawRoom(g, cx, cy, scale);
}

// ============================================
// TERMINAL LOOK AND FEEL
// ============================================

TerminalLookAndFeel::TerminalLookAndFeel()
{
    setColour(juce::Label::textColourId, TermColors::foreground);
    setColour(juce::ComboBox::backgroundColourId, TermColors::background);
    setColour(juce::ComboBox::textColourId, TermColors::foreground);
    setColour(juce::ComboBox::outlineColourId, TermColors::foreground);
    setColour(juce::PopupMenu::backgroundColourId, TermColors::background);
    setColour(juce::PopupMenu::textColourId, TermColors::foreground);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, TermColors::foreground);
    setColour(juce::PopupMenu::highlightedTextColourId, TermColors::background);
}

juce::Font TerminalLookAndFeel::getMonoFont(float height)
{
    return juce::Font(juce::Font::getDefaultMonospacedFontName(), height, juce::Font::plain);
}

void TerminalLookAndFeel::positionComboBoxText(juce::ComboBox&, juce::Label& label)
{
    label.setBounds(0, 0, 0, 0);
    label.setVisible(false);
}

void TerminalLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPos, float, float, juce::Slider::SliderStyle, juce::Slider&)
{
    auto bounds = juce::Rectangle<int>(x, y, width, height);
    g.setFont(getMonoFont(static_cast<float>(height - 2)));

    juce::String sliderStr = "[";
    int totalChars = 10;
    int filledChars = static_cast<int>(((sliderPos - x) / (float)width) * totalChars);
    filledChars = juce::jlimit(0, totalChars, filledChars);
    int animOffset = static_cast<int>(animPhase * 10) % 4;

    for (int i = 0; i < totalChars; i++)
    {
        if (i < filledChars)
        {
            int pattern = (i + animOffset) % 4;
            if (pattern == 0) sliderStr += juce::String::charToString(0x2588);
            else if (pattern == 1) sliderStr += juce::String::charToString(0x2593);
            else if (pattern == 2) sliderStr += juce::String::charToString(0x2592);
            else sliderStr += juce::String::charToString(0x2588);
        }
        else sliderStr += juce::String::charToString(0x2591);
    }
    sliderStr += "]";

    g.setColour(TermColors::foreground);
    g.drawText(sliderStr, bounds, juce::Justification::centred, false);
}

void TerminalLookAndFeel::drawLabel(juce::Graphics& g, juce::Label& label)
{
    g.setColour(TermColors::foreground);
    g.setFont(getMonoFont(label.getFont().getHeight()));
    g.drawText(label.getText(), label.getLocalBounds(), label.getJustificationType(), true);
}

void TerminalLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<int>(0, 0, width, height);
    g.setColour(TermColors::background);
    g.fillRect(bounds);
    g.setColour(TermColors::foreground);
    g.drawRect(bounds, 2);
    g.setFont(getMonoFont(static_cast<float>(height - 8)));
    g.drawText("[" + box.getText() + "] v", bounds.reduced(8, 0), juce::Justification::centredLeft, false);
}

void TerminalLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height)
{
    g.fillAll(TermColors::background);
    g.setColour(TermColors::foreground);
    g.drawRect(0, 0, width, height, 2);
}

void TerminalLookAndFeel::drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area, bool, bool, bool isHighlighted,
                                             bool, bool, const juce::String& text, const juce::String&, const juce::Drawable*, const juce::Colour*)
{
    if (isHighlighted) { g.setColour(TermColors::foreground); g.fillRect(area); g.setColour(TermColors::background); }
    else g.setColour(TermColors::foreground);
    g.setFont(getMonoFont(22.0f));
    g.drawText(text, area.reduced(16, 0), juce::Justification::centredLeft, true);
}

// ============================================
// MAIN EDITOR
// ============================================

RoomVerbAudioProcessorEditor::RoomVerbAudioProcessorEditor(RoomVerbAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&terminalLF);

    addAndMakeVisible(roomVisualizer);
    addAndMakeVisible(topBanner);
    addAndMakeVisible(leftBanner);
    addAndMakeVisible(rightBanner);
    addAndMakeVisible(bottomBanner);
    addAndMakeVisible(divider1);

    setupSlider(preampSlider, preampLabel, preampValue, "Preamp");
    setupSlider(roomWidthSlider, roomWidthLabel, roomWidthValue, "Width");
    setupSlider(roomDepthSlider, roomDepthLabel, roomDepthValue, "Depth");
    setupSlider(roomHeightSlider, roomHeightLabel, roomHeightValue, "Height");
    setupSlider(numWallsSlider, numWallsLabel, numWallsValue, "Walls");
    setupSlider(wallCurvatureSlider, wallCurvatureLabel, wallCurvatureValue, "Wall Curve");
    setupSlider(ceilingCurvatureSlider, ceilingCurvatureLabel, ceilingCurvatureValue, "Ceil Curve");
    setupSlider(curveSkewSlider, curveSkewLabel, curveSkewValue, "Skew");
    setupSlider(decaySlider, decayLabel, decayValue, "Decay");
    setupSlider(dryWetSlider, dryWetLabel, dryWetValue, "Dry/Wet");
    setupSlider(postampSlider, postampLabel, postampValue, "Output");
    setupSlider(highCutSlider, highCutLabel, highCutValue, "High Cut");
    setupSlider(lowCutSlider, lowCutLabel, lowCutValue, "Low Cut");
    setupSlider(wallIrregularitySlider, wallIrregularityLabel, wallIrregularityValue, "Irregular");

    wallMaterialCombo.addItem("WOOD", 1);
    wallMaterialCombo.addItem("METAL", 2);
    wallMaterialCombo.addItem("FOAM", 3);
    wallMaterialCombo.addItem("GLASS", 4);
    addAndMakeVisible(wallMaterialCombo);
    wallMaterialLabel.setText("Material:", juce::dontSendNotification);
    wallMaterialLabel.setFont(getMonoFont(20.0f));
    addAndMakeVisible(wallMaterialLabel);

    curveShapeCombo.addItem("Sine", 1);
    curveShapeCombo.addItem("Gaussian", 2);
    curveShapeCombo.addItem("Sawtooth", 3);
    curveShapeCombo.addItem("Wave", 4);
    curveShapeCombo.addItem("Catenary", 5);
    curveShapeCombo.addItem("Hyperbolic", 6);
    curveShapeCombo.addItem("Steps", 7);
    curveShapeCombo.addItem("Dome", 8);
    addAndMakeVisible(curveShapeCombo);
    curveShapeLabel.setText("Shape:", juce::dontSendNotification);
    curveShapeLabel.setFont(getMonoFont(20.0f));
    addAndMakeVisible(curveShapeLabel);

    auto& apvts = audioProcessor.getAPVTS();
    preampAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "preamp", preampSlider);
    roomWidthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "roomWidth", roomWidthSlider);
    roomDepthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "roomDepth", roomDepthSlider);
    roomHeightAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "roomHeight", roomHeightSlider);
    numWallsAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "numWalls", numWallsSlider);
    wallCurvatureAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "wallCurvature", wallCurvatureSlider);
    ceilingCurvatureAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ceilingCurvature", ceilingCurvatureSlider);
    curveSkewAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "curveSkew", curveSkewSlider);
    decayAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "decay", decaySlider);
    dryWetAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "dryWet", dryWetSlider);
    wallMaterialAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "wallMaterial", wallMaterialCombo);
    curveShapeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "curveShape", curveShapeCombo);
    postampAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "postamp", postampSlider);
    highCutAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "highCut", highCutSlider);
    lowCutAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "lowCut", lowCutSlider);
    wallIrregularityAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "wallIrregularity", wallIrregularitySlider);

    setSize(1300, 380);
    startTimerHz(20);
    updateVisualizerFromParameters();
    updateValueLabels();
}

RoomVerbAudioProcessorEditor::~RoomVerbAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
    stopTimer();
}

juce::Font RoomVerbAudioProcessorEditor::getMonoFont(float size)
{
    return juce::Font(juce::Font::getDefaultMonospacedFontName(), size, juce::Font::plain);
}

void RoomVerbAudioProcessorEditor::setupSlider(juce::Slider& slider, juce::Label& nameLabel,
                                                juce::Label& valueLabel, const juce::String& name)
{
    slider.setSliderStyle(juce::Slider::LinearHorizontal);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible(slider);

    nameLabel.setText(name + ":", juce::dontSendNotification);
    nameLabel.setFont(getMonoFont(20.0f));
    nameLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(nameLabel);

    valueLabel.setText("0", juce::dontSendNotification);
    valueLabel.setFont(getMonoFont(20.0f));
    valueLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(valueLabel);
}

void RoomVerbAudioProcessorEditor::updateValueLabels()
{
    preampValue.setText(juce::String(preampSlider.getValue(), 2), juce::dontSendNotification);
    roomWidthValue.setText(juce::String(roomWidthSlider.getValue(), 0), juce::dontSendNotification);
    roomDepthValue.setText(juce::String(roomDepthSlider.getValue(), 0), juce::dontSendNotification);
    roomHeightValue.setText(juce::String(roomHeightSlider.getValue(), 0), juce::dontSendNotification);
    numWallsValue.setText(juce::String((int)numWallsSlider.getValue()), juce::dontSendNotification);
    wallCurvatureValue.setText(juce::String(wallCurvatureSlider.getValue(), 2), juce::dontSendNotification);
    ceilingCurvatureValue.setText(juce::String(ceilingCurvatureSlider.getValue(), 2), juce::dontSendNotification);
    curveSkewValue.setText(juce::String(curveSkewSlider.getValue(), 2), juce::dontSendNotification);
    decayValue.setText(juce::String(decaySlider.getValue(), 1), juce::dontSendNotification);
    dryWetValue.setText(juce::String((int)(dryWetSlider.getValue() * 100)) + "%", juce::dontSendNotification);
    postampValue.setText(juce::String(postampSlider.getValue(), 2), juce::dontSendNotification);
    highCutValue.setText(juce::String((int)highCutSlider.getValue()), juce::dontSendNotification);
    lowCutValue.setText(juce::String((int)lowCutSlider.getValue()), juce::dontSendNotification);
    wallIrregularityValue.setText(juce::String(wallIrregularitySlider.getValue(), 2), juce::dontSendNotification);
}

void RoomVerbAudioProcessorEditor::updateVisualizerFromParameters()
{
    roomVisualizer.setRoomWidth(static_cast<float>(roomWidthSlider.getValue()));
    roomVisualizer.setRoomDepth(static_cast<float>(roomDepthSlider.getValue()));
    roomVisualizer.setRoomHeight(static_cast<float>(roomHeightSlider.getValue()));
    roomVisualizer.setNumWalls(static_cast<int>(numWallsSlider.getValue()));
    roomVisualizer.setWallCurvature(static_cast<float>(wallCurvatureSlider.getValue()));
    roomVisualizer.setCeilingCurvature(static_cast<float>(ceilingCurvatureSlider.getValue()));
    roomVisualizer.setCurveShape(curveShapeCombo.getSelectedItemIndex());
    roomVisualizer.setCurveSkew(static_cast<float>(curveSkewSlider.getValue()));
    roomVisualizer.setWallIrregularity(static_cast<float>(wallIrregularitySlider.getValue()));
}

void RoomVerbAudioProcessorEditor::timerCallback()
{
    animPhase += 0.05f;
    if (animPhase > 100.0f) animPhase -= 100.0f;
    terminalLF.setAnimationPhase(animPhase);
    updateVisualizerFromParameters();
    updateValueLabels();
    repaint();
}

void RoomVerbAudioProcessorEditor::drawAsciiBox(juce::Graphics& g, juce::Rectangle<int> bounds, const juce::String& title)
{
    g.setColour(TermColors::foreground);

    int x = bounds.getX(), y = bounds.getY(), w = bounds.getWidth(), h = bounds.getHeight();

    // Draw corners with lines for perfect alignment (2x scale)
    // Top-left corner
    g.drawLine((float)x, (float)y + 10, (float)x, (float)y + 22, 2.0f);
    g.drawLine((float)x, (float)y + 10, (float)x + 12, (float)y + 10, 2.0f);

    // Top-right corner
    g.drawLine((float)(x + w - 2), (float)y + 10, (float)(x + w - 2), (float)y + 22, 2.0f);
    g.drawLine((float)(x + w - 12), (float)y + 10, (float)(x + w - 2), (float)y + 10, 2.0f);

    // Bottom-left corner
    g.drawLine((float)x, (float)(y + h - 22), (float)x, (float)(y + h - 10), 2.0f);
    g.drawLine((float)x, (float)(y + h - 10), (float)x + 12, (float)(y + h - 10), 2.0f);

    // Bottom-right corner
    g.drawLine((float)(x + w - 2), (float)(y + h - 22), (float)(x + w - 2), (float)(y + h - 10), 2.0f);
    g.drawLine((float)(x + w - 12), (float)(y + h - 10), (float)(x + w - 2), (float)(y + h - 10), 2.0f);

    // Top line with title gap
    g.setFont(getMonoFont(20.0f));
    int titleWidth = 0;
    if (title.isNotEmpty())
    {
        titleWidth = (int)g.getCurrentFont().getStringWidth(title) + 16;
        g.drawText(title, x + 20, y, titleWidth, 22, juce::Justification::centredLeft, false);
    }
    g.drawLine((float)(x + 12), (float)y + 10, (float)(x + 16), (float)y + 10, 2.0f);
    g.drawLine((float)(x + 20 + titleWidth), (float)y + 10, (float)(x + w - 12), (float)y + 10, 2.0f);

    // Bottom line
    g.drawLine((float)(x + 12), (float)(y + h - 10), (float)(x + w - 12), (float)(y + h - 10), 2.0f);

    // Left and right vertical lines
    g.drawLine((float)x, (float)(y + 22), (float)x, (float)(y + h - 22), 2.0f);
    g.drawLine((float)(x + w - 2), (float)(y + 22), (float)(x + w - 2), (float)(y + h - 22), 2.0f);
}

void RoomVerbAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(TermColors::background);

    // Layout: 2 boxes side by side, flush with animated borders (2x scale)
    const int B = 20;  // Border (animation) width
    const int boxH = getHeight() - B * 2;  // Full height minus borders
    const int leftW = 440;  // 3D Room visualizer
    const int rightW = getWidth() - B * 2 - leftW;  // Config (all controls)

    // Two boxes side by side
    drawAsciiBox(g, juce::Rectangle<int>(B, B, leftW, boxH), "3D ROOM");
    drawAsciiBox(g, juce::Rectangle<int>(B + leftW, B, rightW, boxH), "CONFIG");
}

void RoomVerbAudioProcessorEditor::resized()
{
    const int B = 20;  // 2x scale
    const int boxH = getHeight() - B * 2;
    const int leftW = 440;  // 2x scale
    const int rightW = getWidth() - B * 2 - leftW;

    // Animated borders - fill entire edges
    topBanner.setBounds(0, 0, getWidth(), B);
    bottomBanner.setBounds(0, getHeight() - B, getWidth(), B);
    leftBanner.setBounds(0, B, B, getHeight() - B * 2);
    rightBanner.setBounds(getWidth() - B, B, B, getHeight() - B * 2);

    // Hide the divider (no longer needed)
    divider1.setBounds(0, 0, 0, 0);

    // Visualizer - fills left box (2x scale)
    roomVisualizer.setBounds(B + 12, B + 28, leftW - 24, boxH - 56);

    // Config controls - right box with 2 columns (2x scale)
    int cx = B + leftW + 16;
    int cy = B + 28;
    int rowH = 36;
    int lblW = 140;
    int sldW = 160;
    int valW = 76;

    auto layoutRow = [&](juce::Label& lbl, juce::Slider& sld, juce::Label& val) {
        lbl.setBounds(cx, cy, lblW, rowH);
        sld.setBounds(cx + lblW, cy, sldW, rowH);
        val.setBounds(cx + lblW + sldW + 4, cy, valW, rowH);
        cy += rowH;
    };

    // Column 1: Room parameters
    layoutRow(roomWidthLabel, roomWidthSlider, roomWidthValue);
    layoutRow(roomDepthLabel, roomDepthSlider, roomDepthValue);
    layoutRow(roomHeightLabel, roomHeightSlider, roomHeightValue);
    layoutRow(numWallsLabel, numWallsSlider, numWallsValue);
    layoutRow(wallCurvatureLabel, wallCurvatureSlider, wallCurvatureValue);
    layoutRow(ceilingCurvatureLabel, ceilingCurvatureSlider, ceilingCurvatureValue);
    layoutRow(curveSkewLabel, curveSkewSlider, curveSkewValue);

    // Column 2: Signal chain parameters (2x scale)
    int cx2 = cx + lblW + sldW + valW + 24;
    int cy2 = B + 28;

    auto layoutRow2 = [&](juce::Label& lbl, juce::Slider& sld, juce::Label& val) {
        lbl.setBounds(cx2, cy2, lblW, rowH);
        sld.setBounds(cx2 + lblW, cy2, sldW, rowH);
        val.setBounds(cx2 + lblW + sldW + 4, cy2, valW, rowH);
        cy2 += rowH;
    };

    layoutRow2(preampLabel, preampSlider, preampValue);
    layoutRow2(postampLabel, postampSlider, postampValue);
    layoutRow2(decayLabel, decaySlider, decayValue);
    layoutRow2(dryWetLabel, dryWetSlider, dryWetValue);
    layoutRow2(highCutLabel, highCutSlider, highCutValue);
    layoutRow2(lowCutLabel, lowCutSlider, lowCutValue);
    layoutRow2(wallIrregularityLabel, wallIrregularitySlider, wallIrregularityValue);

    // Combo boxes on the same row - Material in col1, Shape in col2 (2x scale)
    // Use cy (from column 1) for both to ensure they're on the same row
    wallMaterialLabel.setBounds(cx, cy, lblW, rowH);
    wallMaterialCombo.setBounds(cx + lblW, cy, sldW + valW, rowH);
    curveShapeLabel.setBounds(cx2, cy, lblW, rowH);
    curveShapeCombo.setBounds(cx2 + lblW, cy, sldW + valW, rowH);
}
