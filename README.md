# RoomVerb

A physically-modeled room reverb audio plugin with an interactive 3D room visualizer and terminal-style UI.

## Features

- **3D Room Visualization**: Interactive wireframe view of your virtual room - drag to rotate
- **Room Simulation**: Configure virtual room dimensions (width, depth, height)
- **Wall Configuration**: Set number of walls (4-8) with adjustable wall and ceiling curvature
- **Curve Shapes**: 8 different curvature algorithms (Sine, Gaussian, Sawtooth, Wave, Catenary, Hyperbolic, Steps, Dome)
- **Curve Skew**: Asymmetric room shapes by shifting the curvature midpoint
- **Material Selection**: Choose from Wood, Metal, Foam, or Glass - each with accurate acoustic absorption
- **Decay Control**: Adjust reverb tail length (0.1 - 10 seconds)
- **Dry/Wet Mix**: Blend between dry and wet signal (0-100%)
- **Gain Staging**: Pre and post amplification controls
- **EQ Section**: High and low cut filters to shape the reverb tone
- **Terminal/TUI Style UI**: Retro terminal aesthetic with animated borders

## Supported Formats

- **VST3**: Works with FL Studio, Ableton Live, Cubase, Studio One, Reaper, and most modern DAWs (Windows & macOS)
- **AU (Audio Unit)**: Works with Logic Pro, GarageBand, and other Apple DAWs (macOS only)

## System Requirements

### macOS
- macOS 10.13 (High Sierra) or later
- 64-bit DAW
- Apple Silicon (M1/M2/M3) or Intel processor

### Windows
- Windows 10 or later
- 64-bit DAW
- x64 processor

## Installation

### Download & Install

1. Download the latest release from the [Releases page](../../releases)
2. Extract the zip file
3. Copy the plugin files to the appropriate location:

**macOS VST3:**
```
/Library/Audio/Plug-Ins/VST3/
```
or for user-only:
```
~/Library/Audio/Plug-Ins/VST3/
```

**macOS AU:**
```
/Library/Audio/Plug-Ins/Components/
```
or for user-only:
```
~/Library/Audio/Plug-Ins/Components/
```

**Windows VST3:**
```
C:\Program Files\Common Files\VST3\
```

### DAW Setup

**FL Studio:**
1. Open FL Studio
2. Go to Options → Manage Plugins
3. Click "Start scan" to find the new plugin
4. RoomVerb will appear under Effects

**Ableton Live:**
1. Open Ableton Live
2. Go to Preferences → Plug-ins
3. Click "Rescan" for VST3 or AU
4. RoomVerb will appear in the plugin browser

**Reaper:**
1. Open Reaper
2. Go to Options → Preferences → Plug-ins → VST
3. Click "Re-scan"
4. RoomVerb will appear in the FX browser

## Building from Source

### Prerequisites

**macOS:**
- Xcode Command Line Tools (`xcode-select --install`)
- CMake 3.22 or later (`brew install cmake`)
- JUCE framework

**Windows:**
- Visual Studio 2019 or later (with C++ desktop development workload)
- CMake 3.22 or later
- JUCE framework

### Install JUCE

Clone JUCE to the default location:

**macOS/Linux:**
```bash
git clone https://github.com/juce-framework/JUCE.git ~/JUCE
```

**Windows:**
```cmd
git clone https://github.com/juce-framework/JUCE.git C:\JUCE
```

Or set the `JUCE_PATH` environment variable to your custom JUCE location.

### Build Steps

**macOS/Linux:**
```bash
# Clone the repository
git clone https://github.com/yourusername/RoomVerb.git
cd RoomVerb

# Create build directory
mkdir build
cd build

# Configure with CMake
cmake ..

# Build the plugin
cmake --build . --config Release
```

**Windows (Command Prompt):**
```cmd
# Clone the repository
git clone https://github.com/yourusername/RoomVerb.git
cd RoomVerb

# Create build directory
mkdir build
cd build

# Configure with CMake (generates Visual Studio solution)
cmake ..

# Build the plugin
cmake --build . --config Release
```

**Windows (PowerShell):**
```powershell
git clone https://github.com/yourusername/RoomVerb.git
cd RoomVerb
mkdir build
cd build
cmake ..
cmake --build . --config Release
```

### Build Output

**macOS:**
- `build/RoomVerb_artefacts/Release/VST3/RoomVerb.vst3`
- `build/RoomVerb_artefacts/Release/AU/RoomVerb.component`

**Windows:**
- `build\RoomVerb_artefacts\Release\VST3\RoomVerb.vst3`

## Parameters

| Parameter | Range | Default | Description |
|-----------|-------|---------|-------------|
| Preamp | 0.0 - 2.0 | 1.0 | Input gain before reverb |
| Room Width | 1 - 50 m | 10 m | Room width in meters |
| Room Depth | 1 - 50 m | 10 m | Room depth in meters |
| Room Height | 1 - 20 m | 3 m | Room height in meters |
| Walls | 4 - 8 | 4 | Number of walls (affects reflection density) |
| Wall Curve | 0.0 - 1.0 | 0.0 | Wall curvature (0=flat, 1=fully curved) |
| Ceil Curve | 0.0 - 1.0 | 0.0 | Ceiling curvature |
| Skew | -1.0 - 1.0 | 0.0 | Asymmetric curve position |
| Material | Wood/Metal/Foam/Glass | Wood | Surface material (affects absorption) |
| Shape | Sine/Gaussian/Sawtooth/Wave/Catenary/Hyperbolic/Steps/Dome | Sine | Curvature algorithm |
| Decay | 0.1 - 10.0 s | 2.0 s | Reverb tail length |
| Dry/Wet | 0 - 100% | 50% | Mix between dry and wet signal |
| Output | 0.0 - 2.0 | 1.0 | Output gain after reverb |
| High Cut | 1k - 20k Hz | 20k Hz | Lowpass filter frequency |
| Low Cut | 20 - 1000 Hz | 20 Hz | Highpass filter frequency |

## Troubleshooting

### Plugin not showing up in DAW
- Make sure the plugin is in the correct directory
- Rescan plugins in your DAW
- On macOS, you may need to allow the plugin in System Preferences → Security & Privacy

### Build errors
- Make sure JUCE is installed in the correct location (`~/JUCE` on Mac, `C:\JUCE` on Windows)
- Or set `JUCE_PATH` environment variable: `cmake -DJUCE_PATH=/path/to/JUCE ..`
- Make sure you have CMake 3.22+ installed

### Windows: "cmake is not recognized"
- Install CMake from https://cmake.org/download/
- Make sure to check "Add CMake to PATH" during installation

## License

MIT License - feel free to use and modify.

## Credits

Built with [JUCE](https://juce.com/) framework.
