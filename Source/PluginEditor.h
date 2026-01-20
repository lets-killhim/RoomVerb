/*
  ============================================
  ROOMVERB - PLUGIN EDITOR HEADER
  ============================================
  This file declares the plugin's user interface (UI).
  The Editor is what you see when you open the plugin in your DAW.

  For now, we're using a simple generic editor with basic sliders.
  Later, we can replace this with a custom-designed UI.
*/

#pragma once

#include "PluginProcessor.h"

// ============================================
// ROOMVERB EDITOR CLASS
// ============================================
// This class creates and manages the plugin's UI.
// It inherits from juce::AudioProcessorEditor, which provides
// the basic window and rendering functionality.

class RoomVerbAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    // ============================================
    // CONSTRUCTOR & DESTRUCTOR
    // ============================================
    // Constructor takes a reference to our processor so we can access parameters
    explicit RoomVerbAudioProcessorEditor(RoomVerbAudioProcessor& processor);
    ~RoomVerbAudioProcessorEditor() override;

    // ============================================
    // UI RENDERING
    // ============================================
    // paint: Draws the background and any custom graphics
    // resized: Called when the window is resized - position components here
    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    // ============================================
    // REFERENCE TO PROCESSOR
    // ============================================
    // We keep a reference to the processor to access parameters
    RoomVerbAudioProcessor& audioProcessor;

    // ============================================
    // UI COMPONENTS
    // ============================================
    // Sliders for each parameter
    juce::Slider preampSlider;
    juce::Slider roomWidthSlider;
    juce::Slider roomDepthSlider;
    juce::Slider roomHeightSlider;
    juce::Slider numWallsSlider;
    juce::Slider wallCurvatureSlider;
    juce::Slider ceilingCurvatureSlider;
    juce::ComboBox wallMaterialCombo;
    juce::Slider postampSlider;
    juce::Slider highCutSlider;
    juce::Slider lowCutSlider;

    // Labels for each slider
    juce::Label preampLabel;
    juce::Label roomWidthLabel;
    juce::Label roomDepthLabel;
    juce::Label roomHeightLabel;
    juce::Label numWallsLabel;
    juce::Label wallCurvatureLabel;
    juce::Label ceilingCurvatureLabel;
    juce::Label wallMaterialLabel;
    juce::Label postampLabel;
    juce::Label highCutLabel;
    juce::Label lowCutLabel;

    // ============================================
    // PARAMETER ATTACHMENTS
    // ============================================
    // These connect our sliders to the parameters in the APVTS.
    // When you move a slider, the parameter updates automatically.
    // When automation moves a parameter, the slider follows.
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

    // ============================================
    // HELPER METHODS
    // ============================================
    // Sets up a slider with common settings
    void setupSlider(juce::Slider& slider, juce::Label& label, const juce::String& labelText);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RoomVerbAudioProcessorEditor)
};
