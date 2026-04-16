#pragma once

#include <JuceHeader.h>

class SimpleSaturatorStepByStepAudioProcessorEditor;

class SimpleSaturatorStepByStepAudioProcessor : public juce::AudioProcessor
{
public:
    SimpleSaturatorStepByStepAudioProcessor();
    ~SimpleSaturatorStepByStepAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

#ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
#endif

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    
    // OUR FUNCTIONS SET HERE
    juce::AudioProcessorValueTreeState apvts;

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Step functions (kept separate for live coding / teaching).
    void updateTargetsFromParameters();
    void copyDrySignal(const juce::AudioBuffer<float>& input, juce::AudioBuffer<float>& dryCopy);
    void processWetPath(juce::AudioBuffer<float>& buffer);
    static float saturateSample(float x, float drive);
    void blendDryWet(juce::AudioBuffer<float>& wetBuffer, const juce::AudioBuffer<float>& dryCopy);

    juce::SmoothedValue<float> driveSmoothed;
    juce::SmoothedValue<float> dryWetSmoothed;
    juce::SmoothedValue<float> outputSmoothed;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SimpleSaturatorStepByStepAudioProcessor)
};

