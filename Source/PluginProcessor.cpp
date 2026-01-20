/*
  ============================================
  ROOMVERB - PLUGIN PROCESSOR IMPLEMENTATION
  ============================================
  This file contains the actual code for our audio processor.
  It implements all the methods declared in PluginProcessor.h.

  The most important method is processBlock() - that's where
  audio comes in, gets processed, and goes back out.
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

// ============================================
// CONSTRUCTOR
// ============================================
// This is called when the plugin is first loaded.
// We initialize the AudioProcessor base class and set up our parameters.

RoomVerbAudioProcessor::RoomVerbAudioProcessor()
    : AudioProcessor(
          // BusesProperties defines our audio input/output configuration
          // We want stereo in and stereo out
          BusesProperties()
              .withInput("Input", juce::AudioChannelSet::stereo(), true)
              .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      // Initialize our parameter system with the layout we define below
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
    // Constructor body - nothing else needed for now
    // The APVTS initialization above sets up all our parameters
}

// ============================================
// DESTRUCTOR
// ============================================
// Called when the plugin is unloaded. Clean up any resources here.

RoomVerbAudioProcessor::~RoomVerbAudioProcessor()
{
    // Nothing to clean up manually - JUCE handles it
}

// ============================================
// PARAMETER LAYOUT
// ============================================
// This creates ALL the parameters our plugin will have.
// Each parameter has:
// - An ID (unique string identifier)
// - A name (displayed in the DAW)
// - A range (minimum, maximum, default values)

juce::AudioProcessorValueTreeState::ParameterLayout RoomVerbAudioProcessor::createParameterLayout()
{
    // Vector to hold all our parameters
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // ----------------------------------------
    // PREAMP
    // ----------------------------------------
    // Boosts or cuts the input signal before it hits the reverb.
    // Range: 0.0 (silence) to 2.0 (+6dB), default 1.0 (unity gain)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"preamp", 1},    // Parameter ID and version
        "Preamp",                           // Display name
        juce::NormalisableRange<float>(0.0f, 2.0f, 0.01f),  // min, max, step
        1.0f                                // Default value
    ));

    // ----------------------------------------
    // ROOM DIMENSIONS
    // ----------------------------------------
    // These control the simulated room size in meters.
    // Larger rooms = longer reverb times

    // Room Width (left-right dimension)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"roomWidth", 1},
        "Room Width",
        juce::NormalisableRange<float>(1.0f, 50.0f, 0.1f),  // 1 to 50 meters
        10.0f  // Default: 10 meters (medium room)
    ));

    // Room Depth (front-back dimension)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"roomDepth", 1},
        "Room Depth",
        juce::NormalisableRange<float>(1.0f, 50.0f, 0.1f),
        10.0f
    ));

    // Room Height (floor-ceiling dimension)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"roomHeight", 1},
        "Room Height",
        juce::NormalisableRange<float>(1.0f, 20.0f, 0.1f),  // 1 to 20 meters
        3.0f  // Default: 3 meters (typical ceiling height)
    ));

    // ----------------------------------------
    // WALL CONFIGURATION
    // ----------------------------------------
    // numWalls: How many walls the room has (4 = square, 6 = hexagonal, 8 = octagonal)
    // More walls generally creates denser, more complex reflections
    params.push_back(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID{"numWalls", 1},
        "Number of Walls",
        4, 8,  // Range: 4 to 8 walls
        4      // Default: 4 (square room)
    ));

    // Wall Curvature: 0 = flat walls, 1 = fully curved (like a dome)
    // Curved walls create more diffuse reflections
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"wallCurvature", 1},
        "Wall Curvature",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.0f  // Default: flat walls
    ));

    // Ceiling Curvature: Same concept but for the ceiling
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"ceilingCurvature", 1},
        "Ceiling Curvature",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.0f  // Default: flat ceiling
    ));

    // ----------------------------------------
    // CURVE SHAPE
    // ----------------------------------------
    // Controls the mathematical shape of the wall/ceiling curves
    // More dramatic options for interesting room shapes
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"curveShape", 1},
        "Curve Shape",
        juce::StringArray{"Sine", "Gaussian", "Sawtooth", "Wave", "Catenary", "Hyperbolic", "Steps", "Dome"},
        0  // Default: Sine
    ));

    // ----------------------------------------
    // CURVE SKEW
    // ----------------------------------------
    // Shifts the peak of curves left or right for asymmetric rooms
    // -1 = peak at left, 0 = centered, 1 = peak at right
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"curveSkew", 1},
        "Curve Skew",
        juce::NormalisableRange<float>(-1.0f, 1.0f, 0.01f),
        0.0f  // Default: centered (symmetric)
    ));

    // ----------------------------------------
    // DECAY TIME
    // ----------------------------------------
    // Controls how long the reverb tail lasts
    // Longer decay = more sustained reverb
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"decay", 1},
        "Decay Time",
        juce::NormalisableRange<float>(0.1f, 10.0f, 0.01f, 0.5f),  // Skewed for better control
        2.0f  // Default: 2 seconds
    ));

    // ----------------------------------------
    // DRY/WET MIX
    // ----------------------------------------
    // 0 = fully dry (no reverb), 1 = fully wet (only reverb)
    // Allows blending between dry and processed signal
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"dryWet", 1},
        "Dry/Wet",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.5f  // Default: 50% mix
    ));

    // ----------------------------------------
    // WALL MATERIAL
    // ----------------------------------------
    // Different materials absorb and reflect sound differently.
    // This dramatically affects the character of the reverb.
    // 0 = Wood (warm, moderate absorption)
    // 1 = Metal (bright, very reflective)
    // 2 = Foam (dead, high absorption)
    // 3 = Glass (bright, frequency-dependent)
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"wallMaterial", 1},
        "Wall Material",
        juce::StringArray{"Wood", "Metal", "Foam", "Glass"},
        0  // Default: Wood
    ));

    // ----------------------------------------
    // POST-AMPLIFIER
    // ----------------------------------------
    // Controls the output level after reverb processing.
    // Useful for gain staging with other effects.
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"postamp", 1},
        "Post Amp",
        juce::NormalisableRange<float>(0.0f, 2.0f, 0.01f),
        1.0f  // Default: unity gain
    ));

    // ----------------------------------------
    // EQ FILTERS
    // ----------------------------------------
    // High Cut: Removes frequencies ABOVE this value (makes reverb darker)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"highCut", 1},
        "High Cut",
        juce::NormalisableRange<float>(1000.0f, 20000.0f, 1.0f, 0.3f),  // Skewed for better control
        20000.0f  // Default: 20kHz (fully open)
    ));

    // Low Cut: Removes frequencies BELOW this value (reduces muddiness)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"lowCut", 1},
        "Low Cut",
        juce::NormalisableRange<float>(20.0f, 1000.0f, 1.0f, 0.3f),  // Skewed for better control
        20.0f  // Default: 20Hz (fully open)
    ));

    // ----------------------------------------
    // WALL IRREGULARITY
    // ----------------------------------------
    // Controls how much wall lengths vary from each other
    // 0 = regular polygon (all walls equal), 1 = highly irregular shape
    // Creates more realistic, non-uniform room shapes
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"wallIrregularity", 1},
        "Wall Irregularity",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f),
        0.0f  // Default: regular polygon
    ));

    // Return all parameters as the layout
    return { params.begin(), params.end() };
}

// ============================================
// PREPARE TO PLAY
// ============================================
// Called by the DAW before audio processing starts.
// This is where we initialize our DSP objects with the correct sample rate.
//
// Parameters:
// - sampleRate: How many samples per second (e.g., 44100, 48000, 96000)
// - samplesPerBlock: How many samples we'll process at once (e.g., 256, 512)

void RoomVerbAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    // ----------------------------------------
    // INITIALIZE FDN REVERB
    // ----------------------------------------
    // We have two reverb instances - one for left channel, one for right.
    // This creates true stereo reverb (each channel processed independently).
    reverbLeft.prepare(sampleRate, samplesPerBlock);
    reverbRight.prepare(sampleRate, samplesPerBlock);

    // ----------------------------------------
    // INITIALIZE EQ FILTERS
    // ----------------------------------------
    // High cut (lowpass) and low cut (highpass) filters for each channel.
    // These shape the frequency content of the reverb tail.
    highCutLeft.prepare(sampleRate);
    highCutRight.prepare(sampleRate);
    lowCutLeft.prepare(sampleRate);
    lowCutRight.prepare(sampleRate);

    // Set initial filter frequencies
    highCutLeft.setCutoff(*apvts.getRawParameterValue("highCut"));
    highCutRight.setCutoff(*apvts.getRawParameterValue("highCut"));
    lowCutLeft.setCutoff(*apvts.getRawParameterValue("lowCut"));
    lowCutRight.setCutoff(*apvts.getRawParameterValue("lowCut"));

    // ----------------------------------------
    // INITIALIZE PARAMETER SMOOTHING
    // ----------------------------------------
    // SmoothedValue prevents clicks when parameters change suddenly.
    // The ramp length is how many samples it takes to reach the target value.
    // 0.02 seconds (20ms) is a good balance between responsiveness and smoothness.
    smoothedPreamp.reset(sampleRate, 0.02);
    smoothedPostamp.reset(sampleRate, 0.02);

    // Set initial values
    smoothedPreamp.setCurrentAndTargetValue(*apvts.getRawParameterValue("preamp"));
    smoothedPostamp.setCurrentAndTargetValue(*apvts.getRawParameterValue("postamp"));

    // ----------------------------------------
    // RESET PARAMETER TRACKING
    // ----------------------------------------
    // Force room parameters to update on first processBlock
    lastRoomWidth = -1.0f;
    lastRoomDepth = -1.0f;
    lastRoomHeight = -1.0f;
    lastNumWalls = -1;
    lastWallCurve = -1.0f;
    lastCeilCurve = -1.0f;
    lastMaterial = -1;
}

// ============================================
// RELEASE RESOURCES
// ============================================
// Called when audio processing stops.
// Free any resources that were allocated in prepareToPlay.

void RoomVerbAudioProcessor::releaseResources()
{
    // Clear the reverb buffers to free memory
    reverbLeft.clear();
    reverbRight.clear();
}

// ============================================
// PROCESS BLOCK
// ============================================
// This is THE MOST IMPORTANT METHOD in the entire plugin!
// The DAW calls this repeatedly with chunks of audio.
//
// Parameters:
// - buffer: Contains the input audio. We modify it in-place for output.
// - midiMessages: MIDI data (we ignore this since we're not a MIDI effect)
//
// The buffer contains audio samples organized as:
// - Each channel is a separate array of floats
// - Each float is a sample value, typically between -1.0 and 1.0
// - For stereo: channel 0 = left, channel 1 = right

void RoomVerbAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    // We don't use MIDI, so ignore it
    juce::ignoreUnused(midiMessages);

    // Prevent denormals (tiny numbers that slow down CPU)
    juce::ScopedNoDenormals noDenormals;

    // Get the number of input and output channels
    auto totalNumInputChannels = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    // Clear any extra output channels that don't have corresponding inputs
    // This prevents garbage noise in unused channels
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    // ----------------------------------------
    // GET PARAMETER VALUES
    // ----------------------------------------
    // Read the current values of all our parameters.
    // getRawParameterValue returns a pointer to the value, so we dereference it with *

    float preamp = *apvts.getRawParameterValue("preamp");
    float roomWidth = *apvts.getRawParameterValue("roomWidth");
    float roomDepth = *apvts.getRawParameterValue("roomDepth");
    float roomHeight = *apvts.getRawParameterValue("roomHeight");
    int numWalls = static_cast<int>(*apvts.getRawParameterValue("numWalls"));
    float wallCurvature = *apvts.getRawParameterValue("wallCurvature");
    float ceilingCurvature = *apvts.getRawParameterValue("ceilingCurvature");
    int wallMaterial = static_cast<int>(*apvts.getRawParameterValue("wallMaterial"));
    float decay = *apvts.getRawParameterValue("decay");
    float dryWet = *apvts.getRawParameterValue("dryWet");
    float postamp = *apvts.getRawParameterValue("postamp");
    float highCut = *apvts.getRawParameterValue("highCut");
    float lowCut = *apvts.getRawParameterValue("lowCut");

    // ----------------------------------------
    // UPDATE EQ FILTER FREQUENCIES
    // ----------------------------------------
    // Set the cutoff frequencies for the EQ filters
    highCutLeft.setCutoff(highCut);
    highCutRight.setCutoff(highCut);
    lowCutLeft.setCutoff(lowCut);
    lowCutRight.setCutoff(lowCut);

    // ----------------------------------------
    // UPDATE ROOM PARAMETERS IF CHANGED
    // ----------------------------------------
    // Only update the reverb when parameters actually change.
    // This is more efficient than updating every buffer.
    bool roomParamsChanged = (roomWidth != lastRoomWidth ||
                              roomDepth != lastRoomDepth ||
                              roomHeight != lastRoomHeight ||
                              numWalls != lastNumWalls ||
                              wallCurvature != lastWallCurve ||
                              ceilingCurvature != lastCeilCurve);

    if (roomParamsChanged)
    {
        reverbLeft.updateRoomParameters(roomWidth, roomDepth, roomHeight,
                                        numWalls, wallCurvature, ceilingCurvature);
        reverbRight.updateRoomParameters(roomWidth, roomDepth, roomHeight,
                                         numWalls, wallCurvature, ceilingCurvature);
        lastRoomWidth = roomWidth;
        lastRoomDepth = roomDepth;
        lastRoomHeight = roomHeight;
        lastNumWalls = numWalls;
        lastWallCurve = wallCurvature;
        lastCeilCurve = ceilingCurvature;
    }

    // Update material if changed
    if (wallMaterial != lastMaterial)
    {
        reverbLeft.setMaterial(wallMaterial);
        reverbRight.setMaterial(wallMaterial);
        lastMaterial = wallMaterial;
    }

    // Update decay time (always update as it affects feedback)
    reverbLeft.setDecay(decay);
    reverbRight.setDecay(decay);

    // ----------------------------------------
    // UPDATE SMOOTHED PARAMETERS
    // ----------------------------------------
    // Set target values for smoothed parameters
    smoothedPreamp.setTargetValue(preamp);
    smoothedPostamp.setTargetValue(postamp);

    // ----------------------------------------
    // AUDIO PROCESSING
    // ----------------------------------------
    // Signal flow: preamp -> soft clip -> reverb -> high cut -> low cut -> soft clip -> postamp
    //
    // The soft clipping prevents harsh digital distortion at both stages:
    // - Before reverb: prevents the reverb from being overdriven
    // - After reverb: prevents output clipping from high postamp settings

    // Get pointers to left and right channel data
    auto* leftChannel = buffer.getWritePointer(0);
    auto* rightChannel = totalNumInputChannels > 1 ? buffer.getWritePointer(1) : nullptr;

    // Process each sample
    for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
    {
        // Get smoothed gain values for this sample
        float currentPreamp = smoothedPreamp.getNextValue();
        float currentPostamp = smoothedPostamp.getNextValue();

        // ----------------------------------------
        // LEFT CHANNEL
        // ----------------------------------------
        // Store original dry signal
        float leftDry = leftChannel[sample];

        // Apply preamp to input going to reverb
        float leftInput = leftDry * currentPreamp;

        // Soft clip input to prevent reverb overload
        leftInput = SoftClipper::processSampleWithThreshold(leftInput, 0.9f);

        // Process through FDN reverb
        float leftWet = reverbLeft.processSample(leftInput);

        // Apply high cut filter (removes harsh high frequencies)
        leftWet = highCutLeft.processSample(leftWet);

        // Apply low cut filter (removes muddy low frequencies)
        leftWet = lowCutLeft.processSample(leftWet);

        // Mix dry and wet signals based on dryWet parameter
        // dryWet = 0: fully dry, dryWet = 1: fully wet
        float leftMixed = leftDry * (1.0f - dryWet) + leftWet * dryWet;

        // Apply postamp
        leftMixed *= currentPostamp;

        // Soft clip output to prevent harsh clipping
        leftMixed = SoftClipper::processSampleWithThreshold(leftMixed, 0.95f);

        // Write to output
        leftChannel[sample] = leftMixed;

        // ----------------------------------------
        // RIGHT CHANNEL
        // ----------------------------------------
        if (rightChannel != nullptr)
        {
            // Store original dry signal
            float rightDry = rightChannel[sample];

            // Apply preamp to input going to reverb
            float rightInput = rightDry * currentPreamp;

            // Soft clip input
            rightInput = SoftClipper::processSampleWithThreshold(rightInput, 0.9f);

            // Process through FDN reverb
            float rightWet = reverbRight.processSample(rightInput);

            // Apply high cut filter
            rightWet = highCutRight.processSample(rightWet);

            // Apply low cut filter
            rightWet = lowCutRight.processSample(rightWet);

            // Mix dry and wet signals
            float rightMixed = rightDry * (1.0f - dryWet) + rightWet * dryWet;

            // Apply postamp
            rightMixed *= currentPostamp;

            // Soft clip output
            rightMixed = SoftClipper::processSampleWithThreshold(rightMixed, 0.95f);

            // Write to output
            rightChannel[sample] = rightMixed;
        }
    }
}

// ============================================
// CREATE EDITOR
// ============================================
// Creates and returns the plugin's UI.
// The DAW calls this when the user opens the plugin window.

juce::AudioProcessorEditor* RoomVerbAudioProcessor::createEditor()
{
    return new RoomVerbAudioProcessorEditor(*this);
}

// ============================================
// STATE SAVE/RESTORE
// ============================================
// These methods save and restore parameter values when
// the DAW project is saved and loaded.

void RoomVerbAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    // Convert our parameter state to XML format
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());

    // Copy the XML to the memory block the DAW will save
    copyXmlToBinary(*xml, destData);
}

void RoomVerbAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    // Convert the binary data back to XML
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));

    // If valid, restore our parameters from the XML
    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

// ============================================
// PLUGIN INSTANTIATION
// ============================================
// This function is called by the DAW to create an instance of our plugin.
// It's required by JUCE - don't change it!

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new RoomVerbAudioProcessor();
}
