# SimpleSaturator (Lecture Demo)

Minimal JUCE plugin project for live teaching: a simple saturator using the **Generic JUCE GUI** with exactly **3 knobs**:

- `Drive`
- `Dry/Wet`
- `Output`

This project follows the core steps from your lecture presentation, but keeps implementation intentionally small and easy to explain in 1 hour.

## What It Demonstrates

1. Parameter creation with `AudioProcessorValueTreeState` (APVTS)
2. A basic nonlinear saturator: `tanh(drive * x)`
3. Parallel dry/wet blending
4. Output gain scaling
5. Parameter smoothing (`SmoothedValue`) to avoid zipper noise
6. State save/load with APVTS XML
7. JUCE Generic Editor wrapped in `PluginEditor.h/.cpp`

## Project Structure

- `CMakeLists.txt` - minimal JUCE CMake setup
- `Source/PluginProcessor.h` - processor class + APVTS declaration
- `Source/PluginProcessor.cpp` - all DSP and plugin logic
- `Source/PluginEditor.h` + `Source/PluginEditor.cpp` - simple editor wrapper around JUCE Generic GUI

## Prerequisites

### Install CMake (macOS)

```bash
brew install cmake
```

Or install [CMake](https://cmake.org/download/) manually. You need **CMake 3.22+**.

Verify:

```bash
cmake --version
```

### Clone JUCE

```bash
git clone https://github.com/juce-framework/JUCE.git ~/JUCE
```

The build scripts expect a JUCE source tree at `~/JUCE` by default (must contain `modules/` and root `CMakeLists.txt`).

## Build (CMake)

From `SimpleSaturator`:

```bash
cmake -B build -S . -DJUCE_SOURCE_DIR=~/JUCE -DCMAKE_PREFIX_PATH=~/JUCE
cmake --build build --config Release --target SimpleSaturator_VST3
```

Then open your plugin host (or the Standalone target) and test the controls.

### One-command build script

```bash
./build.sh
./build.sh --build-host
./build.sh /path/to/JUCE
./build.sh /path/to/JUCE --build-host
```

- Default JUCE path is `~/JUCE`.
- Script builds **VST3** target only (fast + lesson-friendly).
- After a successful build, the script copies the `.vst3` to `~/Library/Audio/Plug-Ins/VST3/`.
- Add `--build-host` to also build and auto-launch JUCE `AudioPluginHost` from the JUCE root.

## Open In JUCE AudioPluginHost

1. Build the project (`AU`/`VST3` targets are enabled in CMake).
2. Launch JUCE `AudioPluginHost` (from `JUCE/extras/AudioPluginHost`).
3. In AudioPluginHost, rescan plugins and include:
   - `SimpleSaturator/build/SimpleSaturator_artefacts/VST3`
4. Add `SimpleSaturator` to the graph and open the editor.

## Teaching Notes

- Start with `processBlock()` and explain the signal flow in order:
  1) read params -> 2) copy dry -> 3) saturate wet -> 4) blend
- Show how `tanh()` creates soft saturation versus hard clipping
- Explain why `Dry/Wet` helps keep transient clarity
- Explain why smoothing matters when turning knobs live

