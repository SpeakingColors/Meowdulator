// JUCE shell: hosts the shared engine (core/) and the shared window (ui/). No network, no telemetry.
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "../ui/Ui.h"
namespace meowd
{
class Processor : public juce::AudioProcessor
{
public:
    Processor();
    void prepareToPlay (double, int) override; void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Meowdulator"; } bool acceptsMidi() const override { return true; } bool supportsMPE() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 8; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const juce::String getProgramName (int) override { return {}; } void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override; void setStateInformation (const void*, int) override;
    juce::RangedAudioParameter* par[NP] {}; std::atomic<float>* val[NP] {};
    float get (int i) const { return val[i] != nullptr ? val[i]->load() : table()[(size_t) i].def; }
    // window to audio
    juce::MidiKeyboardState keys; std::atomic<float> uiWheel { -1 }, uiBend { 0 }; std::atomic<bool> uiBendNew { false }, uiPanic { false }, snapWanted { true }; std::atomic<int> uiDemo { -1 };
    Live snap; juce::SpinLock snapLock; std::atomic<double> rate { 48000 };
    juce::String soundName { "Purr Piano" }; int soundId = 0; bool edited = false; int editorW = 0;   // message thread
private:
    Engine engine; std::vector<Engine::Ev> ev; juce::AudioProcessorValueTreeState apvts;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Processor)
};
}
