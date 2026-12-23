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
    // A scene switch lays a whole sound over the parameters. The host is not told, so its automation lanes keep running: a lane (or a knob) that moves takes its parameter back.
    float get (int i) const { const float r = val[i] != nullptr ? val[i]->load() : table()[(size_t) i].def; return ovOn[i].load() && r == ovAt[i].load() ? ov[i].load() : r; }
    void take (int i) { ovOn[i] = false; }
    std::atomic<float> ov[NP] {}, ovAt[NP] {}; std::atomic<bool> ovOn[NP] {}; std::atomic<int> sceneHit { 0 }; std::atomic<bool> sceneSync { true };
    void setProject (const std::string&); std::string project() const { return proj; } void nameScene();   // message thread
    // window to audio
    juce::MidiKeyboardState keys; std::atomic<float> uiWheel { -1 }, uiBend { 0 }; std::atomic<bool> uiBendNew { false }, uiPanic { false }, snapWanted { true }; 
    Live snap; juce::SpinLock snapLock; std::atomic<double> rate { 48000 };
    juce::String soundName { "Purr Piano" }; int soundId = 0; bool edited = false; int editorW = 0;   // message thread
private:
    std::string proj; Project pj; juce::SpinLock projLock; float scVal[SCENES][NP] {}; bool scOk[SCENES] {}; Riff melBuf[MELS][MELN] {}; int melCnt[MELS] {}; std::atomic<bool> melNew { false }; int lastScene = 0;
    Engine engine; std::vector<Engine::Ev> ev; juce::AudioProcessorValueTreeState apvts;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Processor)
};
}
