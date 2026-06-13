# How to Build a Saturator from Scratch — Lecture Guide

**Dessy Ilieva / daudio::dev · Synth Symposium 2026**

Companion projects for this lecture:

- `SimpleSaturator/` — main live-coding target (Generic UI, `juce::dsp` blocks)
- `SimpleSaturatorStepByStep/` — same logic split into named helper functions
- `PluginProcessor_LectureCodingOrder.cpp` — step-by-step coding cheat sheet (not compiled)
- `DSaturator/` (full project) — optional demo for oversampling / advanced features

---

## Opening note (Slide 1)

**Title:** *How to Build a Saturator from Scratch*

**Goal of the hour:** go from DSP idea to a **working JUCE plugin** you can load in AudioPluginHost — not theory only.

**What students leave with:**

- Understanding what saturation does musically
- A mental map of Processor vs Editor
- A complete 12-step coding path they can repeat at home
- Awareness that a “real” saturator (like DSaturator) adds oversampling on top of this core

**Presenter tip:** play 10 seconds dry vs saturated before writing any code. Hook the ears first.

---

## Lecture roadmap (Slide 2)

| # | Topic | Where in code / slides |
|---|--------|-------------------------|
| 1 | What saturation is (musical terms) | Slides 3, demo |
| 2 | Nonlinear functions | Slide 4, Step 6 + helper |
| 3 | Project architecture | Slide 5, Steps 1–2, 10 |
| 4 | DSP signal chain | Slide 6, Step 9 |
| 5 | Build sequence (Steps 1–12) | Slides 7–12 |
| 6 | Oversampling visual demo (bonus) | Slide 13, DSaturator |
| 7 | Next goal: upgrade your own saturator | Slide 14 |

---

## Theory (Slides 3–4)

### What is saturation?

Soft distortion: a **nonlinear** process that adds harmonics, warmth, and perceived loudness.  
Used to evoke tape, tubes, console color — by shaping timbre, not only volume.

### What is a nonlinear function?

Output is **not** proportional to input (not a straight line on a graph).  
In audio: waveshaping creates new frequency content (harmonics) and changes character.

**Lecture equation (core):**

```text
y = f(drive * x)
```

Where `f` is your curve (`tanh`, `atan`, etc.) and `drive` pushes harder into the nonlinearity.

---

## Project architecture (Slide 5)

| Part | File | Role |
|------|------|------|
| **Plugin Processor** | `PluginProcessor.h/.cpp` | All audio DSP, parameters, preset save/load |
| **Plugin Editor** | `PluginEditor.h/.cpp` (optional) | Custom GUI layout |
| **Generic UI** | `juce::GenericAudioProcessorEditor` | Auto-builds sliders from APVTS — zero custom widget code for the workshop |

**Rule:** parameters live in the Processor; the Editor only **displays** and **sends** user changes to APVTS.

---

## DSP signal flow — SimpleSaturator (this lecture)

```text
Input buffer
    │
    ├─► DryWetMixer.pushDrySamples()     (store dry copy)
    │
    └─► Wet path (in place on buffer):
            Drive Gain  →  WaveShaper  →  Output Gain
    │
    └─► DryWetMixer.mixWetSamples()      (blend dry + wet)
    │
Output buffer
```

**Slide 6 (full DSaturator path)** adds: upsample → saturate → low-pass → downsample.  
That is **Step 13 / bonus** — not required to finish the 1-hour build.

---

## Glossary — what is what?

### APVTS (`AudioProcessorValueTreeState`)

Single hub for **parameters**, **automation**, **UI binding**, and **preset recall**.

- You define parameters once in `createParameterLayout()`
- DSP reads values: `apvts.getRawParameterValue("drive")->load()`
- UI (Generic Editor) reads the same tree automatically
- Save/load: `apvts.copyState()` → XML → binary

**Why it matters:** without APVTS you wire knobs, automation, and presets separately. APVTS does all three.

---

### `createParameterLayout()`

Factory that returns every `AudioParameterFloat`, `AudioParameterChoice`, etc.  
Called **once** when the processor is constructed.

**Our parameters:**

| ID | Type | Purpose |
|----|------|---------|
| `drive` | float 1–20 | Input gain into the waveshaper |
| `dryWet` | float 0–1 | Parallel blend (dry vs saturated) |
| `output` | float 0–1.5 | Output trim after saturation |
| `saturationType` | choice | `Tanh` or `ArcTan` curve |

---

### `juce::dsp::ProcessSpec`

Describes audio context for preparing DSP modules:

- `sampleRate` — host rate (e.g. 48000)
- `maximumBlockSize` — largest `processBlock` you will see
- `numChannels` — mono/stereo channel count

Passed to `.prepare(spec)` on Gain, WaveShaper, DryWetMixer.

---

### `juce::dsp::Gain<float>`

Linear gain stage. We use two:

- **driveGain** — scales input *before* saturation (`drive` knob)
- **outputGain** — scales *after* saturation (`output` knob)

`setRampDurationSeconds()` avoids clicks when gain changes.

---

### `juce::dsp::WaveShaper<float>`

Applies a nonlinear function sample-by-sample: `y = f(x)`.

- `functionToUse` must be a **plain function pointer** `float (*)(float)` in many JUCE versions
- We use non-capturing lambdas that call `saturationTypeReturned(x, mode)`
- Mode switches between Tanh and ArcTan per block

---

### `saturationTypeReturned(float x, int saturationType)`

Central place for saturation **algorithms**:

| Mode | Formula | Character |
|------|---------|-----------|
| 0 Tanh | `tanh(x)` | Smooth, round, classic soft clip |
| 1 ArcTan | `(2/π) * atan(x)` | Gentler, slightly softer shoulder |

`drive` is applied **before** this via `driveGain`, so inside the function `x` is already `drive * sample`.

---

### `juce::dsp::DryWetMixer<float>`

Handles parallel dry/wet without manual buffer copies:

1. `pushDrySamples(block)` — snapshot input (dry)
2. Process wet chain in place on `block`
3. `setWetMixProportion(wet)` — 0 = dry, 1 = full wet
4. `mixWetSamples(block)` — blend back

`setMixingRule(linear)` — optional upgrade: `balanced` for equal-power mix.

---

### `juce::SmoothedValue<float>`

Ramps parameter changes over time to avoid **zipper noise** when knobs move.

- `reset(sampleRate, seconds)` in `prepareToPlay`
- `setTargetValue()` each block from APVTS
- `skip(numSamples)` in block processing — advance smoothing by full block size

**Important:** one `getNextValue()` per block is too slow; use `skip(numSamples)`.

---

### `juce::dsp::AudioBlock<float>` + `ProcessContextReplacing<float>`

Modern JUCE DSP wrapper around `AudioBuffer`:

```cpp
auto block = juce::dsp::AudioBlock<float>(buffer);
juce::dsp::ProcessContextReplacing<float> context(block);
driveGain.process(context);
```

`ProcessContextReplacing` means modules read and write the **same** block (in-place).

---

### `juce::GenericAudioProcessorEditor`

Creates sliders/combo boxes automatically from APVTS parameters.  
Perfect for a 1-hour lecture — no custom `SliderAttachment` wiring.

---

## Live coding steps 1–12 (Slides 7–12)

Code in this **order**. File location may differ (e.g. Step 3 is often at the bottom of `.cpp`).

---

### Step 1 — APVTS Core (`PluginProcessor.h`, public)

```cpp
juce::AudioProcessorValueTreeState apvts;
```

**What:** declare the parameter tree on the processor class.  
**Why first:** everything else (constructor, UI, DSP reads) depends on it.

---

### Step 2 — DSP objects (`PluginProcessor.h`, private)

```cpp
juce::dsp::Gain<float> driveGain;
juce::dsp::WaveShaper<float> saturator;
juce::dsp::Gain<float> outputGain;
juce::dsp::DryWetMixer<float> dryWetMixer;

juce::SmoothedValue<float> driveSmoothed, dryWetSmoothed, outputSmoothed;
int currentSaturationType = 0;
```

**What:** declare the signal-chain building blocks.  
**Why:** separates “what we have” from “how we configure them” in `prepareToPlay`.

---

### Step 3 — Parameter layout (`PluginProcessor.cpp`)

Implement `createParameterLayout()` with Drive, Dry/Wet, Output, Saturation Type.

**What:** register parameters with IDs, ranges, and defaults.  
**Why now:** constructor (Step 4) needs this function to exist.

---

### Step 4 — Constructor wiring (`PluginProcessor.cpp`)

```cpp
apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
```

in the initializer list.

**What:** connect APVTS to this processor instance.  
**Result:** parameters exist; Generic Editor can appear after Step 10.

---

### Step 5 — `prepareToPlay` setup

- Reset `SmoothedValue` with sample rate (~30 ms smoothing)
- Preload current parameter values into smoothers
- Build `ProcessSpec` and `prepare()` all DSP modules

**What:** allocate/latch DSP for the current audio settings.  
**When it runs:** once before playback starts (and if sample rate/block size changes).

---

### Step 6 — Saturation function + mix rule (still in `prepareToPlay`)

- Set default `saturator.functionToUse` → `saturationTypeReturned(x, 0)`
- `dryWetMixer.setMixingRule(linear)`
- Gain ramp durations
- Initial gain and wet mix from current smoother values

**What:** configure *how* modules behave, not block-by-block values.

---

### Step 7 — `releaseResources`

Call `.reset()` on all DSP modules.

**What:** free/reset internal state when audio stops.  
**Why:** good hygiene; required in some hosts when chain is rebuilt.

---

### Step 8 — Parameter targets (`processBlock`, top)

Each audio callback:

- `setTargetValue()` on smoothers from APVTS
- Read `saturationType` → update `currentSaturationType`
- Point `functionToUse` at Tanh or ArcTan lambda

**What:** audio thread reads latest UI/automation values safely.

---

### Step 9 — Block processing flow (`processBlock`, core)

```text
AudioBlock → skip smoothers → set gains/mix
→ pushDrySamples
→ driveGain → saturator → outputGain
→ mixWetSamples
```

**What:** the entire saturator in one block.  
**First time it sounds:** after this step (with Generic Editor from Step 10).

---

### Step 10 — UI binding (`createEditor`)

```cpp
return new juce::GenericAudioProcessorEditor(*this);
```

**What:** expose all APVTS parameters as controls instantly.

---

### Step 11 — Save state (`getStateInformation`)

`apvts.copyState()` → XML → `copyXmlToBinary`.

**What:** DAW recalls knob positions when saving/loading sessions.

---

### Step 12 — Restore state (`setStateInformation`)

`getXmlFromBinary` → `apvts.replaceState`.

**What:** completes preset/session persistence.

---

### Helper — `saturationTypeReturned`

Static function; selected by `AudioParameterChoice`.  
Keeps waveshaper lambdas simple and JUCE-compatible (no `[this]` capture).

---

## Build & test

From `SimpleSaturator/`:

```bash
./build.sh --build-host
```

- Installs `.vst3` to `~/Library/Audio/Plug-Ins/VST3/`
- Optionally builds and opens AudioPluginHost

See `SimpleSaturator/README.md` for CMake + JUCE clone prerequisites.

---

## Oversampling demo — bonus (Slide 13)

**Not in the 1-hour core build.** Demo with full **DSaturator**:

1. Bright source (hi-hat, synth lead)
2. High drive
3. Toggle 1× vs 2×/4×/8× oversampling
4. Ask: “fizz/grit vs smoother top?”

**One-sentence theory:** nonlinearity creates new harmonics; without oversampling, some fold back as aliasing. Oversampling pushes that problem above Nyquist, then filters before downsample.

---

## Next goal — upgrade path (Slide 14)

After SimpleSaturator works:

- More curves in `saturationTypeReturned` (cubic, wavefold…)
- `DryWetMixingRule::balanced`
- Oversampling + anti-alias filter (see DSaturator)
- Custom Editor + `daudioGraphics` widgets
- Spectrum analyzer for teaching aliasing

---

## Closing note (Slide 15)

> A plugin is a system — built on science, shaped for musicians.

**Recap in one breath:**  
parameters (APVTS) → prepared DSP chain → block processing with smoothing → UI → state → listen and iterate.

Thank the audience; point them to the repo README and `PluginProcessor_LectureCodingOrder.cpp`.

---

## Quick checklist (tick while live coding)

- [ ] 1  APVTS in `.h`
- [ ] 2  DSP members in `.h`
- [ ] 3  `createParameterLayout()`
- [ ] 4  Constructor + APVTS
- [ ] 5  `prepareToPlay` — smoothers + `ProcessSpec`
- [ ] 6  Waveshaper + dry/wet rule + ramps
- [ ] 7  `releaseResources`
- [ ] 8  `processBlock` — targets + mode
- [ ] 9  `processBlock` — AudioBlock chain
- [ ] 10 Generic Editor
- [ ] 11 `getStateInformation`
- [ ] 12 `setStateInformation`
- [ ] Build, install VST3, test in AudioPluginHost

---

## 60-minute timing suggestion

| Time | Activity |
|------|----------|
| 0:00–0:05 | Slide 1 + audio demo |
| 0:05–0:12 | Slides 2–5 (theory + architecture) |
| 0:12–0:15 | Slide 6 signal flow diagram |
| 0:15–0:20 | Steps 1–4 (APVTS + params) — first compile |
| 0:20–0:30 | Steps 5–7 (`prepareToPlay` / `releaseResources`) |
| 0:30–0:42 | Steps 8–9 (`processBlock`) — **first sound** |
| 0:42–0:48 | Steps 10–12 (UI + state) |
| 0:48–0:55 | Playtest: Drive, Dry/Wet, Tanh vs ArcTan |
| 0:55–1:00 | Slide 14–15 + Q&A; mention Slide 13 if time |
