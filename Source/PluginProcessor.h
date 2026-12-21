#pragma once
#include <JuceHeader.h>
#include <array>
#include <cstdint>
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
    double getTailLengthSeconds() const override { return 6.0; }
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
    struct Layer {
        double phase1 = 0, phase2 = 0;
        double lp = 0, bp = 0;
    };
    enum class Stage { off, attack, decay, sustain, release };
    struct Voice {
        int note = -1;
        bool held = false;
        float velocity = 0;
        double envelope = 0;
        double releaseStep = 0;
        Stage stage = Stage::off;
        std::array<Layer, 4> layers{};
    };
    std::array<Voice, 8> voices{};
    std::array<uint64_t, 8> voiceAges{};
    double sampleRateHz = 44100.0;
    uint64_t age = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ProteinProcessor)
};
