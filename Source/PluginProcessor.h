/*
  ============================================
  ROOMVERB - PLUGIN PROCESSOR HEADER
  ============================================
  This file DECLARES the audio processor class.
  Think of it as a blueprint - it says what the processor CAN do,
  but the actual code is in PluginProcessor.cpp.

  In C++, we separate declarations (.h files) from implementations (.cpp files).
  This helps organize code and speeds up compilation.
*/

#pragma once  // Makes sure this file is only included once during compilation

// ============================================
// JUCE INCLUDES
// ============================================
// These bring in the JUCE framework code we need
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

// ============================================
// DSP INCLUDES
// ============================================
// Our custom reverb algorithm and EQ
#include "DSP/FDNReverb.h"
#include "DSP/Filters.h"

// ============================================
// ROOMVERB AUDIO PROCESSOR CLASS
// ============================================
// This is the main class that processes audio.
// It inherits from juce::AudioProcessor, which provides
// all the basic functionality a plugin needs.
//
// When your DAW loads this plugin, it creates an instance of this class.
// The DAW then calls methods like processBlock() to process audio.

class RoomVerbAudioProcessor : public juce::AudioProcessor
{
public:
    // ============================================
    // CONSTRUCTOR & DESTRUCTOR
    // ============================================
    // Constructor: Called when the plugin is created
    // Destructor: Called when the plugin is destroyed
    RoomVerbAudioProcessor();
    ~RoomVerbAudioProcessor() override;

    // ============================================
    // AUDIO PROCESSING
    // ============================================
    // prepareToPlay: Called before audio starts playing.
    //                This is where we set up our DSP based on sample rate and buffer size.
    // releaseResources: Called when audio stops. Clean up any resources.
    // processBlock: Called repeatedly with chunks of audio to process.
    //               This is the heart of the plugin - where the reverb magic happens!

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;

    // ============================================
    // PLUGIN INFORMATION
    // ============================================
    // These methods tell the DAW about our plugin's capabilities

    // getName: Returns the plugin name shown in the DAW
    const juce::String getName() const override { return JucePlugin_Name; }

    // acceptsMidi/producesMidi: We don't use MIDI, so both return false
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }

    // getTailLengthSeconds: How long the reverb tail lasts after input stops.
    //                       Important for DAWs to know when to stop processing.
    double getTailLengthSeconds() const override { return 5.0; }  // 5 second reverb tail

    // ============================================
    // PROGRAMS (PRESETS)
    // ============================================
    // Programs are factory presets. We'll keep it simple with just one for now.
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int index) override {}
    const juce::String getProgramName(int index) override { return {}; }
    void changeProgramName(int index, const juce::String& newName) override {}

    // ============================================
    // STATE SAVE/RESTORE
    // ============================================
    // These save and restore the plugin's parameter values.
    // When you save a DAW project, it calls getStateInformation.
    // When you load a project, it calls setStateInformation.
    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // ============================================
    // EDITOR (UI)
    // ============================================
    // hasEditor: Returns true because we have a UI
    // createEditor: Creates the UI window
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;

    // ============================================
    // PARAMETER ACCESS
    // ============================================
    // This gives access to our AudioProcessorValueTreeState (APVTS).
    // The APVTS holds all our parameters (knobs, sliders, etc.)
    // and handles saving/loading them automatically.
    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }

private:
    // ============================================
    // PARAMETER VALUE TREE STATE
    // ============================================
    // This is the modern JUCE way to manage parameters.
    // It handles:
    // - Parameter creation and ranges
    // - Thread-safe value access
    // - Automatic save/load with DAW projects
    // - Easy connection to UI sliders
    juce::AudioProcessorValueTreeState apvts;

    // ============================================
    // PARAMETER LAYOUT CREATION
    // ============================================
    // This static method creates the parameter layout.
    // We define all our knobs and their ranges here.
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // ============================================
    // DSP OBJECTS
    // ============================================
    // The FDN reverb processors (one per channel for stereo)
    FDNReverb reverbLeft;
    FDNReverb reverbRight;

    // EQ filters (one set per channel for stereo)
    HighCutFilter highCutLeft;
    HighCutFilter highCutRight;
    LowCutFilter lowCutLeft;
    LowCutFilter lowCutRight;

    // Parameter smoothing to prevent clicks
    juce::SmoothedValue<float> smoothedPreamp;
    juce::SmoothedValue<float> smoothedPostamp;

    // Track last parameter values to detect changes
    float lastRoomWidth = -1.0f;
    float lastRoomDepth = -1.0f;
    float lastRoomHeight = -1.0f;
    int lastNumWalls = -1;
    float lastWallCurve = -1.0f;
    float lastCeilCurve = -1.0f;
    int lastMaterial = -1;

    // ============================================
    // JUCE MACRO
    // ============================================
    // This macro is required by JUCE for proper memory management.
    // Don't remove it!
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RoomVerbAudioProcessor)
};
