/*
  ============================================
  ROOMVERB - TERMINAL/TUI STYLE UI
  ============================================
*/

#pragma once

#include "PluginProcessor.h"

namespace TermColors
{
    const juce::Colour background   (0xFF0A0A0A);
    const juce::Colour foreground   (0xFFD0D0D0);
    const juce::Colour dimText      (0xFF505050);
    const juce::Colour brightWhite  (0xFFFFFFFF);
}

// ============================================
// TOP BANNER - Matrix rain style
// ============================================
class TopBanner : public juce::Component, public juce::Timer
{
public:
    TopBanner() { startTimerHz(15); }
    ~TopBanner() override { stopTimer(); }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(TermColors::background);
        g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 20.0f, juce::Font::plain));

        int charW = 12;
        int numChars = getWidth() / charW + 1;

        for (int i = 0; i < numChars; i++)
        {
            int col = (i + frame) % 25;
            float alpha = 0.0f;
            juce::juce_wchar ch = ' ';

            if (col < 3) { ch = 0x2588; alpha = 0.9f; }
            else if (col < 5) { ch = 0x2593; alpha = 0.7f; }
            else if (col < 7) { ch = 0x2592; alpha = 0.5f; }
            else if (col < 10) { ch = 0x2591; alpha = 0.3f; }
            else if (col < 12) { ch = 0x00B7; alpha = 0.2f; }

            if (alpha > 0.0f)
            {
                g.setColour(TermColors::foreground.withAlpha(alpha));
                g.drawText(juce::String::charToString(ch), i * charW, 0, charW, getHeight(), juce::Justification::centred, false);
            }
        }
    }

    void timerCallback() override { frame++; repaint(); }
private:
    int frame = 0;
};

// ============================================
// SIDE BANNER - Vertical pulse
// ============================================
class SideBanner : public juce::Component, public juce::Timer
{
public:
    SideBanner() { startTimerHz(12); }
    ~SideBanner() override { stopTimer(); }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(TermColors::background);
        g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 18.0f, juce::Font::plain));

        int charH = 20;
        int numChars = getHeight() / charH + 1;

        for (int i = 0; i < numChars; i++)
        {
            int row = (i + frame) % 20;
            juce::juce_wchar ch = ' ';
            float alpha = 0.0f;

            // Different pattern than top - uses box drawing chars
            if (row < 2) { ch = 0x2503; alpha = 0.8f; }  // Heavy vertical
            else if (row < 4) { ch = 0x2502; alpha = 0.6f; }  // Light vertical
            else if (row < 6) { ch = 0x250A; alpha = 0.4f; }  // Dashed
            else if (row < 8) { ch = 0x2506; alpha = 0.3f; }  // Triple dash

            if (alpha > 0.0f)
            {
                g.setColour(TermColors::foreground.withAlpha(alpha));
                g.drawText(juce::String::charToString(ch), 0, i * charH, getWidth(), charH, juce::Justification::centred, false);
            }
        }
    }

    void timerCallback() override { frame++; repaint(); }
private:
    int frame = 0;
};

// ============================================
// BOTTOM BANNER - Scanning line
// ============================================
class BottomBanner : public juce::Component, public juce::Timer
{
public:
    BottomBanner() { startTimerHz(18); }
    ~BottomBanner() override { stopTimer(); }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(TermColors::background);
        g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 20.0f, juce::Font::plain));

        int charW = 12;
        int numChars = getWidth() / charW + 1;
        int scanPos = frame % numChars;

        for (int i = 0; i < numChars; i++)
        {
            int dist = std::abs(i - scanPos);
            juce::juce_wchar ch = 0x2500;  // Horizontal line
            float alpha = 0.15f;

            if (dist < 3) { ch = 0x2501; alpha = 0.9f; }  // Heavy horizontal
            else if (dist < 6) { ch = 0x2500; alpha = 0.6f; }
            else if (dist < 10) { ch = 0x2504; alpha = 0.3f; }  // Dashed

            g.setColour(TermColors::foreground.withAlpha(alpha));
            g.drawText(juce::String::charToString(ch), i * charW, 0, charW, getHeight(), juce::Justification::centred, false);
        }
    }

    void timerCallback() override { frame++; repaint(); }
private:
    int frame = 0;
};

// ============================================
// DIVIDER - Horizontal sparkle between boxes
// ============================================
class SparkDivider : public juce::Component, public juce::Timer
{
public:
    SparkDivider() { startTimerHz(10); for (int i = 0; i < 8; i++) sparks[i] = rand() % 100; }
    ~SparkDivider() override { stopTimer(); }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(TermColors::background);
        g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 18.0f, juce::Font::plain));

        int charW = 12;
        int numChars = getWidth() / charW;

        for (int i = 0; i < numChars; i++)
        {
            bool isSpark = false;
            for (int s = 0; s < 8; s++)
                if (std::abs(i - (sparks[s] * numChars / 100)) < 2) isSpark = true;

            juce::juce_wchar ch = isSpark ? 0x2022 : 0x00B7;  // Bullet vs middle dot
            float alpha = isSpark ? 0.8f : 0.2f;
            g.setColour(TermColors::foreground.withAlpha(alpha));
            g.drawText(juce::String::charToString(ch), i * charW, 0, charW, getHeight(), juce::Justification::centred, false);
        }
    }

    void timerCallback() override
    {
        for (int i = 0; i < 8; i++) sparks[i] = (sparks[i] + 3 + (i % 3)) % 100;
        repaint();
    }
private:
    int sparks[8];
};

// ============================================
// ASCII ROOM VISUALIZER
// ============================================
class AsciiRoomVisualizer : public juce::Component, public juce::Timer
{
public:
    AsciiRoomVisualizer();
    void setRoomWidth(float w) { roomWidth = w; }
    void setRoomDepth(float d) { roomDepth = d; }
    void setRoomHeight(float h) { roomHeight = h; }
    void setNumWalls(int n) { numWalls = juce::jlimit(4, 8, n); }
    void setWallCurvature(float c) { wallCurvature = c; }
    void setCeilingCurvature(float c) { ceilCurvature = c; }
    void setCurveShape(int s) { curveShape = s; }
    void setCurveSkew(float s) { curveSkew = juce::jlimit(-1.0f, 1.0f, s); }
    void setWallIrregularity(float i) { wallIrregularity = juce::jlimit(0.0f, 1.0f, i); }

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void timerCallback() override;

private:
    float roomWidth = 10.0f, roomDepth = 10.0f, roomHeight = 4.0f;
    int numWalls = 4;
    float wallCurvature = 0.0f, ceilCurvature = 0.0f, curveSkew = 0.0f;
    float wallIrregularity = 0.0f;
    int curveShape = 0;
    float rotationAngle = 0.0f, tiltAngle = -0.5f;
    bool isDragging = false;
    juce::Point<int> lastMousePos;

    struct Point3D { float x, y, z; Point3D(float px=0, float py=0, float pz=0) : x(px), y(py), z(pz) {} };
    Point3D rotateY(Point3D p, float angle);
    Point3D rotateX(Point3D p, float angle);
    juce::Point<float> project(Point3D p, float cx, float cy, float scale);
    void drawLine3D(juce::Graphics& g, Point3D p1, Point3D p2, float cx, float cy, float scale);
    void drawRoom(juce::Graphics& g, float cx, float cy, float scale);
    void drawGrid(juce::Graphics& g, float cx, float cy, float scale);
    float applyCurveShape(float t);
};

// ============================================
// TERMINAL LOOK AND FEEL
// ============================================
class TerminalLookAndFeel : public juce::LookAndFeel_V4
{
public:
    TerminalLookAndFeel();
    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawLabel(juce::Graphics& g, juce::Label& label) override;
    void drawComboBox(juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box) override;
    void drawPopupMenuBackground(juce::Graphics& g, int width, int height) override;
    void drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area, bool, bool, bool isHighlighted,
                           bool, bool, const juce::String& text, const juce::String&, const juce::Drawable*, const juce::Colour*) override;
    void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override;
    juce::Font getMonoFont(float height);
    void setAnimationPhase(float p) { animPhase = p; }
    float animPhase = 0.0f;
};

// ============================================
// MAIN EDITOR CLASS
// ============================================
class RoomVerbAudioProcessorEditor : public juce::AudioProcessorEditor, public juce::Timer
{
public:
    explicit RoomVerbAudioProcessorEditor(RoomVerbAudioProcessor& processor);
    ~RoomVerbAudioProcessorEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void timerCallback() override;

private:
    RoomVerbAudioProcessor& audioProcessor;
    TerminalLookAndFeel terminalLF;
    AsciiRoomVisualizer roomVisualizer;

    TopBanner topBanner;
    SideBanner leftBanner, rightBanner;
    BottomBanner bottomBanner;
    SparkDivider divider1;

    juce::Slider preampSlider, roomWidthSlider, roomDepthSlider, roomHeightSlider;
    juce::Slider numWallsSlider, wallCurvatureSlider, ceilingCurvatureSlider;
    juce::Slider curveSkewSlider, decaySlider, dryWetSlider;
    juce::Slider postampSlider, highCutSlider, lowCutSlider, wallIrregularitySlider;
    juce::ComboBox wallMaterialCombo, curveShapeCombo;

    juce::Label preampLabel, roomWidthLabel, roomDepthLabel, roomHeightLabel;
    juce::Label numWallsLabel, wallCurvatureLabel, ceilingCurvatureLabel;
    juce::Label wallMaterialLabel, curveShapeLabel, curveSkewLabel, decayLabel, dryWetLabel;
    juce::Label postampLabel, highCutLabel, lowCutLabel, wallIrregularityLabel;

    juce::Label preampValue, roomWidthValue, roomDepthValue, roomHeightValue;
    juce::Label numWallsValue, wallCurvatureValue, ceilingCurvatureValue;
    juce::Label curveSkewValue, decayValue, dryWetValue;
    juce::Label postampValue, highCutValue, lowCutValue, wallIrregularityValue;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> preampAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> roomWidthAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> roomDepthAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> roomHeightAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> numWallsAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> wallCurvatureAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ceilingCurvatureAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> curveSkewAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> decayAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> dryWetAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> wallMaterialAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> curveShapeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> postampAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> highCutAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lowCutAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> wallIrregularityAttachment;

    float animPhase = 0.0f;

    void setupSlider(juce::Slider& slider, juce::Label& nameLabel, juce::Label& valueLabel, const juce::String& name);
    void updateValueLabels();
    void updateVisualizerFromParameters();
    void drawAsciiBox(juce::Graphics& g, juce::Rectangle<int> bounds, const juce::String& title);
    juce::Font getMonoFont(float size);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RoomVerbAudioProcessorEditor)
};
