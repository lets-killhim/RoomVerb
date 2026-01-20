/*
  ============================================
  ROOMVERB - TERMINAL/TUI STYLE UI
  ============================================

  Mimics a terminal interface with ASCII box drawing,
  text-based sliders, and simple wireframe graphics.
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

// ============================================
// ASCII ROOM VISUALIZER
// ============================================

AsciiRoomVisualizer::AsciiRoomVisualizer()
{
    startTimerHz(30);
}

void AsciiRoomVisualizer::setRoomWidth(float w)    { roomWidth = w; }
void AsciiRoomVisualizer::setRoomDepth(float d)    { roomDepth = d; }
void AsciiRoomVisualizer::setRoomHeight(float h)   { roomHeight = h; }
void AsciiRoomVisualizer::setNumWalls(int n)       { numWalls = juce::jlimit(4, 8, n); }
void AsciiRoomVisualizer::setWallCurvature(float c){ wallCurvature = c; }
void AsciiRoomVisualizer::setCeilingCurvature(float c) { ceilCurvature = c; }

void AsciiRoomVisualizer::timerCallback()
{
    if (!isDragging)
    {
        rotationAngle += 0.008f;
        if (rotationAngle > juce::MathConstants<float>::twoPi)
            rotationAngle -= juce::MathConstants<float>::twoPi;
    }
    repaint();
}

void AsciiRoomVisualizer::mouseDown(const juce::MouseEvent& e)
{
    isDragging = true;
    lastMousePos = e.getPosition();
}

void AsciiRoomVisualizer::mouseDrag(const juce::MouseEvent& e)
{
    auto delta = e.getPosition() - lastMousePos;
    rotationAngle += delta.x * 0.01f;
    tiltAngle = juce::jlimit(-0.8f, 0.8f, tiltAngle + delta.y * 0.01f);
    lastMousePos = e.getPosition();
}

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
    float dist = 12.0f;
    float z = p.z + dist;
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
    g.drawLine(s1.x, s1.y, s2.x, s2.y, 1.0f);
}

void AsciiRoomVisualizer::drawGrid(juce::Graphics& g, float cx, float cy, float scale)
{
    g.setColour(TermColors::dimText.withAlpha(0.3f));
    float gridSize = std::max(roomWidth, roomDepth) * 0.5f;
    float y = -roomHeight * 0.12f;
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
    float hw = roomWidth * 0.12f;
    float hd = roomDepth * 0.12f;
    float h = roomHeight * 0.25f;
    float floorY = -h * 0.5f;
    float ceilY = h * 0.5f;

    std::vector<Point3D> floor, ceil;
    int segs = numWalls;
    int subs = wallCurvature > 0.01f ? 3 : 1;

    for (int i = 0; i < segs; i++)
    {
        float a1 = (float)i / segs * juce::MathConstants<float>::twoPi;
        float a2 = (float)(i + 1) / segs * juce::MathConstants<float>::twoPi;

        for (int s = 0; s < subs; s++)
        {
            float t = (float)s / subs;
            float a = a1 + (a2 - a1) * t;
            float x = std::sin(a) * hw;
            float z = std::cos(a) * hd;

            float mid = (a1 + a2) * 0.5f;
            float bulge = wallCurvature * 0.25f * std::sin((t - 0.5f) * juce::MathConstants<float>::pi + juce::MathConstants<float>::halfPi);
            x += std::sin(mid) * bulge * hw;
            z += std::cos(mid) * bulge * hd;

            floor.push_back(Point3D(x, floorY, z));

            float dome = ceilCurvature * 0.25f * h;
            float dist = std::sqrt(x*x + z*z) / std::max(hw, hd);
            float cOff = dome * (1.0f - dist * dist);
            ceil.push_back(Point3D(x, ceilY + cOff, z));
        }
    }

    g.setColour(TermColors::foreground);

    // Floor
    for (size_t i = 0; i < floor.size(); i++)
    {
        size_t next = (i + 1) % floor.size();
        drawLine3D(g, floor[i], floor[next], cx, cy, scale);
    }

    // Ceiling
    for (size_t i = 0; i < ceil.size(); i++)
    {
        size_t next = (i + 1) % ceil.size();
        drawLine3D(g, ceil[i], ceil[next], cx, cy, scale);
    }

    // Verticals
    for (size_t i = 0; i < floor.size(); i += subs)
    {
        drawLine3D(g, floor[i], ceil[i], cx, cy, scale);
    }
}

void AsciiRoomVisualizer::paint(juce::Graphics& g)
{
    g.fillAll(TermColors::background);

    float cx = getWidth() * 0.5f;
    float cy = getHeight() * 0.5f;
    float scale = std::min(getWidth(), getHeight()) * 0.09f;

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
    setColour(juce::ComboBox::textColourId, TermColors::highlight);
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

void TerminalLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPos, float minSliderPos, float maxSliderPos,
                                            juce::Slider::SliderStyle style, juce::Slider& slider)
{
    (void)minSliderPos;
    (void)maxSliderPos;
    (void)style;
    (void)slider;

    // ASCII-style slider: [████████░░░░░░░░]
    auto bounds = juce::Rectangle<int>(x, y, width, height);
    int barWidth = width - 4;
    int filledWidth = static_cast<int>((sliderPos - x) / (float)width * barWidth);
    filledWidth = juce::jlimit(0, barWidth, filledWidth);

    g.setColour(TermColors::foreground);
    g.setFont(getMonoFont(static_cast<float>(height)));

    // Build the slider string
    juce::String sliderStr = "[";
    int totalChars = 16;
    int filledChars = static_cast<int>(((sliderPos - x) / (float)width) * totalChars);
    filledChars = juce::jlimit(0, totalChars, filledChars);

    for (int i = 0; i < totalChars; i++)
    {
        if (i < filledChars)
            sliderStr += juce::String::charToString(0x2588); // Full block
        else
            sliderStr += juce::String::charToString(0x2591); // Light shade
    }
    sliderStr += "]";

    g.drawText(sliderStr, bounds, juce::Justification::centred, false);
}

void TerminalLookAndFeel::drawLabel(juce::Graphics& g, juce::Label& label)
{
    g.setColour(TermColors::foreground);
    g.setFont(getMonoFont(label.getFont().getHeight()));
    g.drawText(label.getText(), label.getLocalBounds(), label.getJustificationType(), true);
}

void TerminalLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                                        int buttonX, int buttonY, int buttonW, int buttonH,
                                        juce::ComboBox& box)
{
    (void)isButtonDown;
    (void)buttonX;
    (void)buttonY;
    (void)buttonW;
    (void)buttonH;

    auto bounds = juce::Rectangle<int>(0, 0, width, height);

    g.setColour(TermColors::background);
    g.fillRect(bounds);

    g.setColour(TermColors::foreground);
    g.drawRect(bounds, 1);

    // Draw arrow
    g.setFont(getMonoFont(static_cast<float>(height - 4)));
    g.drawText(box.getText() + " v", bounds.reduced(4, 0), juce::Justification::centredLeft, false);
}

void TerminalLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height)
{
    g.fillAll(TermColors::background);
    g.setColour(TermColors::foreground);
    g.drawRect(0, 0, width, height, 1);
}

void TerminalLookAndFeel::drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                                             bool isSeparator, bool isActive, bool isHighlighted,
                                             bool isTicked, bool hasSubMenu, const juce::String& text,
                                             const juce::String& shortcutKeyText, const juce::Drawable* icon,
                                             const juce::Colour* textColour)
{
    (void)isSeparator;
    (void)isActive;
    (void)isTicked;
    (void)hasSubMenu;
    (void)shortcutKeyText;
    (void)icon;
    (void)textColour;

    if (isHighlighted)
    {
        g.setColour(TermColors::foreground);
        g.fillRect(area);
        g.setColour(TermColors::background);
    }
    else
    {
        g.setColour(TermColors::foreground);
    }

    g.setFont(getMonoFont(12.0f));
    g.drawText(text, area.reduced(8, 0), juce::Justification::centredLeft, true);
}

// ============================================
// MAIN EDITOR
// ============================================

RoomVerbAudioProcessorEditor::RoomVerbAudioProcessorEditor(RoomVerbAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&terminalLF);

    addAndMakeVisible(roomVisualizer);

    // Setup sliders
    setupSlider(preampSlider, preampLabel, preampValue, "PRE");
    setupSlider(roomWidthSlider, roomWidthLabel, roomWidthValue, "WIDTH");
    setupSlider(roomDepthSlider, roomDepthLabel, roomDepthValue, "DEPTH");
    setupSlider(roomHeightSlider, roomHeightLabel, roomHeightValue, "HEIGHT");
    setupSlider(numWallsSlider, numWallsLabel, numWallsValue, "WALLS");
    setupSlider(wallCurvatureSlider, wallCurvatureLabel, wallCurvatureValue, "W-CURVE");
    setupSlider(ceilingCurvatureSlider, ceilingCurvatureLabel, ceilingCurvatureValue, "C-CURVE");
    setupSlider(postampSlider, postampLabel, postampValue, "POST");
    setupSlider(highCutSlider, highCutLabel, highCutValue, "HI-CUT");
    setupSlider(lowCutSlider, lowCutLabel, lowCutValue, "LO-CUT");

    // Material combo
    wallMaterialCombo.addItem("WOOD", 1);
    wallMaterialCombo.addItem("METAL", 2);
    wallMaterialCombo.addItem("FOAM", 3);
    wallMaterialCombo.addItem("GLASS", 4);
    addAndMakeVisible(wallMaterialCombo);

    wallMaterialLabel.setText("MATERIAL:", juce::dontSendNotification);
    wallMaterialLabel.setFont(getMonoFont(12.0f));
    addAndMakeVisible(wallMaterialLabel);

    // Attachments
    auto& apvts = audioProcessor.getAPVTS();
    preampAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "preamp", preampSlider);
    roomWidthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "roomWidth", roomWidthSlider);
    roomDepthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "roomDepth", roomDepthSlider);
    roomHeightAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "roomHeight", roomHeightSlider);
    numWallsAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "numWalls", numWallsSlider);
    wallCurvatureAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "wallCurvature", wallCurvatureSlider);
    ceilingCurvatureAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ceilingCurvature", ceilingCurvatureSlider);
    wallMaterialAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "wallMaterial", wallMaterialCombo);
    postampAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "postamp", postampSlider);
    highCutAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "highCut", highCutSlider);
    lowCutAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "lowCut", lowCutSlider);

    setSize(650, 500);
    startTimerHz(15);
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
    nameLabel.setFont(getMonoFont(12.0f));
    nameLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(nameLabel);

    valueLabel.setText("0", juce::dontSendNotification);
    valueLabel.setFont(getMonoFont(12.0f));
    valueLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(valueLabel);
}

void RoomVerbAudioProcessorEditor::updateValueLabels()
{
    preampValue.setText(juce::String(preampSlider.getValue(), 2), juce::dontSendNotification);
    roomWidthValue.setText(juce::String(roomWidthSlider.getValue(), 1) + "m", juce::dontSendNotification);
    roomDepthValue.setText(juce::String(roomDepthSlider.getValue(), 1) + "m", juce::dontSendNotification);
    roomHeightValue.setText(juce::String(roomHeightSlider.getValue(), 1) + "m", juce::dontSendNotification);
    numWallsValue.setText(juce::String((int)numWallsSlider.getValue()), juce::dontSendNotification);
    wallCurvatureValue.setText(juce::String(wallCurvatureSlider.getValue(), 2), juce::dontSendNotification);
    ceilingCurvatureValue.setText(juce::String(ceilingCurvatureSlider.getValue(), 2), juce::dontSendNotification);
    postampValue.setText(juce::String(postampSlider.getValue(), 2), juce::dontSendNotification);
    highCutValue.setText(juce::String((int)highCutSlider.getValue()) + "Hz", juce::dontSendNotification);
    lowCutValue.setText(juce::String((int)lowCutSlider.getValue()) + "Hz", juce::dontSendNotification);
}

void RoomVerbAudioProcessorEditor::updateVisualizerFromParameters()
{
    roomVisualizer.setRoomWidth(static_cast<float>(roomWidthSlider.getValue()));
    roomVisualizer.setRoomDepth(static_cast<float>(roomDepthSlider.getValue()));
    roomVisualizer.setRoomHeight(static_cast<float>(roomHeightSlider.getValue()));
    roomVisualizer.setNumWalls(static_cast<int>(numWallsSlider.getValue()));
    roomVisualizer.setWallCurvature(static_cast<float>(wallCurvatureSlider.getValue()));
    roomVisualizer.setCeilingCurvature(static_cast<float>(ceilingCurvatureSlider.getValue()));
}

void RoomVerbAudioProcessorEditor::timerCallback()
{
    updateVisualizerFromParameters();
    updateValueLabels();
}

void RoomVerbAudioProcessorEditor::drawAsciiBox(juce::Graphics& g, juce::Rectangle<int> bounds, const juce::String& title)
{
    g.setColour(TermColors::foreground);
    g.setFont(getMonoFont(12.0f));

    int x = bounds.getX();
    int y = bounds.getY();
    int w = bounds.getWidth();
    int h = bounds.getHeight();

    // Top border with title
    juce::String top = juce::String::charToString(0x250C); // ┌
    if (title.isNotEmpty())
    {
        top += juce::String::charToString(0x2500); // ─
        top += title;
    }
    int remaining = (w / 8) - top.length() - 1;
    for (int i = 0; i < remaining; i++)
        top += juce::String::charToString(0x2500); // ─
    top += juce::String::charToString(0x2510); // ┐

    g.drawText(top, x, y, w, 14, juce::Justification::topLeft, false);

    // Bottom border
    juce::String bot = juce::String::charToString(0x2514); // └
    for (int i = 0; i < (w / 8) - 2; i++)
        bot += juce::String::charToString(0x2500); // ─
    bot += juce::String::charToString(0x2518); // ┘

    g.drawText(bot, x, y + h - 14, w, 14, juce::Justification::topLeft, false);

    // Side borders
    for (int ly = y + 14; ly < y + h - 14; ly += 14)
    {
        g.drawText(juce::String::charToString(0x2502), x, ly, 12, 14, juce::Justification::topLeft, false); // │
        g.drawText(juce::String::charToString(0x2502), x + w - 12, ly, 12, 14, juce::Justification::topLeft, false);
    }
}

void RoomVerbAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(TermColors::background);

    auto bounds = getLocalBounds();

    // Header
    g.setColour(TermColors::highlight);
    g.setFont(getMonoFont(14.0f));
    g.drawText("ROOMVERB v1.0.0 - FDN Room Reverb", bounds.removeFromTop(20), juce::Justification::centred, false);

    g.setColour(TermColors::dimText);
    juce::String headerLine;
    for (int i = 0; i < 80; i++) headerLine += juce::String::charToString(0x2500); // ─
    g.drawText(headerLine, 0, 18, getWidth(), 14, juce::Justification::centred, false);

    // Draw boxes around sections
    g.setColour(TermColors::foreground);

    // Visualizer box
    auto visArea = juce::Rectangle<int>(10, 35, 300, 200);
    drawAsciiBox(g, visArea, "3D ROOM");

    // Controls box
    auto ctrlArea = juce::Rectangle<int>(320, 35, 320, 200);
    drawAsciiBox(g, ctrlArea, "DIMENSIONS");

    // Signal box
    auto sigArea = juce::Rectangle<int>(10, 245, 630, 120);
    drawAsciiBox(g, sigArea, "SIGNAL");

    // Status bar
    g.setColour(TermColors::dimText);
    g.drawText(headerLine, 0, getHeight() - 35, getWidth(), 14, juce::Justification::centred, false);

    g.setColour(TermColors::accent);
    g.setFont(getMonoFont(11.0f));
    juce::String status = "STATUS: ACTIVE | SAMPLE RATE: " + juce::String((int)audioProcessor.getSampleRate()) + " Hz | DRAG ROOM TO ROTATE";
    g.drawText(status, 0, getHeight() - 20, getWidth(), 14, juce::Justification::centred, false);
}

void RoomVerbAudioProcessorEditor::resized()
{
    // Visualizer
    roomVisualizer.setBounds(20, 50, 280, 175);

    // Dimension controls (right side)
    int ctrlX = 335;
    int ctrlY = 52;
    int rowH = 22;
    int labelW = 70;
    int sliderW = 160;
    int valueW = 60;

    auto layoutRow = [&](juce::Label& lbl, juce::Slider& slider, juce::Label& val) {
        lbl.setBounds(ctrlX, ctrlY, labelW, rowH);
        slider.setBounds(ctrlX + labelW + 5, ctrlY, sliderW, rowH);
        val.setBounds(ctrlX + labelW + sliderW + 10, ctrlY, valueW, rowH);
        ctrlY += rowH + 2;
    };

    layoutRow(roomWidthLabel, roomWidthSlider, roomWidthValue);
    layoutRow(roomDepthLabel, roomDepthSlider, roomDepthValue);
    layoutRow(roomHeightLabel, roomHeightSlider, roomHeightValue);
    layoutRow(numWallsLabel, numWallsSlider, numWallsValue);
    layoutRow(wallCurvatureLabel, wallCurvatureSlider, wallCurvatureValue);
    layoutRow(ceilingCurvatureLabel, ceilingCurvatureSlider, ceilingCurvatureValue);

    // Material dropdown
    wallMaterialLabel.setBounds(ctrlX, ctrlY, labelW, rowH);
    wallMaterialCombo.setBounds(ctrlX + labelW + 5, ctrlY, 120, rowH);

    // Signal controls (bottom)
    int sigX = 25;
    int sigY = 262;
    rowH = 24;
    labelW = 65;
    sliderW = 140;
    valueW = 55;

    auto layoutSigRow = [&](juce::Label& lbl, juce::Slider& slider, juce::Label& val) {
        lbl.setBounds(sigX, sigY, labelW, rowH);
        slider.setBounds(sigX + labelW + 5, sigY, sliderW, rowH);
        val.setBounds(sigX + labelW + sliderW + 10, sigY, valueW, rowH);
        sigY += rowH + 4;
    };

    layoutSigRow(preampLabel, preampSlider, preampValue);
    layoutSigRow(postampLabel, postampSlider, postampValue);

    // Second column for EQ
    sigX = 340;
    sigY = 262;

    layoutSigRow(highCutLabel, highCutSlider, highCutValue);
    layoutSigRow(lowCutLabel, lowCutSlider, lowCutValue);
}
