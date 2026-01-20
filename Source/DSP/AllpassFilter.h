/*
  ============================================
  ALLPASS FILTER
  ============================================
  An allpass filter lets all frequencies through at equal volume,
  but it shifts the PHASE of different frequencies differently.

  WHY USE IT IN REVERB?
  Phase shifts smear the audio in time, creating "diffusion".
  This makes the reverb sound smooth and natural rather than
  like distinct echoes. Multiple allpass filters in series
  create increasingly dense, washy reverb.

  TECHNICAL DETAILS:
  An allpass is a delay line with feedback and feedforward.
  The formula is:
    output = -g*input + delayed + g*delayed_output
  where g is the coefficient (controls amount of diffusion)

  Think of it like stirring paint - each stir (allpass) blends
  the colors (frequencies) more thoroughly.
*/

#pragma once

#include <vector>
#include <cmath>

class AllpassFilter
{
public:
    AllpassFilter() = default;

    // ============================================
    // PREPARE
    // ============================================
    // Initialize the allpass with a delay time and coefficient.
    // delayInSamples: How long the internal delay is
    // coefficient: Amount of feedback/feedforward (typically 0.5-0.7)
    void prepare(int delayInSamples, float coefficient = 0.5f)
    {
        // Store the coefficient
        g = coefficient;

        // Create the delay buffer
        bufferSize = delayInSamples;
        buffer.resize(bufferSize, 0.0f);
        writeIndex = 0;
    }

    // ============================================
    // CLEAR
    // ============================================
    // Reset the filter to silence
    void clear()
    {
        std::fill(buffer.begin(), buffer.end(), 0.0f);
    }

    // ============================================
    // SET COEFFICIENT
    // ============================================
    // Change the diffusion amount
    // Higher values = more diffusion but can become unstable above 0.7
    void setCoefficient(float coefficient)
    {
        g = std::max(-0.7f, std::min(0.7f, coefficient));
    }

    // ============================================
    // PROCESS SAMPLE
    // ============================================
    // Process one sample through the allpass filter.
    //
    // The allpass structure:
    //   input --+--> [delay] --> + --> output
    //           |                ^
    //           |    -g          |  +g
    //           v                |
    //           +----------------+
    //
    float processSample(float input)
    {
        // Read the delayed sample
        float delayed = buffer[writeIndex];

        // Calculate output using allpass formula
        // output = delayed + g * (input - output_feedback)
        // Rearranged: output = delayed - g*input + g*delayed (approximately)
        float output = delayed - g * input;

        // Write new value: input + feedback from delayed
        buffer[writeIndex] = input + g * delayed;

        // Move write position
        writeIndex = (writeIndex + 1) % bufferSize;

        return output;
    }

private:
    std::vector<float> buffer;  // Delay buffer
    int bufferSize = 1;         // Size of delay
    int writeIndex = 0;         // Write position
    float g = 0.5f;             // Allpass coefficient
};
