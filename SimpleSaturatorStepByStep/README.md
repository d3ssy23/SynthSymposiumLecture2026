# SimpleSaturatorStepByStep

This is the live-coding teaching version of `SimpleSaturator`.

It has the same 3 controls (`Drive`, `Dry/Wet`, `Output`) creating minimal `tanh` saturator, but the DSP is intentionally split into clearly named steps:

- `updateTargetsFromParameters()`
- `copyDrySignal()`
- `processWetPath()`
- `saturateSample()`
- `blendDryWet()`

Use this version when presenting the logic one function at a time.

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

## Build

From `SimpleSaturatorStepByStep`:

```bash
cmake -B build -S . -DJUCE_SOURCE_DIR=~/JUCE -DCMAKE_PREFIX_PATH=~/JUCE
cmake --build build --config Release --target SimpleSaturatorStepByStep_VST3
```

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

## Run in JUCE AudioPluginHost

1. Build plugin formats (AU/VST3) with the commands above.
2. Open `AudioPluginHost` from your JUCE installation (`extras/AudioPluginHost`).
3. Scan for new plugins and include:
   - `SimpleSaturatorStepByStep/build/SimpleSaturatorStepByStep_artefacts/VST3`
4. Add `SimpleSaturatorStepByStep` to your graph and open its editor.
