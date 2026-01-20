/*
  ============================================
  FEEDBACK DELAY NETWORK (FDN) REVERB
  ============================================
  This is the heart of the reverb effect.

  WHAT IS AN FDN?
  An FDN uses multiple delay lines connected in a feedback loop
  through a mixing matrix. Each delay line represents sound
  bouncing off a different surface in the room.

  HOW IT CREATES REVERB:
  1. Input goes into all delay lines
  2. Each delay line outputs a delayed version of the input
  3. These outputs go through a mixing matrix (Hadamard)
  4. The mixed signals feed back into the delay lines
  5. This creates increasingly dense echoes that decay over time

  WHY FDN?
  - Computationally efficient (important for real-time audio)
  - Creates natural-sounding decay
  - Parameters map well to room characteristics
  - Used in many commercial reverb plugins

  THE HADAMARD MATRIX:
  This is a special matrix that mixes the delay outputs.
  It ensures energy is distributed evenly and the reverb
  decays naturally without strange resonances.

  AUDIO ENGINEER PERSPECTIVE:
  Think of the room dimensions as affecting early reflections
  and the material affecting how quickly different frequencies decay.
  Larger rooms = longer delays = longer reverb.
  Absorbent materials = faster high-frequency decay = darker reverb.
*/

#pragma once

#include <array>
#include <cmath>
#include "DelayLine.h"
#include "AllpassFilter.h"
#include "MaterialAbsorption.h"

class FDNReverb
{
public:
    // ============================================
    // CONSTANTS
    // ============================================
    // We use 8 delay lines for a rich, dense reverb
    static constexpr int NUM_DELAYS = 8;

    // Speed of sound in air at 20°C (meters per second)
    static constexpr float SPEED_OF_SOUND = 343.0f;

    FDNReverb() = default;

    // ============================================
    // PREPARE
    // ============================================
    // Initialize the reverb for a given sample rate.
    // Must be called before processing.
    void prepare(double sampleRate, int samplesPerBlock)
    {
        currentSampleRate = sampleRate;

        // Calculate maximum delay needed for a 50m room
        // delay = distance / speed_of_sound * sample_rate
        // For a 50m room, sound travels 100m (to wall and back)
        int maxDelaySamples = static_cast<int>((100.0 / SPEED_OF_SOUND) * sampleRate) + 1000;

        // Initialize all delay lines
        for (int i = 0; i < NUM_DELAYS; ++i)
        {
            delayLines[i].prepare(maxDelaySamples);
        }

        // Initialize input diffusion allpass filters
        // These smear the input before it enters the FDN
        // Using prime number delays to avoid resonances
        int diffusionDelays[4] = {142, 107, 379, 277};
        for (int i = 0; i < 4; ++i)
        {
            inputDiffusers[i].prepare(diffusionDelays[i], 0.5f);
        }

        // Initialize damping filters (one-pole lowpass per delay line)
        for (int i = 0; i < NUM_DELAYS; ++i)
        {
            dampingState[i] = 0.0f;
        }

        // Set default room parameters
        updateRoomParameters(10.0f, 10.0f, 3.0f, 4, 0.0f, 0.0f);
        setMaterial(0); // Wood
    }

    // ============================================
    // CLEAR
    // ============================================
    // Reset all delay lines and filters
    void clear()
    {
        for (auto& delay : delayLines)
            delay.clear();

        for (auto& diffuser : inputDiffusers)
            diffuser.clear();

        for (auto& state : dampingState)
            state = 0.0f;
    }

    // ============================================
    // UPDATE ROOM PARAMETERS
    // ============================================
    // Recalculates delay times based on room dimensions.
    //
    // width, depth, height: Room dimensions in meters
    // numWalls: Number of walls (4-8)
    // wallCurve, ceilCurve: Curvature (0-1)
    void updateRoomParameters(float width, float depth, float height,
                              int numWalls, float wallCurve, float ceilCurve)
    {
        // ----------------------------------------
        // CALCULATE BASE DELAY TIMES
        // ----------------------------------------
        // Each delay line simulates sound traveling to a surface and back.
        // We use different combinations of dimensions for variety.

        // Room volume affects overall reverb time
        float roomVolume = width * depth * height;

        // Base time for sound to travel across each dimension (in seconds)
        float timeWidth = (2.0f * width) / SPEED_OF_SOUND;
        float timeDepth = (2.0f * depth) / SPEED_OF_SOUND;
        float timeHeight = (2.0f * height) / SPEED_OF_SOUND;

        // Create 8 different delay times using combinations
        // These represent different reflection paths in the room
        std::array<float, NUM_DELAYS> delayTimesSeconds = {
            timeWidth,                              // Direct wall reflection
            timeDepth,                              // Direct wall reflection
            timeHeight,                             // Floor/ceiling reflection
            timeWidth + timeDepth,                  // Corner reflection
            timeWidth + timeHeight,                 // Wall-ceiling
            timeDepth + timeHeight,                 // Wall-ceiling
            (timeWidth + timeDepth) * 0.7f,         // Angled reflection
            (timeWidth + timeDepth + timeHeight) * 0.5f  // Triple bounce
        };

        // ----------------------------------------
        // APPLY WALL COUNT MODIFIER
        // ----------------------------------------
        // More walls = more reflections = denser sound
        // We slightly randomize delays based on wall count
        float wallFactor = 1.0f + (numWalls - 4) * 0.05f;

        // ----------------------------------------
        // APPLY CURVATURE MODIFIER
        // ----------------------------------------
        // Curved walls create more diffuse reflections
        // We add variation to the delay times
        float curveFactor = 1.0f + (wallCurve + ceilCurve) * 0.1f;

        // ----------------------------------------
        // SET DELAY LINE TIMES
        // ----------------------------------------
        // Convert seconds to samples and apply to delay lines
        // Multiply by prime factors to avoid beating patterns
        std::array<float, NUM_DELAYS> primeFactors = {
            1.0f, 1.07f, 1.13f, 1.19f, 1.23f, 1.31f, 1.37f, 1.43f
        };

        for (int i = 0; i < NUM_DELAYS; ++i)
        {
            float delaySeconds = delayTimesSeconds[i] * wallFactor * curveFactor * primeFactors[i];

            // Clamp to reasonable range (1ms to 500ms)
            delaySeconds = std::max(0.001f, std::min(0.5f, delaySeconds));

            // Convert to samples
            float delaySamples = delaySeconds * static_cast<float>(currentSampleRate);
            delayLines[i].setDelay(delaySamples);
        }

        // ----------------------------------------
        // CALCULATE FEEDBACK BASED ON ROOM SIZE
        // ----------------------------------------
        // Larger rooms = longer reverb time = higher feedback
        // Using simplified Sabine equation
        float surfaceArea = 2.0f * (width*depth + width*height + depth*height);
        float rt60Target = 0.161f * roomVolume / (surfaceArea * currentAbsorption + 0.1f);

        // Convert RT60 to feedback coefficient
        // RT60 is time for reverb to decay by 60dB
        // feedback = 10^(-3 * delayTime / RT60)
        float avgDelay = (timeWidth + timeDepth + timeHeight) / 3.0f;
        baseFeedback = std::pow(10.0f, -3.0f * avgDelay / (rt60Target + 0.1f));
        baseFeedback = std::max(0.0f, std::min(0.95f, baseFeedback)); // Clamp for stability

        // Store current absorption for feedback calculation
        updateMaterialFeedback();
    }

    // ============================================
    // SET MATERIAL
    // ============================================
    // Changes the wall material, affecting absorption.
    void setMaterial(int materialIndex)
    {
        const auto& material = MaterialAbsorption::getMaterialData(materialIndex);
        currentAbsorption = material.getAverage();
        highFreqAbsorption = material.getHighFreqAbsorption();
        lowFreqAbsorption = material.getLowFreqAbsorption();

        updateMaterialFeedback();
    }

    // ============================================
    // SET DECAY
    // ============================================
    // Sets the decay time in seconds.
    // Longer decay = higher feedback = longer reverb tail.
    void setDecay(float decaySeconds)
    {
        // Convert decay time to feedback multiplier
        // Using RT60 concept: time for reverb to decay 60dB
        // feedback = 10^(-3 * avgDelay / decayTime)

        // Clamp decay time to reasonable range
        decaySeconds = std::max(0.1f, std::min(10.0f, decaySeconds));

        // Calculate average delay time
        float avgDelay = 0.0f;
        for (int i = 0; i < NUM_DELAYS; ++i)
        {
            avgDelay += delayLines[i].getDelay() / static_cast<float>(currentSampleRate);
        }
        avgDelay /= NUM_DELAYS;

        // Calculate decay multiplier
        // Higher decay time = higher multiplier = longer reverb
        decayMultiplier = std::pow(10.0f, -3.0f * avgDelay / decaySeconds);
        decayMultiplier = std::max(0.0f, std::min(0.999f, decayMultiplier));

        // Update feedback gains with new decay
        updateMaterialFeedback();
    }

    // ============================================
    // PROCESS SAMPLE
    // ============================================
    // Process a single sample through the reverb.
    // Returns the wet (reverb only) output.
    float processSample(float input)
    {
        // ----------------------------------------
        // INPUT DIFFUSION
        // ----------------------------------------
        // Run input through allpass filters to smear it
        // This prevents the reverb from sounding "echoey"
        float diffused = input;
        for (auto& diffuser : inputDiffusers)
        {
            diffused = diffuser.processSample(diffused);
        }

        // ----------------------------------------
        // READ FROM DELAY LINES
        // ----------------------------------------
        // Get the current output from each delay line
        std::array<float, NUM_DELAYS> delayOutputs;
        for (int i = 0; i < NUM_DELAYS; ++i)
        {
            delayOutputs[i] = delayLines[i].popSample();
        }

        // ----------------------------------------
        // HADAMARD MIXING
        // ----------------------------------------
        // Mix all delay outputs together using Hadamard matrix
        // This creates natural energy distribution
        std::array<float, NUM_DELAYS> mixed = hadamardMix(delayOutputs);

        // ----------------------------------------
        // APPLY DAMPING (FREQUENCY-DEPENDENT DECAY)
        // ----------------------------------------
        // Use one-pole lowpass to make highs decay faster
        // This simulates air absorption and material absorption
        for (int i = 0; i < NUM_DELAYS; ++i)
        {
            // One-pole lowpass: y[n] = coef * x[n] + (1-coef) * y[n-1]
            dampingState[i] = dampingCoef * mixed[i] + (1.0f - dampingCoef) * dampingState[i];
            mixed[i] = dampingState[i];
        }

        // ----------------------------------------
        // FEEDBACK INTO DELAY LINES
        // ----------------------------------------
        // Write the mixed, damped signals back into the delays
        // Also add the diffused input
        for (int i = 0; i < NUM_DELAYS; ++i)
        {
            float feedback = mixed[i] * feedbackGains[i];
            delayLines[i].pushSample(diffused + feedback);
        }

        // ----------------------------------------
        // OUTPUT
        // ----------------------------------------
        // Mix all delay outputs for the final reverb signal
        float output = 0.0f;
        for (int i = 0; i < NUM_DELAYS; ++i)
        {
            output += delayOutputs[i];
        }

        // Normalize by number of delays to prevent clipping
        return output / static_cast<float>(NUM_DELAYS);
    }

private:
    // ============================================
    // HADAMARD MIX
    // ============================================
    // Applies an 8x8 Hadamard matrix to mix the delay outputs.
    // The Hadamard matrix is orthogonal, which ensures
    // energy is preserved and distributed evenly.
    //
    // For an 8x8 matrix, we use the recursive construction.
    // The normalization factor is 1/sqrt(8) ≈ 0.354
    std::array<float, NUM_DELAYS> hadamardMix(const std::array<float, NUM_DELAYS>& input)
    {
        std::array<float, NUM_DELAYS> output;

        // Hadamard 8x8 matrix (each row is a pattern of +1 and -1)
        // H8 = [
        //   + + + + + + + +
        //   + - + - + - + -
        //   + + - - + + - -
        //   + - - + + - - +
        //   + + + + - - - -
        //   + - + - - + - +
        //   + + - - - - + +
        //   + - - + - + + -
        // ]

        // Instead of storing the matrix, we compute it efficiently
        // using the recursive property of Hadamard matrices

        constexpr float norm = 0.353553390593f;  // 1/sqrt(8)

        // First, compute pairs
        float a0 = input[0] + input[1];
        float a1 = input[0] - input[1];
        float a2 = input[2] + input[3];
        float a3 = input[2] - input[3];
        float a4 = input[4] + input[5];
        float a5 = input[4] - input[5];
        float a6 = input[6] + input[7];
        float a7 = input[6] - input[7];

        // Second level
        float b0 = a0 + a2;
        float b1 = a1 + a3;
        float b2 = a0 - a2;
        float b3 = a1 - a3;
        float b4 = a4 + a6;
        float b5 = a5 + a7;
        float b6 = a4 - a6;
        float b7 = a5 - a7;

        // Third level (final)
        output[0] = (b0 + b4) * norm;
        output[1] = (b1 + b5) * norm;
        output[2] = (b2 + b6) * norm;
        output[3] = (b3 + b7) * norm;
        output[4] = (b0 - b4) * norm;
        output[5] = (b1 - b5) * norm;
        output[6] = (b2 - b6) * norm;
        output[7] = (b3 - b7) * norm;

        return output;
    }

    // ============================================
    // UPDATE MATERIAL FEEDBACK
    // ============================================
    // Recalculates feedback gains based on material absorption and decay
    void updateMaterialFeedback()
    {
        // Calculate damping filter coefficient from high frequency absorption
        dampingCoef = MaterialAbsorption::absorptionToFilterCoef(highFreqAbsorption);

        // Calculate feedback gains for each delay line
        // Combines material absorption with decay multiplier
        // Slight variation based on position creates more natural decay
        for (int i = 0; i < NUM_DELAYS; ++i)
        {
            float variation = 1.0f - (i * 0.02f);  // Slightly different for each line
            float materialFeedback = MaterialAbsorption::absorptionToFeedback(baseFeedback, currentAbsorption);
            // Combine material feedback with decay multiplier
            feedbackGains[i] = materialFeedback * decayMultiplier * variation;
            // Clamp for stability
            feedbackGains[i] = std::min(0.995f, feedbackGains[i]);
        }
    }

    // ============================================
    // MEMBER VARIABLES
    // ============================================

    // Sample rate (needed for time calculations)
    double currentSampleRate = 44100.0;

    // The 8 delay lines that form the core of the FDN
    std::array<DelayLine, NUM_DELAYS> delayLines;

    // Input diffusion allpass filters
    std::array<AllpassFilter, 4> inputDiffusers;

    // Damping filter states (one-pole lowpass)
    std::array<float, NUM_DELAYS> dampingState = {};

    // Feedback parameters
    float baseFeedback = 0.7f;
    float decayMultiplier = 0.85f;  // Controlled by decay parameter
    std::array<float, NUM_DELAYS> feedbackGains = {};

    // Material absorption values
    float currentAbsorption = 0.1f;
    float highFreqAbsorption = 0.1f;
    float lowFreqAbsorption = 0.1f;

    // Damping filter coefficient (lower = more damping)
    float dampingCoef = 0.9f;
};
