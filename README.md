# RoomVerb

A physically-modeled room reverb audio plugin for FL Studio, Ableton Live, and other DAWs.

## Features

- **Room Simulation**: Configure virtual room dimensions (width, depth, height)
- **Wall Configuration**: Set number of walls (4-8) and wall/ceiling curvature
- **Material Selection**: Choose from Wood, Metal, Foam, or Glass - each with accurate acoustic absorption characteristics
- **Gain Staging**: Pre and post amplification controls
- **EQ Section**: High and low cut filters to shape the reverb tone
- **100% Wet Output**: Designed for use on a send/return bus

## Supported Formats

- **VST3**: Works with FL Studio, Ableton Live, Cubase, Studio One, and most modern DAWs
- **AU (Audio Unit)**: Works with Logic Pro, GarageBand, and other Apple DAWs

## System Requirements

- macOS 10.13 (High Sierra) or later
- 64-bit DAW
- Apple Silicon (M1/M2/M3) or Intel processor

## Installation

### Download & Install

1. Download the latest release from the [Releases page](../../releases)
2. Extract the zip file
3. Copy the plugin files to the appropriate location:

**For VST3:**
```
~/Library/Audio/Plug-Ins/VST3/
```

**For AU:**
```
~/Library/Audio/Plug-Ins/Components/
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

## Building from Source

### Prerequisites

- macOS with Xcode Command Line Tools
- CMake 3.22 or later
- JUCE framework (cloned to ~/JUCE)

### Build Steps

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

The built plugins will be in:
- `build/RoomVerb_artefacts/Release/VST3/RoomVerb.vst3`
- `build/RoomVerb_artefacts/Release/AU/RoomVerb.component`

## Parameters

| Parameter | Range | Default | Description |
|-----------|-------|---------|-------------|
| Preamp | 0.0 - 2.0 | 1.0 | Input gain before reverb |
| Room Width | 1 - 50 m | 10 m | Room width in meters |
| Room Depth | 1 - 50 m | 10 m | Room depth in meters |
| Room Height | 1 - 20 m | 3 m | Room height in meters |
| Num Walls | 4 - 8 | 4 | Number of walls (affects reflection density) |
| Wall Curvature | 0.0 - 1.0 | 0.0 | Wall curvature (0=flat, 1=fully curved) |
| Ceiling Curvature | 0.0 - 1.0 | 0.0 | Ceiling curvature |
| Wall Material | Wood/Metal/Foam/Glass | Wood | Surface material (affects absorption) |
| Post Amp | 0.0 - 2.0 | 1.0 | Output gain after reverb |
| High Cut | 1k - 20k Hz | 20k Hz | Lowpass filter frequency |
| Low Cut | 20 - 1000 Hz | 20 Hz | Highpass filter frequency |

## License

MIT License - feel free to use and modify.

## Credits

Built with [JUCE](https://juce.com/) framework.
