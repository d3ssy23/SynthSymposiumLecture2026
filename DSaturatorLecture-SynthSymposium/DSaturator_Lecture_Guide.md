# DSaturator: Structure and "How to Build a Saturator from Scratch"

This short guide explains the current `DSaturator` project and gives a practical roadmap for building your own saturator plugin for music production.

## 1) What this project is

`DSaturator` is a JUCE audio effect plugin focused on nonlinear saturation/distortion.  
Core capabilities in this project:

- Multiple nonlinear transfer curves (`tanh`, `atan`, cubic clipper, wavefolders, BLAMP fold)
- Oversampling stages to reduce aliasing artifacts
- Post-distortion anti-alias low-pass filter
- Dry/Wet blend and output control
- Custom JUCE GUI components and APVTS parameter binding

## 2) Project structure (quick map)

- `DSaturator.jucer`
  - Projucer project definition (plugin formats, modules, exporter settings)
- `Source/PluginProcessor.h` + `Source/PluginProcessor.cpp`
  - DSP engine, parameters, audio processing, state save/restore
- `Source/PluginEditor.h` + `Source/PluginEditor.cpp`
  - UI layout, controls, look-and-feel, parameter attachments
- `Source/daudioGraphics/`
  - Custom widgets: knobs, toggle switch, combo boxes, background
- `Resources/`
  - Embedded assets (font/logo)
- `Builds/`
  - Generated Xcode projects and build products

## 3) DSP signal flow in this plugin

Inside `processBlock`, the practical chain is:

1. Read parameters (drive, mode, oversampling, output, dry/wet, bypass)
2. Keep a clean copy of input (`dryBuffer`)
3. Upsample (`processSamplesUp`) using selected oversampling stage
4. Apply nonlinear waveshaper (`distortion.functionToUse`)
5. Apply anti-alias low-pass filter
6. Downsample (`processSamplesDown`)
7. Dry/Wet mix back with original signal

This is a strong "real-world saturator" pattern:  
**Upsample -> Nonlinearity -> Filter -> Downsample -> Blend**

## 4) What is used to make a saturator (technical ingredients)

To build a musical saturator, you generally need:

- **Nonlinear transfer function**
  - Example families: `tanh`, `atan`, polynomial clipping, wavefolding
- **Drive control**
  - Scales input before the nonlinearity
- **Output trim**
  - Compensates level growth after distortion
- **Oversampling**
  - Reduces audible aliasing from nonlinear processing
- **Filtering**
  - Shapes harsh highs and suppresses imaging/aliasing remnants
- **Mix control**
  - Parallel blend for subtle coloration
- **Parameter smoothing**
  - Avoids zipper noise on live automation

## 5) Build a saturator from scratch (detailed teaching sequence + code notes)

Use this sequence as a live build roadmap. Each step should produce an audible improvement so the audience hears the engineering decision.

### Step A - Minimal JUCE skeleton (first audible result)

- Create a JUCE audio plugin project and confirm stereo input/output.
- Add one parameter: `Drive` (`AudioParameterFloat`).
- In `processBlock`, start with a single transfer function:
  - `y = tanh(drive * x)`
- Keep this version intentionally simple to establish a baseline sound.

**Code note (Processor):**

- In DSaturator, parameter creation happens in `createLayout()`.
- Wave shaping is attached with `distortion.functionToUse = [this](float x) { return saturationTypeReturned(x); };`

### Step B - Gain staging and musical control

- Add `Output` trim so loudness is controllable after distortion.
- Add `Dry/Wet` for parallel saturation (subtle enhancement use case).
- Explain why this matters: listeners often mistake louder audio for "better."

**Code note (Processor):**

- DSaturator stores dry signal with `dryBuffer.makeCopyOf(buffer)`.
- Wet level is set with `buffer.applyGain(dryWet)`.
- Dry signal is mixed back per channel with `addFrom(..., 1.0f - dryWet)`.

### Step C - Add multiple saturation "flavors"

- Add `AudioParameterChoice` for algorithm selection (`saturationType`).
- Implement a switch-based nonlinear function family:
  - `tanh` (smooth/round)
  - `atan` (gentle compression character)
  - cubic soft clipper
  - wavefolder styles
- Do quick level matching per mode so A/B comparisons are fair.

**Code note (Processor):**

- DSaturator centralizes this in `saturationTypeReturned(float x)`.
- `drive` and `outputScaling` are read from APVTS-backed values.

### Step D - Control aliasing (critical DSP lesson)

- Add oversampling before nonlinearity.
- Process nonlinear block at higher sample rate.
- Add low-pass filtering before downsampling.
- Then downsample back to host rate.

**Code note (Processor):**

- DSaturator uses `juce::dsp::Oversampling<float>` array for selectable factors.
- Upsample: `processSamplesUp(inputBlock)`.
- Shape + filter at oversampled rate.
- Downsample: `processSamplesDown(inputBlock)`.
- Anti-alias filter uses `juce::dsp::IIR::Coefficients<float>::makeLowPass(...)`.

### Step E - Stability and usability polish

- Add parameter smoothing to avoid zipper noise during automation.
- Add bypass logic and state recall.
- Build an interface that makes "tone-shaping flow" obvious to musicians.

**Code note (Processor + Editor):**

- DSaturator uses `SmoothedValue` for drive/drywet/output transitions.
- State is serialized with APVTS XML (`getStateInformation` / `setStateInformation`).
- UI controls are connected with APVTS attachments (`SliderAttachment`, `ButtonAttachment`, `ComboBoxAttachment`).

### Step F - Validation loop (how to finish like a product)

- Test with sine, drums, bass, and full mix buses.
- Check low-end stability, harsh high-frequency behavior, and output loudness.
- Compare 1x vs oversampled modes for CPU and quality.
- Freeze final parameter ranges so small knob moves stay musical.

## 6) Notes from this codebase (useful for improvements)

- The architecture is good for learning and live demoing DSP concepts.
- There are some naming/index details worth tightening before release:
  - Oversampling labels differ between processor and editor lists.
  - One oversampling choice list entry appears duplicated.
- The code already includes foundations for extension:
  - Tilt EQ function scaffold
  - Preset parameter scaffold

- **0:00 - 1:30 | What saturation is (musician language)**
  - Explain: soft nonlinear compression + harmonic generation.
  - Ear focus: perceived warmth, density, forward presence.
  - Quick warning: louder often feels better, so level-match demos.

- **1:30 - 3:30 | Project map (how JUCE splits responsibilities)**
  - `PluginProcessor`: all DSP and parameter/state logic.
  - `PluginEditor`: controls, layout, user interaction.
  - `daudioGraphics`: reusable custom widgets/look-and-feel.

- **3:30 - 7:30 | Walk through the real DSP chain**
  - Parameter read -> dry copy -> oversample -> saturate -> filter -> downsample -> dry/wet mix.
  - Mention bypass early return behavior.
  - Highlight why each block exists sonically (not only technically).

- **7:30 - 10:00 | Build from zero (code-first mini recipe)**
  - Start with one curve (`tanh`) and one `Drive` knob.
  - Add `Output`, then `Dry/Wet`, then mode selector.
  - Introduce oversampling only after baseline is stable.
  - Add smoothing and APVTS state last for production readiness.

- **10:00 - 12:30 | Oversampling demo idea (high impact segment)**
  - Play bright source (hi-hat/synth lead) at high drive.
  - Toggle 1x vs higher oversampling.
  - Ask audience what changes: "fizz/grit" vs smoother top end.
  - Tie observation to aliasing theory in one sentence.

- **12:30 - 15:00 | Closing checklist for making your own saturator**
  - Nonlinearity choice
  - Gain staging (input/output)
  - Oversampling + anti-alias filtering
  - Dry/wet blend
  - Parameter smoothing + reliable preset/state handling

## 8) Key takeaway

A modern saturator is not just a clipping curve.  
It is a **system**: transfer function + gain staging + oversampling + filtering + musical control design.
