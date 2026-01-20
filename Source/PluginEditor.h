/*
  ============================================
  ROOMVERB - TERMINAL/TUI STYLE UI
  ============================================

  This UI mimics a terminal/command-line interface aesthetic:
  - Black background with white/green monospace text
  - ASCII box-drawing characters for borders
  - Text-based sliders instead of graphical knobs
  - Simple wireframe room visualization
*/

#pragma once

#include "PluginProcessor.h"

// ============================================
// TERMINAL COLORS
// ============================================
namespace TermColors
{
    const juce::Colour background   (0xFF0A0A0A);  // Near black
    const juce::Colour foreground   (0xFFE0E0E0);  // Light gray/white
    const juce::Colour dimText      (0xFF606060);  // Dim gray
    const juce::Colour highlight    (0xFF00FF00);  // Bright green
    const juce::Colour accent       (0xFF00AAAA);  // Cyan
    const juce::Colour border       (0xFF404040);  // Border gray
}

// ============================================
// ASCII ROOM VISUALIZER
// ============================================
// Renders a simple wireframe room using basic lines

class AsciiRoomVisualizer : public juce::Component, public juce::Timer
{
public:
    AsciiRoomVisualizer();
    ~AsciiRoomVisualizer() override = default;

    void setRoomWidth(float width);
    void setRoomDepth(float depth);
    void setRoomHeight(float height);
    void setNumWalls(int walls);
    void setWallCurvature(float curvature);
    void setCeilingCurvature(float curve);

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void timerCallback() override;

private:
    float roomWidth = 10.0f;
    float roomDepth = 10.0f;
    float roomHeight = 4.0f;
    int numWalls = 4;
    float wallCurvature = 0.0f;
    float ceilCurvature = 0.0f;

    float rotationAngle = 0.0f;
    float tiltAngle = 0.3f;
    bool isDragging = false;
    juce::Point<int> lastMousePos;

    struct Point3D { float x, y, z; Point3D(float px=0, float py=0, float pz=0) : x(px), y(py), z(pz) {} };

    Point3D rotateY(Point3D p, float angle);
    Point3D rotateX(Point3D p, float angle);
    juce::Point<float> project(Point3D p, float cx, float cy, float scale);
    void drawLine3D(juce::Graphics& g, Point3D p1, Point3D p2, float cx, float cy, float scale);
    void drawRoom(juce::Graphics& g, float cx, float cy, float scale);
    void drawGrid(juce::Graphics& g, float cx, float cy, float scale);
};

// ============================================
// TERMINAL LOOK AND FEEL
// ============================================

class TerminalLookAndFeel : public juce::LookAndFeel_V4
{
public:
    TerminalLookAndFeel();

    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          juce::Slider::SliderStyle style, juce::Slider& slider) override;

    void drawLabel(juce::Graphics& g, juce::Label& label) override;

    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override;

    void drawPopupMenuBackground(juce::Graphics& g, int width, int height) override;

    void drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                           bool isSeparator, bool isActive, bool isHighlighted,
                           bool isTicked, bool hasSubMenu, const juce::String& text,
                           const juce::String& shortcutKeyText, const juce::Drawable* icon,
                           const juce::Colour* textColour) override;

    juce::Font getMonoFont(float height);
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

    // Horizontal sliders
    juce::Slider preampSlider;
    juce::Slider roomWidthSlider;
    juce::Slider roomDepthSlider;
    juce::Slider roomHeightSlider;
    juce::Slider numWallsSlider;
    juce::Slider wallCurvatureSlider;
    juce::Slider ceilingCurvatureSlider;
    juce::Slider postampSlider;
    juce::Slider highCutSlider;
    juce::Slider lowCutSlider;

    juce::ComboBox wallMaterialCombo;

    // Labels
    juce::Label preampLabel, roomWidthLabel, roomDepthLabel, roomHeightLabel;
    juce::Label numWallsLabel, wallCurvatureLabel, ceilingCurvatureLabel;
    juce::Label wallMaterialLabel, postampLabel, highCutLabel, lowCutLabel;

    // Value display labels
    juce::Label preampValue, roomWidthValue, roomDepthValue, roomHeightValue;
    juce::Label numWallsValue, wallCurvatureValue, ceilingCurvatureValue;
    juce::Label postampValue, highCutValue, lowCutValue;

    // Attachments
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> preampAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> roomWidthAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> roomDepthAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> roomHeightAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> numWallsAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> wallCurvatureAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ceilingCurvatureAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> wallMaterialAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> postampAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> highCutAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lowCutAttachment;

    void setupSlider(juce::Slider& slider, juce::Label& nameLabel, juce::Label& valueLabel,
                     const juce::String& name);
    void updateValueLabels();
    void updateVisualizerFromParameters();
    void drawAsciiBox(juce::Graphics& g, juce::Rectangle<int> bounds, const juce::String& title);
    juce::Font getMonoFont(float size);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RoomVerbAudioProcessorEditor)
};
