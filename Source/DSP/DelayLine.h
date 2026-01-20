/*
  ============================================
  DELAY LINE
  ============================================
  A delay line is a fundamental building block in digital audio.
  It stores audio samples and plays them back after a specified delay.

  Think of it like an echo - sound goes in, gets stored, then comes
  out later. Multiple delay lines with different times create reverb.

  HOW IT WORKS:
  We use a "circular buffer" - imagine a circular track where:
  - We write new samples at one position (write head)
  - We read old samples from another position (read head)
  - The distance between them determines the delay time

  Example with 5-sample delay:
  Buffer: [0][1][2][3][4][5][6][7]...
           ^write              ^read
  The read head is 5 positions behind the write head.
*/

#pragma once

#include <vector>
#include <cmath>

class DelayLine
{
public:
    // ============================================
    // CONSTRUCTOR
    // ============================================
    DelayLine() = default;

    // ============================================
    // PREPARE
    // ============================================
    // Call this before using the delay line.
    // maxDelayInSamples: Maximum delay time we'll ever need
    //
    // We allocate the buffer here (not in constructor) because
    // we don't know the sample rate until prepareToPlay is called.
    void prepare(int maxDelayInSamples)
    {
        // Add extra samples for interpolation safety
        bufferSize = maxDelayInSamples + 4;

        // Create the buffer filled with zeros (silence)
        buffer.resize(bufferSize, 0.0f);

        // Reset the write position
        writeIndex = 0;
    }

    // ============================================
    // CLEAR
    // ============================================
    // Fills the buffer with zeros (silence).
    // Call this when changing delay time dramatically to avoid glitches.
    void clear()
    {
        std::fill(buffer.begin(), buffer.end(), 0.0f);
    }

    // ============================================
    // SET DELAY
    // ============================================
    // Sets the delay time in samples.
    // Can be fractional for smooth delay changes.
    void setDelay(float delayInSamples)
    {
        // Clamp to valid range
        currentDelay = std::max(0.0f, std::min(delayInSamples, static_cast<float>(bufferSize - 2)));
    }

    // ============================================
    // GET DELAY
    // ============================================
    // Returns the current delay time in samples.
    float getDelay() const
    {
        return currentDelay;
    }

    // ============================================
    // PUSH SAMPLE
    // ============================================
    // Writes a new sample into the delay line.
    // Call this once per sample before reading.
    void pushSample(float sample)
    {
        // Write the sample at the current position
        buffer[writeIndex] = sample;

        // Move write position forward, wrapping around if needed
        // The modulo (%) operation makes it circular
        writeIndex = (writeIndex + 1) % bufferSize;
    }

    // ============================================
    // POP SAMPLE
    // ============================================
    // Reads a delayed sample from the buffer.
    // Uses linear interpolation for sub-sample accuracy.
    //
    // WHY INTERPOLATION?
    // If we want a 10.5 sample delay, we can't just read position 10.
    // We need to blend between samples 10 and 11 to get the "half" sample.
    // This allows smooth delay time changes without stepping artifacts.
    float popSample()
    {
        // Calculate the read position
        // We go backwards from the write position by the delay amount
        float readPos = static_cast<float>(writeIndex) - currentDelay;

        // Handle wrap-around for negative positions
        if (readPos < 0.0f)
            readPos += static_cast<float>(bufferSize);

        // Split into integer and fractional parts for interpolation
        int index0 = static_cast<int>(readPos);
        int index1 = (index0 + 1) % bufferSize;
        float frac = readPos - static_cast<float>(index0);

        // Linear interpolation between two samples
        // result = sample0 * (1-frac) + sample1 * frac
        return buffer[index0] * (1.0f - frac) + buffer[index1] * frac;
    }

    // ============================================
    // PROCESS SAMPLE
    // ============================================
    // Convenience method: push input, return delayed output
    float processSample(float inputSample)
    {
        pushSample(inputSample);
        return popSample();
    }

private:
    std::vector<float> buffer;  // The circular buffer storing samples
    int bufferSize = 0;         // Size of the buffer
    int writeIndex = 0;         // Current write position
    float currentDelay = 0.0f;  // Delay time in samples (can be fractional)
};
