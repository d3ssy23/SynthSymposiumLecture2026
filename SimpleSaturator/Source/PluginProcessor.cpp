#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

SimpleSaturatorAudioProcessor::SimpleSaturatorAudioProcessor()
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
#endif // Step 4: add apvts to the initializer list with the
       // createParameterLayout function
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout()) {
}

const juce::String SimpleSaturatorAudioProcessor::getName() const {
  return JucePlugin_Name;
}

bool SimpleSaturatorAudioProcessor::acceptsMidi() const { return false; }
bool SimpleSaturatorAudioProcessor::producesMidi() const { return false; }
bool SimpleSaturatorAudioProcessor::isMidiEffect() const { return false; }
double SimpleSaturatorAudioProcessor::getTailLengthSeconds() const {
  return 0.0;
}

int SimpleSaturatorAudioProcessor::getNumPrograms() { return 1; }
int SimpleSaturatorAudioProcessor::getCurrentProgram() { return 0; }
void SimpleSaturatorAudioProcessor::setCurrentProgram(int) {}
const juce::String SimpleSaturatorAudioProcessor::getProgramName(int) {
  return {};
}
void SimpleSaturatorAudioProcessor::changeProgramName(int,
                                                      const juce::String &) {}

void SimpleSaturatorAudioProcessor::prepareToPlay(double sampleRate,
                                                  int samplesPerBlock) {
  // STEP 5: prepare the plugin for playback (ProcessSpec) and set the smoothing
  // values
  //  SmoothedValue avoids zipper noise when moving knobs quickly.
  const double smoothingSeconds = 0.03;
  driveSmoothed.reset(sampleRate, smoothingSeconds);
  dryWetSmoothed.reset(sampleRate, smoothingSeconds);
  outputSmoothed.reset(sampleRate, smoothingSeconds);

  driveSmoothed.setCurrentAndTargetValue(
      apvts.getRawParameterValue("drive")->load());
  dryWetSmoothed.setCurrentAndTargetValue(
      apvts.getRawParameterValue("dryWet")->load());
  outputSmoothed.setCurrentAndTargetValue(
      apvts.getRawParameterValue("output")->load());

  juce::dsp::ProcessSpec spec;
  spec.sampleRate = sampleRate;
  spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
  spec.numChannels = static_cast<juce::uint32>(getMainBusNumOutputChannels());

  driveGain.prepare(spec);
  saturator.prepare(spec);
  outputGain.prepare(spec);
  dryWetMixer.prepare(spec);

  // STEP 6: set the function to use for the saturator and the dry wet mixer
  saturator.functionToUse = [](float x) {
    return saturationTypeReturned(x, 0);
  };
  dryWetMixer.setMixingRule(juce::dsp::DryWetMixingRule::linear);
  driveGain.setRampDurationSeconds(0.03);
  outputGain.setRampDurationSeconds(0.03);

  driveGain.setGainLinear(driveSmoothed.getCurrentValue());
  outputGain.setGainLinear(outputSmoothed.getCurrentValue());
  dryWetMixer.setWetMixProportion(dryWetSmoothed.getCurrentValue());
}

void SimpleSaturatorAudioProcessor::releaseResources() {
  // STEP 7: release the resources when the plugin is stopped
  driveGain.reset();
  saturator.reset();
  outputGain.reset();
  dryWetMixer.reset();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool SimpleSaturatorAudioProcessor::isBusesLayoutSupported(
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

void SimpleSaturatorAudioProcessor::processBlock(
    juce::AudioBuffer<float> &buffer, juce::MidiBuffer &) {
  juce::ScopedNoDenormals noDenormals;

  for (int channel = getTotalNumInputChannels();
       channel < getTotalNumOutputChannels(); ++channel)
    buffer.clear(channel, 0, buffer.getNumSamples());

  // Step 8: Read current target values from APVTS parameters in process block.
  driveSmoothed.setTargetValue(apvts.getRawParameterValue("drive")->load());
  dryWetSmoothed.setTargetValue(apvts.getRawParameterValue("dryWet")->load());
  outputSmoothed.setTargetValue(apvts.getRawParameterValue("output")->load());
  currentSaturationType = juce::jlimit(
      0, 1,
      static_cast<int>(
          std::lround(apvts.getRawParameterValue("saturationType")->load())));
  saturator.functionToUse =
      (currentSaturationType == 1)
          ? [](float x) { return saturationTypeReturned(x, 1); }
          : [](float x) { return saturationTypeReturned(x, 0); };

  // STEP 9: process the audio block and create a context for it
  auto block = juce::dsp::AudioBlock<float>(buffer);
  const auto numSamples = static_cast<int>(block.getNumSamples());
  const float driveValue = driveSmoothed.skip(numSamples);
  const float outputValue = outputSmoothed.skip(numSamples);
  const float dryWetValue = dryWetSmoothed.skip(numSamples);

  driveGain.setGainLinear(driveValue);
  outputGain.setGainLinear(outputValue);
  dryWetMixer.setWetMixProportion(dryWetValue);

  dryWetMixer.pushDrySamples(block);

  juce::dsp::ProcessContextReplacing<float> context(block);
  driveGain.process(context);
  saturator.process(context);
  outputGain.process(context);
  dryWetMixer.mixWetSamples(block);
}

bool SimpleSaturatorAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor *SimpleSaturatorAudioProcessor::createEditor() {
  // return new SimpleSaturatorAudioProcessorEditor(*this);

  // STEP 10: return the generic editor instead of the custom editor
  return new juce::GenericAudioProcessorEditor(*this);
}

void SimpleSaturatorAudioProcessor::getStateInformation(
    juce::MemoryBlock &destData) {
  // STEP 11: get the state of the plugin and save it to the memory block
  auto state = apvts.copyState();
  std::unique_ptr<juce::XmlElement> xml(state.createXml());
  copyXmlToBinary(*xml, destData);
}

void SimpleSaturatorAudioProcessor::setStateInformation(const void *data,
                                                        int sizeInBytes) {

  // STEP 12: get the state of the plugin and load it from the memory block
  std::unique_ptr<juce::XmlElement> xmlState(
      getXmlFromBinary(data, sizeInBytes));
  if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
    apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

// STEP 3: create the parameter layout for the APVTS
juce::AudioProcessorValueTreeState::ParameterLayout
SimpleSaturatorAudioProcessor::createParameterLayout() {
  std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

  // Our 3 knobs functionalities added to the APVTS:
  // 1) Drive  2) Dry/Wet  3) Output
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

float SimpleSaturatorAudioProcessor::saturationTypeReturned(float x,
                                                            int saturationType) {
  if (saturationType == 1)
    return (2.0f / juce::MathConstants<float>::pi) * std::atan(x);

  return std::tanh(x);
}

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() {
  return new SimpleSaturatorAudioProcessor();
}
