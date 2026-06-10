#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

SimpleSaturatorStepByStepAudioProcessor::
    SimpleSaturatorStepByStepAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(
          BusesProperties()
#if !JucePlugin_IsMidiEffect
#if !JucePlugin_IsSynth
              .withInput("Input", juce::AudioChannelSet::stereo(), true)
#endif
              .withOutput("Output", juce::AudioChannelSet::stereo(), true)
#endif
              ),
#endif
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout()) {
}

const juce::String SimpleSaturatorStepByStepAudioProcessor::getName() const {
  return JucePlugin_Name;
}
bool SimpleSaturatorStepByStepAudioProcessor::acceptsMidi() const {
  return false;
}
bool SimpleSaturatorStepByStepAudioProcessor::producesMidi() const {
  return false;
}
bool SimpleSaturatorStepByStepAudioProcessor::isMidiEffect() const {
  return false;
}
double SimpleSaturatorStepByStepAudioProcessor::getTailLengthSeconds() const {
  return 0.0;
}
int SimpleSaturatorStepByStepAudioProcessor::getNumPrograms() { return 1; }
int SimpleSaturatorStepByStepAudioProcessor::getCurrentProgram() { return 0; }
void SimpleSaturatorStepByStepAudioProcessor::setCurrentProgram(int) {}
const juce::String
SimpleSaturatorStepByStepAudioProcessor::getProgramName(int) {
  return {};
}
void SimpleSaturatorStepByStepAudioProcessor::changeProgramName(
    int, const juce::String &) {}

void SimpleSaturatorStepByStepAudioProcessor::prepareToPlay(
    double sampleRate, int samplesPerBlock) {
  // Short smoothing to remove clicks
  constexpr double smoothingSeconds = 0.03;
  // We feed it with the sample rate of the user
  driveSmoothed.reset(sampleRate, smoothingSeconds);
  dryWetSmoothed.reset(sampleRate, smoothingSeconds);
  outputSmoothed.reset(sampleRate, smoothingSeconds);

  // preload our parameters
  driveSmoothed.setCurrentAndTargetValue(
      apvts.getRawParameterValue("drive")->load());
  dryWetSmoothed.setCurrentAndTargetValue(
      apvts.getRawParameterValue("dryWet")->load());
  outputSmoothed.setCurrentAndTargetValue(
      apvts.getRawParameterValue("output")->load());

  // prepare our audio settings in our plugin in 3 process spec settings
  juce::dsp::ProcessSpec spec;
  spec.sampleRate = sampleRate;
  spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
  spec.numChannels = static_cast<juce::uint32>(getMainBusNumOutputChannels());

  driveGain.prepare(spec);
  saturator.prepare(spec);
  outputGain.prepare(spec);
  dryWetMixer.prepare(spec);

  // set the function to use for the saturator
  saturator.functionToUse = [](float x) {
    return saturationTypeReturned(x, 0);
  };
  dryWetMixer.setMixingRule(juce::dsp::DryWetMixingRule::linear);

  // set the ramp duration for the gain to avoid clicks
  driveGain.setRampDurationSeconds(smoothingSeconds);
  outputGain.setRampDurationSeconds(smoothingSeconds);

  // set the gain for the drive and output
  driveGain.setGainLinear(driveSmoothed.getCurrentValue());
  outputGain.setGainLinear(outputSmoothed.getCurrentValue());
  // set the wet mix proportion for the dry wet mixer
  dryWetMixer.setWetMixProportion(dryWetSmoothed.getCurrentValue());
}

void SimpleSaturatorStepByStepAudioProcessor::releaseResources() {
  // reset the gain and the saturator and the output gain and the dry wet mixer
  driveGain.reset();
  saturator.reset();
  outputGain.reset();
  dryWetMixer.reset();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool SimpleSaturatorStepByStepAudioProcessor::isBusesLayoutSupported(
    const BusesLayout &layouts) const {
  if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono() &&
      layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
    return false;

#if !JucePlugin_IsSynth
  if (layouts.getMainInputChannelSet() != layouts.getMainOutputChannelSet())
    return false;
#endif

  return true;
}
#endif

void SimpleSaturatorStepByStepAudioProcessor::processBlock(
    juce::AudioBuffer<float> &buffer, juce::MidiBuffer &) {
  juce::ScopedNoDenormals noDenormals;

  for (int channel = getTotalNumInputChannels();
       channel < getTotalNumOutputChannels(); ++channel)
    buffer.clear(channel, 0, buffer.getNumSamples());

  // Step 1: refresh target values from parameter tree.
  updateTargetsFromParameters();

  auto block = juce::dsp::AudioBlock<float>(buffer);
  dryWetMixer.pushDrySamples(block);

  // Step 3: process wet signal (nonlinearity + output gain).
  processWetPath(block);

  // Step 4: blend dry and wet paths.
  blendDryWet(block);
}

void SimpleSaturatorStepByStepAudioProcessor::updateTargetsFromParameters() {
  driveSmoothed.setTargetValue(apvts.getRawParameterValue("drive")->load());
  dryWetSmoothed.setTargetValue(apvts.getRawParameterValue("dryWet")->load());
  outputSmoothed.setTargetValue(apvts.getRawParameterValue("output")->load());
  currentSaturationType =
      juce::jlimit(0, 1,
                   static_cast<int>(std::lround(
                       apvts.getRawParameterValue("saturationType")->load())));
  saturator.functionToUse =
      (currentSaturationType == 1)
          ? [](float x) { return saturationTypeReturned(x, 1); }
          : [](float x) { return saturationTypeReturned(x, 0); };
}

void SimpleSaturatorStepByStepAudioProcessor::processWetPath(
    juce::dsp::AudioBlock<float> &block) {
  const auto numSamples = static_cast<int>(block.getNumSamples());
  const float driveValue = driveSmoothed.skip(numSamples);
  const float outputValue = outputSmoothed.skip(numSamples);

  driveGain.setGainLinear(driveValue);
  outputGain.setGainLinear(outputValue);

  juce::dsp::ProcessContextReplacing<float> context(block);
  driveGain.process(context);
  saturator.process(context);
  outputGain.process(context);
}

void SimpleSaturatorStepByStepAudioProcessor::blendDryWet(
    juce::dsp::AudioBlock<float> &block) {
  const auto numSamples = static_cast<int>(block.getNumSamples());
  const float dryWetValue = dryWetSmoothed.skip(numSamples);
  dryWetMixer.setWetMixProportion(dryWetValue);
  dryWetMixer.mixWetSamples(block);
}

bool SimpleSaturatorStepByStepAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor *
SimpleSaturatorStepByStepAudioProcessor::createEditor() {
  return new SimpleSaturatorStepByStepAudioProcessorEditor(*this);
}

void SimpleSaturatorStepByStepAudioProcessor::getStateInformation(
    juce::MemoryBlock &destData) {
  auto state = apvts.copyState();
  std::unique_ptr<juce::XmlElement> xml(state.createXml());
  copyXmlToBinary(*xml, destData);
}

void SimpleSaturatorStepByStepAudioProcessor::setStateInformation(
    const void *data, int sizeInBytes) {
  // remember the last state of the plugin
  std::unique_ptr<juce::XmlElement> xmlState(
      getXmlFromBinary(data, sizeInBytes));
  if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
    apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

// Step 1: create parameter layout.
juce::AudioProcessorValueTreeState::ParameterLayout
SimpleSaturatorStepByStepAudioProcessor::createParameterLayout() {
  std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      juce::ParameterID("drive", 1), "Drive",
      juce::NormalisableRange<float>(1.0f, 20.0f, 0.01f, 0.35f), 3.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      juce::ParameterID("dryWet", 1), "Dry/Wet",
      juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 1.0f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>(
      juce::ParameterID("output", 1), "Output",
      juce::NormalisableRange<float>(0.0f, 1.5f, 0.001f), 0.7f));
  params.push_back(std::make_unique<juce::AudioParameterChoice>(
      juce::ParameterID("saturationType", 1), "Saturation Type",
      juce::StringArray{"Tanh", "ArcTan"}, 0));

  return {params.begin(), params.end()};
}

float SimpleSaturatorStepByStepAudioProcessor::saturationTypeReturned(
    float x, int saturationType) {
  if (saturationType == 1)
    return (2.0f / juce::MathConstants<float>::pi) * std::atan(x);

  return std::tanh(x);
}

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() {
  return new SimpleSaturatorStepByStepAudioProcessor();
}
