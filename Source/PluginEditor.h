#pragma once
#include "PluginProcessor.h"
class ProteinEditor final : public juce::AudioProcessorEditor {
public:
 explicit ProteinEditor(ProteinProcessor&);
 void paint(juce::Graphics&) override;
 void resized() override;
private:
 ProteinProcessor& processor;
 bool dark=false;
 juce::TextButton theme{"DARK / LIGHT"};
 juce::Label title,subtitle,disclaimer;
 std::array<juce::Slider,8> knobs;
 std::array<juce::Label,8> knobLabels;
 std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>,8> attachments;
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ProteinEditor)
};
