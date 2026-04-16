#include "PluginProcessor.h"
#include "PluginEditor.h"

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
#endif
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

void SimpleSaturatorAudioProcessor::prepareToPlay(double sampleRate, int) {
  // SmoothedValue avoids zipper noise when moving knobs quickly.
  // For teaching: we use a short time constant so the effect is audible but
  // clean.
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
}

void SimpleSaturatorAudioProcessor::releaseResources() {}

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

  // Step 1: Read current target values from APVTS parameters.
  driveSmoothed.setTargetValue(apvts.getRawParameterValue("drive")->load());
  dryWetSmoothed.setTargetValue(apvts.getRawParameterValue("dryWet")->load());
  outputSmoothed.setTargetValue(apvts.getRawParameterValue("output")->load());

  // Step 2: Make a dry copy for the parallel dry/wet blend.
  juce::AudioBuffer<float> dryBuffer;
  dryBuffer.makeCopyOf(buffer);

  const int numChannels = buffer.getNumChannels();
  const int numSamples = buffer.getNumSamples();

  // Step 3: Wet path = simple tanh saturator.
  // y = tanh(drive * x), then output gain.
  for (int sample = 0; sample < numSamples; ++sample) {
    const float drive = driveSmoothed.getNextValue();
    const float output = outputSmoothed.getNextValue();

    for (int ch = 0; ch < numChannels; ++ch) {
      const float x = buffer.getSample(ch, sample);
      const float y = std::tanh(drive * x);
      buffer.setSample(ch, sample, y * output);
    }
  }

  // Step 4: Blend wet path with original dry signal.
  const float wet = dryWetSmoothed.getNextValue();
  const float dry = 1.0f - wet;

  buffer.applyGain(wet);
  for (int ch = 0; ch < numChannels; ++ch)
    buffer.addFrom(ch, 0, dryBuffer, ch, 0, numSamples, dry);
}

bool SimpleSaturatorAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor *SimpleSaturatorAudioProcessor::createEditor() {
  return new SimpleSaturatorAudioProcessorEditor(*this);
}

void SimpleSaturatorAudioProcessor::getStateInformation(
    juce::MemoryBlock &destData) {
  auto state = apvts.copyState();
  std::unique_ptr<juce::XmlElement> xml(state.createXml());
  copyXmlToBinary(*xml, destData);
}

void SimpleSaturatorAudioProcessor::setStateInformation(const void *data,
                                                        int sizeInBytes) {
  std::unique_ptr<juce::XmlElement> xmlState(
      getXmlFromBinary(data, sizeInBytes));
  if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
    apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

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

  return {params.begin(), params.end()};
}

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() {
  return new SimpleSaturatorAudioProcessor();
}
