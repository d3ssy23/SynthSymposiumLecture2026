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
    static float saturationTypeReturned(float x, int saturationType);

    // Step functions (kept separate for live coding / teaching).
    void updateTargetsFromParameters();
    void processWetPath(juce::dsp::AudioBlock<float>& block);
    void blendDryWet(juce::dsp::AudioBlock<float>& block);

    juce::dsp::Gain<float> driveGain;
    juce::dsp::WaveShaper<float> saturator;
    juce::dsp::Gain<float> outputGain;
    juce::dsp::DryWetMixer<float> dryWetMixer;

    juce::SmoothedValue<float> driveSmoothed;
    juce::SmoothedValue<float> dryWetSmoothed;
    juce::SmoothedValue<float> outputSmoothed;
    int currentSaturationType = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SimpleSaturatorStepByStepAudioProcessor)
};

