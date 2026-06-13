# Symposium Lecture 2026 — Simple Saturator (JUCE)

Workshop repo for **How to Build a Saturator from Scratch** (Synth Symposium 2026).

Two CMake JUCE plugin projects:

| Folder | Description |
|--------|-------------|
| `SimpleSaturator/` | Main lecture build — Generic UI, 12-step live coding flow |
| `SimpleSaturatorStepByStep/` | Same plugin split into named helper functions for teaching |

Lecture materials (slides, guide, coding cheat sheet) are in `Lecture-SynthSymposium/` (`Presentation.pptx`, `lecture.md`, `CodingOrder.cpp`).

---

## Prerequisites

You need **CMake 3.22+**, a **JUCE source tree**, and **Xcode** (macOS) or your platform toolchain.

### 1. Install CMake

**macOS (Homebrew):**

```bash
brew install cmake
```

Or download from [cmake.org](https://cmake.org/download/).

Check version:

```bash
cmake --version
```

### 2. Clone JUCE

```bash
git clone https://github.com/juce-framework/JUCE.git ~/JUCE
```

The build scripts default to `~/JUCE`. That folder must contain:

- `modules/`
- `CMakeLists.txt` (JUCE root)

Use a different path by passing it to `./build.sh` (see below).

---

## Quick build (recommended)

From either plugin folder:

```bash
cd SimpleSaturator
./build.sh --build-host
```

Or:

```bash
cd SimpleSaturatorStepByStep
./build.sh --build-host
```

### What `build.sh` does

1. Configures CMake in `build/` (passes `JUCE_SOURCE_DIR` to your JUCE clone)
2. Builds the **VST3** target (`Release`)
3. Copies the `.vst3` to `~/Library/Audio/Plug-Ins/VST3/`
4. With `--build-host`: builds and opens JUCE **AudioPluginHost**

### Build script usage

```bash
./build.sh                          # default JUCE at ~/JUCE
./build.sh --build-host             # build + launch AudioPluginHost
./build.sh /path/to/JUCE            # custom JUCE location
./build.sh /path/to/JUCE --build-host
```

**Tip:** If CMake fails with a stale cache (e.g. after moving the repo), remove the build folder and run again:

```bash
rm -rf build
./build.sh --build-host
```

---

## Manual CMake build

### SimpleSaturator

```bash
cd SimpleSaturator
cmake -B build -S . -DJUCE_SOURCE_DIR=~/JUCE -DCMAKE_PREFIX_PATH=~/JUCE
cmake --build build --config Release --target SimpleSaturator_VST3
```

VST3 output:

```text
SimpleSaturator/build/SimpleSaturator_artefacts/VST3/SimpleSaturator.vst3
```

### SimpleSaturatorStepByStep

```bash
cd SimpleSaturatorStepByStep
cmake -B build -S . -DJUCE_SOURCE_DIR=~/JUCE -DCMAKE_PREFIX_PATH=~/JUCE
cmake --build build --config Release --target SimpleSaturatorStepByStep_VST3
```

VST3 output:

```text
SimpleSaturatorStepByStep/build/SimpleSaturatorStepByStep_artefacts/VST3/SimpleSaturatorStepByStep.vst3
```

Copy or symlink the bundle into `~/Library/Audio/Plug-Ins/VST3/` if you are not using `build.sh` (the script installs it for you).

---

## Run in AudioPluginHost

1. Build with `./build.sh --build-host` (easiest), or open AudioPluginHost from your JUCE tree:
   - `~/JUCE/extras/AudioPluginHost`
2. Rescan plugins (user VST3 folder is enough if you used `build.sh`).
3. Add **SimpleSaturator** or **SimpleSaturatorStepByStep** to the graph and open the editor.

---

## Plugin controls

- **Drive** — input gain into the waveshaper
- **Dry/Wet** — parallel blend (dry vs saturated)
- **Output** — level after saturation
- **Saturation Type** — `Tanh` or `ArcTan`

---

## More detail

- `SimpleSaturator/README.md` — project-specific notes
- `SimpleSaturatorStepByStep/README.md` — step-by-step teaching version
- `Lecture-SynthSymposium/lecture.md` — full lecture guide (steps 1–12, glossary, timing)
- `Lecture-SynthSymposium/CodingOrder.cpp` — live-coding step cheat sheet
