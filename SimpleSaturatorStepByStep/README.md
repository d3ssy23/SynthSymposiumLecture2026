# SimpleSaturatorStepByStep

This is the live-coding teaching version of `SimpleSaturator`.

It has the same 3 controls (`Drive`, `Dry/Wet`, `Output`) and the same minimal `tanh` saturator, but the DSP is intentionally split into clearly named steps:

- `updateTargetsFromParameters()`
- `copyDrySignal()`
- `processWetPath()`
- `saturateSample()`
- `blendDryWet()`

Use this version when presenting the logic one function at a time.

## Build

```bash
cmake -B build -S . -DCMAKE_PREFIX_PATH=/path/to/JUCE
cmake --build build
```

### One-command build script

```bash
./build.sh
./build.sh --build-host
./build.sh /path/to/JUCE
```

- Default JUCE path is `/Users/dessy/JUCE`.
- Script builds **VST3** target only (fast + lesson-friendly).
- Add `--build-host` to also build and auto-launch JUCE `AudioPluginHost` from JUCE root.
- Plugin files remain in local `build/` artefacts (no auto-copy step).

## Run in JUCE AudioPluginHost

1. Build plugin formats (AU/VST3) with the commands above.
2. Open `AudioPluginHost` from your JUCE installation (`extras/AudioPluginHost`).
3. Scan for new plugins and include:
   - `SimpleSaturatorStepByStep/build/SimpleSaturatorStepByStep_artefacts/VST3`
4. Add `SimpleSaturatorStepByStep` to your graph and open its editor.

