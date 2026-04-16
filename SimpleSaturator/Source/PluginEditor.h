#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class SimpleSaturatorAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit SimpleSaturatorAudioProcessorEditor(SimpleSaturatorAudioProcessor&);
    ~SimpleSaturatorAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    // We still use JUCE Generic GUI for the workshop simplicity:
    // it auto-creates controls from APVTS parameters.
    juce::GenericAudioProcessorEditor genericEditor;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SimpleSaturatorAudioProcessorEditor)
};

