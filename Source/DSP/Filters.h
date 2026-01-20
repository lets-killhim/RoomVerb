/*
  ============================================
  EQ FILTERS
  ============================================
  This file contains the high cut (lowpass) and low cut (highpass) filters.

  WHAT THEY DO:
  - High Cut: Removes frequencies ABOVE the cutoff (like rolling off treble)
  - Low Cut: Removes frequencies BELOW the cutoff (like rolling off bass)

  WHY USE THEM ON REVERB?
  As an audio engineer, you know:
  - High cut makes reverb warmer, less harsh (like a room with carpet/curtains)
  - Low cut removes mud and rumble from the reverb tail

  TECHNICAL DETAILS:
  We use biquad filters (2nd order IIR) which give 12dB/octave slopes.
  This is gentle enough to sound natural but effective for shaping tone.

  The filters are implemented using the standard biquad formula:
    y[n] = b0*x[n] + b1*x[n-1] + b2*x[n-2] - a1*y[n-1] - a2*y[n-2]

  where the coefficients (b0, b1, b2, a1, a2) determine the filter type and frequency.
*/

#pragma once

#include <cmath>
#include <algorithm>

// ============================================
// BIQUAD FILTER BASE CLASS
// ============================================
// A biquad filter is a common building block for audio EQ.
// It has 5 coefficients that determine its behavior.

class BiquadFilter
{
public:
    BiquadFilter() = default;

    // ============================================
    // SET COEFFICIENTS
    // ============================================
    // Set the filter coefficients directly.
    // The formula is: y = b0*x + b1*x1 + b2*x2 - a1*y1 - a2*y2
    void setCoefficients(float b0, float b1, float b2, float a1, float a2)
    {
        this->b0 = b0;
        this->b1 = b1;
        this->b2 = b2;
        this->a1 = a1;
        this->a2 = a2;
    }

    // ============================================
    // CLEAR
    // ============================================
    // Reset filter state (used when parameters change dramatically)
    void clear()
    {
        x1 = x2 = y1 = y2 = 0.0f;
    }

    // ============================================
    // PROCESS SAMPLE
    // ============================================
    // Process one sample through the filter.
    float processSample(float input)
    {
        // The biquad difference equation
        float output = b0 * input + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;

        // Prevent denormals (tiny numbers that slow down CPU)
        if (std::abs(output) < 1e-15f)
            output = 0.0f;

        // Update delay states
        x2 = x1;
        x1 = input;
        y2 = y1;
        y1 = output;

        return output;
    }

protected:
    // Filter coefficients
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
    float a1 = 0.0f, a2 = 0.0f;

    // Delay line states (previous samples)
    float x1 = 0.0f, x2 = 0.0f;  // Input history
    float y1 = 0.0f, y2 = 0.0f;  // Output history
};

// ============================================
// HIGH CUT FILTER (LOWPASS)
// ============================================
// Removes frequencies above the cutoff frequency.
// A "high cut" means we're cutting the highs, letting lows pass through.

class HighCutFilter : public BiquadFilter
{
public:
    HighCutFilter() = default;

    // ============================================
    // PREPARE
    // ============================================
    // Initialize the filter with sample rate.
    void prepare(double sampleRate)
    {
        this->sampleRate = sampleRate;
        clear();
    }

    // ============================================
    // SET CUTOFF
    // ============================================
    // Set the cutoff frequency in Hz.
    // Frequencies above this will be attenuated.
    void setCutoff(float frequency)
    {
        // Clamp to valid range (above 10Hz, below Nyquist)
        float nyquist = static_cast<float>(sampleRate) * 0.5f;
        frequency = std::max(10.0f, std::min(frequency, nyquist * 0.9f));

        // If frequency hasn't changed much, skip recalculation
        if (std::abs(frequency - currentFrequency) < 1.0f)
            return;

        currentFrequency = frequency;

        // ----------------------------------------
        // CALCULATE FILTER COEFFICIENTS
        // ----------------------------------------
        // Using the RBJ Audio EQ Cookbook formulas
        // These are industry-standard formulas for biquad filters.

        // Angular frequency (radians per sample)
        float omega = 2.0f * 3.14159265359f * frequency / static_cast<float>(sampleRate);

        // Sin and cos of omega (used in coefficient calculation)
        float sinOmega = std::sin(omega);
        float cosOmega = std::cos(omega);

        // Q factor (determines resonance at cutoff)
        // 0.707 gives a Butterworth response (maximally flat passband)
        float Q = 0.707f;

        // Alpha (used in coefficient calculation)
        float alpha = sinOmega / (2.0f * Q);

        // Coefficient calculation for lowpass
        float a0 = 1.0f + alpha;
        float b0 = (1.0f - cosOmega) / 2.0f / a0;
        float b1 = (1.0f - cosOmega) / a0;
        float b2 = (1.0f - cosOmega) / 2.0f / a0;
        float a1 = (-2.0f * cosOmega) / a0;
        float a2 = (1.0f - alpha) / a0;

        setCoefficients(b0, b1, b2, a1, a2);
    }

private:
    double sampleRate = 44100.0;
    float currentFrequency = 20000.0f;
};

// ============================================
// LOW CUT FILTER (HIGHPASS)
// ============================================
// Removes frequencies below the cutoff frequency.
// A "low cut" means we're cutting the lows, letting highs pass through.

class LowCutFilter : public BiquadFilter
{
public:
    LowCutFilter() = default;

    // ============================================
    // PREPARE
    // ============================================
    // Initialize the filter with sample rate.
    void prepare(double sampleRate)
    {
        this->sampleRate = sampleRate;
        clear();
    }

    // ============================================
    // SET CUTOFF
    // ============================================
    // Set the cutoff frequency in Hz.
    // Frequencies below this will be attenuated.
    void setCutoff(float frequency)
    {
        // Clamp to valid range
        float nyquist = static_cast<float>(sampleRate) * 0.5f;
        frequency = std::max(10.0f, std::min(frequency, nyquist * 0.9f));

        // If frequency hasn't changed much, skip recalculation
        if (std::abs(frequency - currentFrequency) < 1.0f)
            return;

        currentFrequency = frequency;

        // ----------------------------------------
        // CALCULATE FILTER COEFFICIENTS
        // ----------------------------------------
        // Using RBJ Audio EQ Cookbook formulas for highpass

        float omega = 2.0f * 3.14159265359f * frequency / static_cast<float>(sampleRate);
        float sinOmega = std::sin(omega);
        float cosOmega = std::cos(omega);
        float Q = 0.707f;  // Butterworth
        float alpha = sinOmega / (2.0f * Q);

        // Coefficient calculation for highpass
        float a0 = 1.0f + alpha;
        float b0 = (1.0f + cosOmega) / 2.0f / a0;
        float b1 = -(1.0f + cosOmega) / a0;
        float b2 = (1.0f + cosOmega) / 2.0f / a0;
        float a1 = (-2.0f * cosOmega) / a0;
        float a2 = (1.0f - alpha) / a0;

        setCoefficients(b0, b1, b2, a1, a2);
    }

private:
    double sampleRate = 44100.0;
    float currentFrequency = 20.0f;
};

// ============================================
// SOFT CLIPPER
// ============================================
// Prevents harsh digital clipping by gently rounding off peaks.
// This is like a very gentle limiter that adds pleasant saturation.
//
// HOW IT WORKS:
// We use the tanh (hyperbolic tangent) function which:
// - Passes small signals unchanged
// - Gradually compresses larger signals
// - Asymptotes at +1/-1 (never clips harshly)
//
// As an audio engineer, think of it like tube saturation -
// it rounds off transients instead of hard clipping them.

namespace SoftClipper
{
    // ============================================
    // PROCESS SAMPLE
    // ============================================
    // Apply soft clipping to a sample.
    // drive: How much to push into saturation (1.0 = gentle, 2.0 = noticeable)
    inline float processSample(float input, float drive = 1.0f)
    {
        // Apply drive (push the signal harder into the clipper)
        float driven = input * drive;

        // Apply tanh soft clipping
        float clipped = std::tanh(driven);

        // Compensate for drive (maintain similar output level)
        return clipped / drive;
    }

    // ============================================
    // PROCESS SAMPLE WITH THRESHOLD
    // ============================================
    // Only apply soft clipping above a threshold.
    // This preserves dynamics for quiet signals.
    inline float processSampleWithThreshold(float input, float threshold = 0.8f)
    {
        float absInput = std::abs(input);

        // Below threshold: pass through unchanged
        if (absInput < threshold)
            return input;

        // Above threshold: apply soft clipping
        float sign = (input >= 0.0f) ? 1.0f : -1.0f;
        float excess = absInput - threshold;
        float softened = threshold + std::tanh(excess * 3.0f) * (1.0f - threshold);

        return sign * softened;
    }
}
