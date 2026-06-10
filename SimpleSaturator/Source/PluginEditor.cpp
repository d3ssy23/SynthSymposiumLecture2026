#include "PluginEditor.h"

SimpleSaturatorAudioProcessorEditor::SimpleSaturatorAudioProcessorEditor(
    SimpleSaturatorAudioProcessor &p)
    : AudioProcessorEditor(&p)
//, genericEditor(p)
{
  // addAndMakeVisible(genericEditor);

  // Give a clean default window size for AudioPluginHost and Standalone runs.
  setSize(420, 150);
}

void SimpleSaturatorAudioProcessorEditor::paint(juce::Graphics &g) {}

void SimpleSaturatorAudioProcessorEditor::resized() {
  // genericEditor.setBounds(getLocalBounds());
}
