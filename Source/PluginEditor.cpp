/*
  ============================================
  ROOMVERB - PLUGIN EDITOR IMPLEMENTATION
  ============================================
  This file contains the UI code for the plugin.
  It creates sliders for all parameters and displays them in a window.

  The UI is intentionally simple for now - just basic sliders with labels.
  Once the audio processing works, we can design a more professional UI.
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

// ============================================
// CONSTRUCTOR
// ============================================
// Sets up all the UI components and connects them to parameters.

RoomVerbAudioProcessorEditor::RoomVerbAudioProcessorEditor(RoomVerbAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    // ----------------------------------------
    // SETUP ALL SLIDERS
    // ----------------------------------------
    // Each slider gets:
    // - A style (rotary or linear)
    // - A label with its name
    // - An attachment to its parameter

    // Preamp slider
    setupSlider(preampSlider, preampLabel, "Preamp");
    preampAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getAPVTS(), "preamp", preampSlider);

    // Room Width slider
    setupSlider(roomWidthSlider, roomWidthLabel, "Width (m)");
    roomWidthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getAPVTS(), "roomWidth", roomWidthSlider);

    // Room Depth slider
    setupSlider(roomDepthSlider, roomDepthLabel, "Depth (m)");
    roomDepthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getAPVTS(), "roomDepth", roomDepthSlider);

    // Room Height slider
    setupSlider(roomHeightSlider, roomHeightLabel, "Height (m)");
    roomHeightAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getAPVTS(), "roomHeight", roomHeightSlider);

    // Number of Walls slider
    setupSlider(numWallsSlider, numWallsLabel, "Walls");
    numWallsSlider.setRange(4, 8, 1);  // Integer steps
    numWallsAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getAPVTS(), "numWalls", numWallsSlider);

    // Wall Curvature slider
    setupSlider(wallCurvatureSlider, wallCurvatureLabel, "Wall Curve");
    wallCurvatureAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getAPVTS(), "wallCurvature", wallCurvatureSlider);

    // Ceiling Curvature slider
    setupSlider(ceilingCurvatureSlider, ceilingCurvatureLabel, "Ceil Curve");
    ceilingCurvatureAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getAPVTS(), "ceilingCurvature", ceilingCurvatureSlider);

    // ----------------------------------------
    // WALL MATERIAL COMBO BOX
    // ----------------------------------------
    // This is a dropdown menu for selecting wall material

    wallMaterialCombo.addItem("Wood", 1);
    wallMaterialCombo.addItem("Metal", 2);
    wallMaterialCombo.addItem("Foam", 3);
    wallMaterialCombo.addItem("Glass", 4);
    addAndMakeVisible(wallMaterialCombo);

    wallMaterialLabel.setText("Material", juce::dontSendNotification);
    wallMaterialLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(wallMaterialLabel);

    wallMaterialAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor.getAPVTS(), "wallMaterial", wallMaterialCombo);

    // Postamp slider
    setupSlider(postampSlider, postampLabel, "Post Amp");
    postampAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getAPVTS(), "postamp", postampSlider);

    // High Cut slider
    setupSlider(highCutSlider, highCutLabel, "High Cut");
    highCutSlider.setTextValueSuffix(" Hz");
    highCutAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getAPVTS(), "highCut", highCutSlider);

    // Low Cut slider
    setupSlider(lowCutSlider, lowCutLabel, "Low Cut");
    lowCutSlider.setTextValueSuffix(" Hz");
    lowCutAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getAPVTS(), "lowCut", lowCutSlider);

    // ----------------------------------------
    // WINDOW SIZE
    // ----------------------------------------
    // Set the plugin window size (width x height in pixels)
    setSize(600, 400);
}

// ============================================
// DESTRUCTOR
// ============================================
RoomVerbAudioProcessorEditor::~RoomVerbAudioProcessorEditor()
{
    // Nothing to clean up - JUCE handles it
}

// ============================================
// SETUP SLIDER HELPER
// ============================================
// Configures a slider with consistent settings

void RoomVerbAudioProcessorEditor::setupSlider(juce::Slider& slider, juce::Label& label, const juce::String& labelText)
{
    // Rotary style looks like a knob
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);

    // Text box below the knob shows the current value
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);

    // Make the slider visible
    addAndMakeVisible(slider);

    // Setup the label
    label.setText(labelText, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(label);
}

// ============================================
// PAINT
// ============================================
// Draws the background and any graphics.
// Called automatically when the window needs to be redrawn.

void RoomVerbAudioProcessorEditor::paint(juce::Graphics& g)
{
    // Fill background with a dark gray color
    g.fillAll(juce::Colour(40, 40, 45));

    // Draw plugin title
    g.setColour(juce::Colours::white);
    g.setFont(24.0f);
    g.drawFittedText("RoomVerb", getLocalBounds().removeFromTop(40), juce::Justification::centred, 1);

    // Draw section dividers
    g.setColour(juce::Colour(60, 60, 65));
    g.drawLine(200, 50, 200, getHeight() - 10, 1.0f);
    g.drawLine(400, 50, 400, getHeight() - 10, 1.0f);
}

// ============================================
// RESIZED
// ============================================
// Called when the window is resized.
// This is where we position all our UI components.

void RoomVerbAudioProcessorEditor::resized()
{
    // Layout constants
    const int knobWidth = 80;
    const int knobHeight = 80;
    const int labelHeight = 20;
    const int padding = 10;
    const int startY = 50;

    // ----------------------------------------
    // LEFT SECTION - Gain Controls
    // ----------------------------------------
    int x = padding;
    int y = startY;

    preampLabel.setBounds(x, y, knobWidth, labelHeight);
    preampSlider.setBounds(x, y + labelHeight, knobWidth, knobHeight);

    y += labelHeight + knobHeight + padding;

    postampLabel.setBounds(x, y, knobWidth, labelHeight);
    postampSlider.setBounds(x, y + labelHeight, knobWidth, knobHeight);

    // ----------------------------------------
    // LEFT-CENTER SECTION - Room Dimensions
    // ----------------------------------------
    x = 100;
    y = startY;

    roomWidthLabel.setBounds(x, y, knobWidth, labelHeight);
    roomWidthSlider.setBounds(x, y + labelHeight, knobWidth, knobHeight);

    x += knobWidth + padding;

    roomDepthLabel.setBounds(x, y, knobWidth, labelHeight);
    roomDepthSlider.setBounds(x, y + labelHeight, knobWidth, knobHeight);

    x = 100;
    y += labelHeight + knobHeight + padding;

    roomHeightLabel.setBounds(x, y, knobWidth, labelHeight);
    roomHeightSlider.setBounds(x, y + labelHeight, knobWidth, knobHeight);

    // ----------------------------------------
    // CENTER SECTION - Wall Settings
    // ----------------------------------------
    x = 280;
    y = startY;

    numWallsLabel.setBounds(x, y, knobWidth, labelHeight);
    numWallsSlider.setBounds(x, y + labelHeight, knobWidth, knobHeight);

    y += labelHeight + knobHeight + padding;

    wallCurvatureLabel.setBounds(x, y, knobWidth, labelHeight);
    wallCurvatureSlider.setBounds(x, y + labelHeight, knobWidth, knobHeight);

    x += knobWidth + padding;
    y = startY;

    ceilingCurvatureLabel.setBounds(x, y, knobWidth, labelHeight);
    ceilingCurvatureSlider.setBounds(x, y + labelHeight, knobWidth, knobHeight);

    y += labelHeight + knobHeight + padding;

    wallMaterialLabel.setBounds(x, y, knobWidth, labelHeight);
    wallMaterialCombo.setBounds(x, y + labelHeight, knobWidth, 25);

    // ----------------------------------------
    // RIGHT SECTION - EQ
    // ----------------------------------------
    x = 480;
    y = startY;

    highCutLabel.setBounds(x, y, knobWidth, labelHeight);
    highCutSlider.setBounds(x, y + labelHeight, knobWidth, knobHeight);

    y += labelHeight + knobHeight + padding;

    lowCutLabel.setBounds(x, y, knobWidth, labelHeight);
    lowCutSlider.setBounds(x, y + labelHeight, knobWidth, knobHeight);
}
