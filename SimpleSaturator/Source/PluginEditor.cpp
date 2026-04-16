#include "PluginEditor.h"

SimpleSaturatorAudioProcessorEditor::SimpleSaturatorAudioProcessorEditor(
    SimpleSaturatorAudioProcessor &p)
    : AudioProcessorEditor(&p), genericEditor(p) {
  addAndMakeVisible(genericEditor);

  // Give a clean default window size for AudioPluginHost and Standalone runs.
  setSize(420, 280);
}

void SimpleSaturatorAudioProcessorEditor::paint(juce::Graphics &g) {
  g.fillAll(juce::Colours::lime);
}

void SimpleSaturatorAudioProcessorEditor::resized() {
  genericEditor.setBounds(getLocalBounds().reduced(10));
}
