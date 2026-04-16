#include "PluginEditor.h"

SimpleSaturatorStepByStepAudioProcessorEditor::SimpleSaturatorStepByStepAudioProcessorEditor(
    SimpleSaturatorStepByStepAudioProcessor& p)
    : AudioProcessorEditor(&p), genericEditor(p)
{
    addAndMakeVisible(genericEditor);
    setSize(440, 300);
}

void SimpleSaturatorStepByStepAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black);
}

void SimpleSaturatorStepByStepAudioProcessorEditor::resized()
{
    genericEditor.setBounds(getLocalBounds().reduced(10));
}

