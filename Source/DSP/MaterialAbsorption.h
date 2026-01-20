/*
  ============================================
  MATERIAL ABSORPTION
  ============================================
  This file contains acoustic absorption data for different materials.

  WHAT IS ABSORPTION?
  When sound hits a surface, some energy is absorbed (turned to heat)
  and some is reflected back. The absorption coefficient tells us
  what fraction is absorbed:
  - 0.0 = perfect reflection (100% bounces back)
  - 1.0 = perfect absorption (100% absorbed, no reflection)

  FREQUENCY DEPENDENCE:
  Real materials absorb different frequencies differently.
  - Soft materials (foam, carpet) absorb more highs than lows
  - Hard materials (metal, glass) reflect most frequencies
  - Wood is somewhere in between

  These values come from acoustic engineering reference data
  (Architectural Acoustics by Marshall Long, and similar sources).
  They represent typical values at standard frequencies.

  HOW WE USE THIS:
  We apply frequency-dependent filtering to the reverb feedback.
  This makes the reverb decay faster at frequencies that are
  absorbed more - just like a real room.
*/

#pragma once

#include <array>

// ============================================
// ABSORPTION DATA STRUCTURE
// ============================================
// Stores absorption coefficients at 6 standard frequencies
struct MaterialAbsorptionData
{
    float at125Hz;   // Low bass
    float at250Hz;   // Upper bass
    float at500Hz;   // Low mids
    float at1000Hz;  // Mids (reference frequency)
    float at2000Hz;  // Upper mids
    float at4000Hz;  // Highs

    // ============================================
    // GET AVERAGE ABSORPTION
    // ============================================
    // Returns a weighted average for simple calculations.
    // Weighted towards mid frequencies which are most important perceptually.
    float getAverage() const
    {
        // Weights: bass is less important, mids most important
        return (at125Hz * 0.1f +
                at250Hz * 0.15f +
                at500Hz * 0.2f +
                at1000Hz * 0.25f +
                at2000Hz * 0.2f +
                at4000Hz * 0.1f);
    }

    // ============================================
    // GET HIGH FREQUENCY ABSORPTION
    // ============================================
    // Returns absorption for high frequencies (affects reverb brightness)
    float getHighFreqAbsorption() const
    {
        return (at2000Hz + at4000Hz) / 2.0f;
    }

    // ============================================
    // GET LOW FREQUENCY ABSORPTION
    // ============================================
    // Returns absorption for low frequencies (affects reverb warmth)
    float getLowFreqAbsorption() const
    {
        return (at125Hz + at250Hz) / 2.0f;
    }
};

// ============================================
// MATERIAL ENUM
// ============================================
// Matches the parameter choices in PluginProcessor
enum class WallMaterial
{
    Wood = 0,
    Metal = 1,
    Foam = 2,
    Glass = 3
};

// ============================================
// ABSORPTION DATABASE
// ============================================
// Contains accurate absorption coefficients for each material.
// These values are from acoustic engineering literature.

namespace MaterialAbsorption
{
    // ----------------------------------------
    // WOOD (Pine/Oak panels, typical hardwood)
    // ----------------------------------------
    // Wood has moderate absorption, more at low frequencies
    // due to panel vibration. Creates warm, natural reverb.
    // Source: Architectural Acoustics reference tables
    constexpr MaterialAbsorptionData Wood = {
        0.15f,  // 125 Hz - some absorption from panel resonance
        0.11f,  // 250 Hz
        0.10f,  // 500 Hz
        0.07f,  // 1000 Hz - reflective in mids
        0.06f,  // 2000 Hz
        0.07f   // 4000 Hz
    };

    // ----------------------------------------
    // METAL (Steel, aluminum panels)
    // ----------------------------------------
    // Metal is highly reflective across all frequencies.
    // Creates bright, long reverb with lots of high frequencies.
    // Think of a metal warehouse or shipping container.
    constexpr MaterialAbsorptionData Metal = {
        0.04f,  // 125 Hz - very reflective
        0.04f,  // 250 Hz
        0.03f,  // 500 Hz
        0.03f,  // 1000 Hz
        0.03f,  // 2000 Hz
        0.02f   // 4000 Hz - extremely reflective at highs
    };

    // ----------------------------------------
    // ACOUSTIC FOAM (Studio treatment foam)
    // ----------------------------------------
    // Foam absorbs heavily, especially at high frequencies.
    // Creates dead, dry reverb. Good for vocal booths.
    // Note: Less effective at very low frequencies.
    constexpr MaterialAbsorptionData Foam = {
        0.22f,  // 125 Hz - moderate at lows (foam isn't great at bass)
        0.55f,  // 250 Hz - starting to absorb
        0.80f,  // 500 Hz - highly absorptive
        0.92f,  // 1000 Hz - very absorptive
        0.97f,  // 2000 Hz - almost total absorption
        0.99f   // 4000 Hz - nearly 100% absorption
    };

    // ----------------------------------------
    // GLASS (Windows, large glass panels)
    // ----------------------------------------
    // Glass is interesting - it absorbs low frequencies
    // (panel vibration) but reflects high frequencies.
    // Creates bright reverb with less low-end buildup.
    constexpr MaterialAbsorptionData Glass = {
        0.35f,  // 125 Hz - absorbs bass via panel resonance
        0.25f,  // 250 Hz
        0.18f,  // 500 Hz
        0.12f,  // 1000 Hz - becoming reflective
        0.07f,  // 2000 Hz - reflective
        0.04f   // 4000 Hz - very reflective at highs
    };

    // ============================================
    // GET MATERIAL DATA
    // ============================================
    // Returns the absorption data for a given material
    inline const MaterialAbsorptionData& getMaterialData(WallMaterial material)
    {
        switch (material)
        {
            case WallMaterial::Metal: return Metal;
            case WallMaterial::Foam:  return Foam;
            case WallMaterial::Glass: return Glass;
            case WallMaterial::Wood:
            default:                  return Wood;
        }
    }

    inline const MaterialAbsorptionData& getMaterialData(int materialIndex)
    {
        return getMaterialData(static_cast<WallMaterial>(materialIndex));
    }

    // ============================================
    // CALCULATE FEEDBACK COEFFICIENT
    // ============================================
    // Converts absorption to feedback gain for reverb.
    // Higher absorption = lower feedback = faster decay.
    //
    // baseFeedback: The base feedback amount (typically 0.5-0.9)
    // absorption: The material's absorption coefficient
    //
    // Returns: feedback value to use in delay line
    inline float absorptionToFeedback(float baseFeedback, float absorption)
    {
        // feedback = baseFeedback * (1 - absorption)
        // If absorption is 0.9 (foam), feedback is heavily reduced
        // If absorption is 0.03 (metal), feedback stays high
        return baseFeedback * (1.0f - absorption * 0.5f);
    }

    // ============================================
    // CALCULATE FILTER COEFFICIENT
    // ============================================
    // Converts high-frequency absorption to a lowpass filter coefficient.
    // This makes high frequencies decay faster for absorbent materials.
    //
    // highFreqAbsorption: Absorption at high frequencies (e.g., 4kHz value)
    //
    // Returns: coefficient for a one-pole lowpass (0-1, lower = darker)
    inline float absorptionToFilterCoef(float highFreqAbsorption)
    {
        // More absorption = lower coefficient = more filtering
        // Scale so foam (0.99) gives ~0.3, metal (0.02) gives ~0.98
        return 1.0f - (highFreqAbsorption * 0.7f);
    }
}
