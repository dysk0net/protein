#pragma once
#include <JuceHeader.h>
class ProteinProcessor final : public juce::AudioProcessor {
public:
    ProteinProcessor();
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "protein"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Init"; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::AudioProcessorValueTreeState parameters;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameters();
    struct Voice { int note=-1; double phase1=0,phase2=0, env=0; bool gate=false; float velocity=0; float lp=0; };
    std::array<Voice,8> voices{};
    double sampleRateHz=44100.0;
    uint64_t age=0;
    std::array<uint64_t,8> voiceAges{};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ProteinProcessor)
};
