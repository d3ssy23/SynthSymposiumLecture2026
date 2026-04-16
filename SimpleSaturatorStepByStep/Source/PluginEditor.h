#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class SimpleSaturatorStepByStepAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit SimpleSaturatorStepByStepAudioProcessorEditor(SimpleSaturatorStepByStepAudioProcessor&);
    ~SimpleSaturatorStepByStepAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    juce::GenericAudioProcessorEditor genericEditor;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SimpleSaturatorStepByStepAudioProcessorEditor)
};

