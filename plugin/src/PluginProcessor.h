// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "panel_data.h"

class MS30Processor : public juce::AudioProcessor {
public:
    MS30Processor();

    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "MS-30 Synth"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 30.0; }
    int getNumPrograms() override { return ms30::numPresets; }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override { return juce::isPositiveAndBelow(i, ms30::numPresets) ? juce::String(ms30::categoryOf(i)) + ": " + ms30::presets[i].name : juce::String(); }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    static juce::String reading(int knob, float value);
    void loadPreset(int);
    void setPatch(int input, int output);        // output -1 removes the cable

    juce::AudioProcessorValueTreeState params;
    juce::MidiKeyboardState keyboard;
    ms30::Engine engine;
    std::atomic<float> touch { 0 };
    std::atomic<bool> touched { false };
    static constexpr int defaultKeysBase = 36;
    std::atomic<int> keysBase { defaultKeysBase };   // lowest C on the drawn keyboard, saved with the project
    int editorWidth = 0;                         // remembered while the plugin is open

    // last part of the output, for the little screen
    static constexpr int scopeSize = 2048;
    std::atomic<float> scope[scopeSize] {};
    std::atomic<int> scopePos { 0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handle(const juce::MidiMessage&);
    void render(juce::AudioBuffer<float>&, const float* ext, int start, int num);

    std::atomic<float>* raw[ms30::NUM_KNOBS] {};
    std::atomic<float> *pSync, *pSub, *pDrive, *pDrift, *pVel, *pBend, *pPriority, *pLegato, *pLfoSync;
    std::vector<float> side, mono;
    double hostBpm = 120;
    int program = 0;
    float midiTouch = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MS30Processor)
};
