// Loads the built VST3 as a DAW would and checks notes, parameters, presets and saved state.
#include <juce_audio_utils/juce_audio_utils.h>
#include <cstdio>
using namespace juce;
static int fails = 0;
static void check(bool ok, const String& w) { printf("%s  %s\n", ok ? "PASS" : "FAIL", w.toRawUTF8()); fails += !ok; }
static float runFor(AudioPluginInstance& p, MidiBuffer first, double sec, int block, bool* finite = nullptr) {
    AudioBuffer<float> b(jmax(p.getTotalNumInputChannels(), p.getTotalNumOutputChannels()), block);
    double sum = 0; int count = 0;
    for (int done = 0; done < sec * 48000; done += block) {
        b.clear(); MidiBuffer m; if (done == 0) m = first;
        p.processBlock(b, m);
        for (int i = 0; i < block; ++i) { const float v = b.getSample(0, i); sum += (double) v * v; ++count; if (finite && !std::isfinite(v)) *finite = false; }
    }
    return (float) std::sqrt(sum / count);
}
int main(int, char** argv) {
    ScopedJuceInitialiser_GUI gui;
    VST3PluginFormat format;
    OwnedArray<PluginDescription> found;
    format.findAllTypesForFile(found, argv[1]);
    check(found.size() == 1, "the VST3 is found");
    if (found.isEmpty()) return 1;
    check(found[0]->isInstrument, "it reports itself as an instrument: " + found[0]->name);
    String err;
    auto p = format.createInstanceFromDescription(*found[0], 48000, 512, err);
    check(p != nullptr, "it loads " + err);
    if (!p) return 1;
    p->prepareToPlay(48000, 512);
    printf("      %d parameters, %d programs, latency %d samples\n", p->getParameters().size(), p->getNumPrograms(), p->getLatencySamples());
    check(p->getParameters().size() >= 45, "knobs and settings are there to automate");
    MidiBuffer on, off; on.addEvent(MidiMessage::noteOn(1, 57, 0.9f), 100); off.addEvent(MidiMessage::noteOff(1, 57), 0);
    check(runFor(*p, {}, .5, 512) < 1e-4f, "silent before a note");
    check(runFor(*p, on, 1.0, 512) > .03f, "a MIDI note makes sound");
    runFor(*p, off, 1.5, 512);
    check(runFor(*p, {}, .5, 512) < 1e-3f, "silent after release");
    bool finite = true;
    for (int block : { 1, 17, 64, 512 }) { check(runFor(*p, on, .3, block, &finite) > .02f, "block size " + String(block)); runFor(*p, off, 1.0, 512); }
    check(finite, "no broken numbers");
    AudioProcessorParameter* vol = nullptr;
    for (auto* q : p->getParameters()) if (q->getName(64) == "Volume") vol = q;
    check(vol != nullptr, "Volume parameter found");
    if (vol) {
        vol->setValue(0.f); runFor(*p, {}, .2, 512);
        runFor(*p, on, .3, 512); check(runFor(*p, {}, .3, 512) < 1e-3f, "automation: volume at zero is silent"); runFor(*p, off, 1.0, 512);
        vol->setValue(0.5f); MemoryBlock state; p->getStateInformation(state);
        vol->setValue(0.9f); runFor(*p, {}, .1, 512);
        p->setStateInformation(state.getData(), (int) state.getSize()); runFor(*p, {}, .1, 512);
        check(std::abs(vol->getValue() - .5f) < .01f, "saved settings come back");
        auto q = format.createInstanceFromDescription(*found[0], 48000, 512, err);
        if (q) { q->prepareToPlay(48000, 512); q->setStateInformation(state.getData(), (int) state.getSize()); MemoryBlock again; q->getStateInformation(again);
                 check(again == state, "a second copy loads the same state, cables included"); q->releaseResources(); }
    }
    for (int i = 0; i < p->getNumPrograms(); ++i) { p->setCurrentProgram(i); runFor(*p, {}, .1, 512); const float r = runFor(*p, on, .6, 512, &finite); runFor(*p, off, .5, 512);
        printf("      program %-20s level %.3f\n", p->getProgramName(i).toRawUTF8(), r); }
    check(finite, "all programs run");
    p->releaseResources();
    printf("%d failed\n", fails);
    return fails ? 1 : 0;
}
