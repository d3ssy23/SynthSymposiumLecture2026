#include "PluginProcessor.h"
#include "PluginEditor.h"

SimpleSaturatorStepByStepAudioProcessor::SimpleSaturatorStepByStepAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(BusesProperties()
                     #if !JucePlugin_IsMidiEffect
                      #if !JucePlugin_IsSynth
                       .withInput("Input", juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                     ),
#endif
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

const juce::String SimpleSaturatorStepByStepAudioProcessor::getName() const { return JucePlugin_Name; }
bool SimpleSaturatorStepByStepAudioProcessor::acceptsMidi() const { return false; }
bool SimpleSaturatorStepByStepAudioProcessor::producesMidi() const { return false; }
bool SimpleSaturatorStepByStepAudioProcessor::isMidiEffect() const { return false; }
double SimpleSaturatorStepByStepAudioProcessor::getTailLengthSeconds() const { return 0.0; }
int SimpleSaturatorStepByStepAudioProcessor::getNumPrograms() { return 1; }
int SimpleSaturatorStepByStepAudioProcessor::getCurrentProgram() { return 0; }
void SimpleSaturatorStepByStepAudioProcessor::setCurrentProgram(int) {}
const juce::String SimpleSaturatorStepByStepAudioProcessor::getProgramName(int) { return {}; }
void SimpleSaturatorStepByStepAudioProcessor::changeProgramName(int, const juce::String&) {}

void SimpleSaturatorStepByStepAudioProcessor::prepareToPlay(double sampleRate, int)
{
    // Short smoothing for musical, click-free live knob moves.
    constexpr double smoothingSeconds = 0.03;
    driveSmoothed.reset(sampleRate, smoothingSeconds);
    dryWetSmoothed.reset(sampleRate, smoothingSeconds);
    outputSmoothed.reset(sampleRate, smoothingSeconds);

    driveSmoothed.setCurrentAndTargetValue(apvts.getRawParameterValue("drive")->load());
    dryWetSmoothed.setCurrentAndTargetValue(apvts.getRawParameterValue("dryWet")->load());
    outputSmoothed.setCurrentAndTargetValue(apvts.getRawParameterValue("output")->load());
}

void SimpleSaturatorStepByStepAudioProcessor::releaseResources() {}

#ifndef JucePlugin_PreferredChannelConfigurations
bool SimpleSaturatorStepByStepAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

   #if !JucePlugin_IsSynth
    if (layouts.getMainInputChannelSet() != layouts.getMainOutputChannelSet())
        return false;
   #endif

    return true;
}
#endif

void SimpleSaturatorStepByStepAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                                           juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // Step 1: refresh target values from parameter tree.
    updateTargetsFromParameters();

    // Step 2: store untouched signal for later dry/wet blend.
    juce::AudioBuffer<float> dryCopy;
    copyDrySignal(buffer, dryCopy);

    // Step 3: process wet signal (nonlinearity + output gain).
    processWetPath(buffer);

    // Step 4: blend dry and wet paths.
    blendDryWet(buffer, dryCopy);
}

void SimpleSaturatorStepByStepAudioProcessor::updateTargetsFromParameters()
{
    driveSmoothed.setTargetValue(apvts.getRawParameterValue("drive")->load());
    dryWetSmoothed.setTargetValue(apvts.getRawParameterValue("dryWet")->load());
    outputSmoothed.setTargetValue(apvts.getRawParameterValue("output")->load());
}

void SimpleSaturatorStepByStepAudioProcessor::copyDrySignal(const juce::AudioBuffer<float>& input,
                                                            juce::AudioBuffer<float>& dryCopy)
{
    dryCopy.makeCopyOf(input);
}

void SimpleSaturatorStepByStepAudioProcessor::processWetPath(juce::AudioBuffer<float>& buffer)
{
    const int channels = buffer.getNumChannels();
    const int samples = buffer.getNumSamples();

    for (int s = 0; s < samples; ++s)
    {
        const float drive = driveSmoothed.getNextValue();
        const float output = outputSmoothed.getNextValue();

        for (int ch = 0; ch < channels; ++ch)
        {
            const float x = buffer.getSample(ch, s);
            const float saturated = saturateSample(x, drive);
            buffer.setSample(ch, s, saturated * output);
        }
    }
}

float SimpleSaturatorStepByStepAudioProcessor::saturateSample(float x, float drive)
{
    // Minimal soft saturation equation for teaching:
    // y = tanh(drive * x)
    return std::tanh(drive * x);
}

void SimpleSaturatorStepByStepAudioProcessor::blendDryWet(juce::AudioBuffer<float>& wetBuffer,
                                                          const juce::AudioBuffer<float>& dryCopy)
{
    const float wet = dryWetSmoothed.getNextValue();
    const float dry = 1.0f - wet;

    wetBuffer.applyGain(wet);
    for (int ch = 0; ch < wetBuffer.getNumChannels(); ++ch)
        wetBuffer.addFrom(ch, 0, dryCopy, ch, 0, wetBuffer.getNumSamples(), dry);
}

bool SimpleSaturatorStepByStepAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* SimpleSaturatorStepByStepAudioProcessor::createEditor()
{
    return new SimpleSaturatorStepByStepAudioProcessorEditor(*this);
}

void SimpleSaturatorStepByStepAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void SimpleSaturatorStepByStepAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessorValueTreeState::ParameterLayout
SimpleSaturatorStepByStepAudioProcessor::createParameterLayout()
{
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

    return { params.begin(), params.end() };
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SimpleSaturatorStepByStepAudioProcessor();
}

