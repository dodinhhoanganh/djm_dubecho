# DJM Dub Echo

A professional-grade **Dub Echo** audio plugin inspired by the Pioneer DJM mixer's Sound Color FX. Built with [JUCE 8](https://juce.com/) and available as **VST**, **VST3**, and **Standalone** formats.

## Features

- **Dual Delay Line Architecture** — Based on the Eventide TimeFactor algorithm. Two independent delay buffers with equal-power crossfading ensure **zero pitch warping** during real-time knob sweeps.
- **Bipolar Color Knob (CFX)** — Controls delay time (100–150 ms) and frequency coloring direction:
  - **CW (Right):** Band-pass filter at 1000–7500 Hz for bright, cutting echoes.
  - **CCW (Left):** Band-pass filter at 200–3000 Hz for warm, deep echoes.
  - **Center (12 o'clock):** Bypass — no new input is sent, existing feedback tail continues naturally.
- **Parameter Knob** — Controls feedback amount (0–99%), always active for continuous echo tails.
- **Cytomic TPT State Variable Filters** — High-quality, stable SVF filters for frequency shaping.
- **Analog Warmth** — `tanh` soft saturation in the feedback loop plus an 8 kHz warmth filter to simulate hardware high-end roll-off.
- **Transient Ducking** — Fast attack (~1 ms) / moderate release (~80 ms) envelope keeps the echo from masking the dry signal.
- **Pioneer DJM UI** — Custom LookAndFeel with metallic gradient knobs, bipolar cyan/red indicators, and LED echo activity animation.

## Prerequisites

| Tool | Version |
|------|---------|
| **CMake** | 3.22 or later |
| **C++ Compiler** | C++20 support required |
| **Git** | Any recent version |

JUCE 8.0.4 is fetched automatically via CMake `FetchContent` — no manual download needed.

### Platform-Specific Requirements

| Platform | Compiler / Toolchain |
|----------|---------------------|
| **Windows** | Visual Studio 2022 (MSVC v143) or later |
| **macOS** | Xcode 14+ with Apple Clang |
| **Linux** | GCC 12+ or Clang 15+, plus JUCE system dependencies (see below) |

#### Linux System Dependencies

JUCE requires several system libraries on Linux. Install them before building:

```bash
# Debian / Ubuntu
sudo apt update
sudo apt install -y \
  libasound2-dev libjack-jackd2-dev \
  libfreetype6-dev libx11-dev libxcomposite-dev \
  libxcursor-dev libxext-dev libxfixes-dev \
  libxinerama-dev libxrandr-dev libxrender-dev \
  libwebkit2gtk-4.0-dev libcurl4-openssl-dev \
  libgl1-mesa-dev

# Fedora
sudo dnf install -y \
  alsa-lib-devel jack-audio-connection-kit-devel \
  freetype-devel libX11-devel libXcomposite-devel \
  libXcursor-devel libXext-devel libXfixes-devel \
  libXinerama-devel libXrandr-devel libXrender-devel \
  webkit2gtk3-devel libcurl-devel mesa-libGL-devel

# Arch Linux
sudo pacman -S --needed \
  alsa-lib jack2 freetype2 libx11 libxcomposite \
  libxcursor libxext libxfixes libxinerama libxrandr \
  libxrender webkit2gtk curl mesa
```

## Building

### Windows

```powershell
# Clone the repository
git clone https://github.com/dodinhhoanganh/djm_dubecho.git
cd djm_dubecho

# Configure (Visual Studio generator)
cmake -B build -G "Visual Studio 17 2022" -A x64

# Build (Release)
cmake --build build --config Release
```

The built plugin binaries will be located in:
```
build/DubEcho_artefacts/Release/
├── VST/        # DJM Dub Echo.dll
├── VST3/       # DJM Dub Echo.vst3
└── Standalone/ # DJM Dub Echo.exe
```

### macOS

```bash
# Clone the repository
git clone https://github.com/dodinhhoanganh/djm_dubecho.git
cd djm_dubecho

# Configure (Xcode generator)
cmake -B build -G Xcode

# Build (Release)
cmake --build build --config Release
```

The built plugin binaries will be located in:
```
build/DubEcho_artefacts/Release/
├── VST/        # DJM Dub Echo.dylib
├── VST3/       # DJM Dub Echo.vst3
└── Standalone/ # DJM Dub Echo.app
```

### Linux

```bash
# Clone the repository
git clone https://github.com/dodinhhoanganh/djm_dubecho.git
cd djm_dubecho

# Configure (Unix Makefiles or Ninja)
cmake -B build -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build build -j$(nproc)
```

The built plugin binaries will be located in:
```
build/DubEcho_artefacts/Release/
├── VST/        # DJM Dub Echo.so
├── VST3/       # DJM Dub Echo.vst3
└── Standalone/ # DJM Dub Echo
```

## Installation

Copy the built plugin file to your DAW's plugin directory:

| Platform | VST3 Default Path |
|----------|-------------------|
| **Windows** | `C:\Program Files\Common Files\VST3\` |
| **macOS** | `~/Library/Audio/Plug-Ins/VST3/` |
| **Linux** | `~/.vst3/` |

Then rescan plugins in your DAW.

## Usage

1. Load **DJM Dub Echo** as an insert effect on any track.
2. Turn the **CFX (Color)** knob away from center to engage the echo:
   - **Right** for bright, high-frequency colored echoes.
   - **Left** for warm, low-frequency colored echoes.
3. Adjust the **Parameter** knob to control feedback intensity.
4. Return the **CFX** knob to center to stop sending new signal — the echo tail will fade out naturally.

## Project Structure

```
DubEcho/
├── CMakeLists.txt              # Build configuration
├── README.md
└── src/
    ├── PluginProcessor.cpp/h   # Audio processor & parameter layout
    ├── PluginEditor.cpp/h      # GUI editor with DJM-styled knobs
    ├── dsp/
    │   └── DubEchoEngine.h     # Core DSP engine (delay, filters, feedback)
    └── gui/
        └── DJMLookAndFeel.h    # Pioneer DJM-inspired UI rendering
```

## License

This project is provided as-is for educational and personal use.
