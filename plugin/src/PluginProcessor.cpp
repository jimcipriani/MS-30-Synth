// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace ms30;

static const juce::StringArray wave1 { "Triangle", "Sawtooth", "Pulse", "Noise" },
    wave2 { "Sawtooth", "Square", "Narrow pulse", "Ring mod" },
    oct1 { "32'", "16'", "8'", "4'" }, oct2 { "16'", "8'", "4'", "2'" },
    lfoDivisions { "Off", "1 bar", "1/2", "1/4", "1/4 triplet", "1/8", "1/8 triplet", "1/16", "1/32" };
static const double lfoBeats[] = { 0, 4, 2, 1, 2.0 / 3, .5, 1.0 / 3, .25, .125 };

juce::String MS30Processor::reading(int knob, float v) {
    const auto& k = knobInfo[knob];
    auto time = [](float x) { const double s = .001 * std::pow(10000.0, (double) x); return s < 1 ? juce::String(juce::roundToInt(s * 1000)) + " ms" : juce::String(s, 1) + " s"; };
    auto signedSemi = [](double x, int places) { return (x >= 0 ? "+" : "") + juce::String(x, places) + " st"; };
    switch (k.reading) {
        case R_WAVE1: return wave1[juce::roundToInt(v * 3)];
        case R_WAVE2: return wave2[juce::roundToInt(v * 3)];
        case R_OCT1: return oct1[juce::roundToInt(v * 3)];
        case R_OCT2: return oct2[juce::roundToInt(v * 3)];
        case R_TEN: return juce::String(v * 10, 1);
        case R_SEMI: return signedSemi(v * 24 - 12, 1);
        case R_TUNE: return signedSemi(v * 4 - 2, 2);
        case R_TIME: return time(v);
        case R_DELAY: return v < .02f ? juce::String("None") : time(v);
        case R_HZ: { const double f = k.hzBase * std::pow(2.0, (double) v * k.hzOct); return f < 1000 ? (f < 10 ? juce::String(f, 1) : juce::String(juce::roundToInt(f))) + " Hz" : juce::String(f / 1000, 1) + " kHz"; }
        case R_SHAPE: return (v < .35f ? "Falling ramp " : v > .65f ? "Rising ramp " : "Triangle ") + juce::String(v * 10, 1);
    }
    return {};
}

juce::AudioProcessorValueTreeState::ParameterLayout MS30Processor::layout() {
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    for (int i = 0; i < NUM_KNOBS; ++i) {
        const auto& k = knobInfo[i];
        NormalisableRange<float> range(0.f, 1.f, k.steps ? 1.f / (float) k.steps : 0.f);
        l.add(std::make_unique<AudioParameterFloat>(ParameterID { k.id, 1 }, k.name, range, k.def,
              AudioParameterFloatAttributes().withStringFromValueFunction([i](float v, int) { return reading(i, v); })));
    }
    l.add(std::make_unique<AudioParameterBool>(ParameterID { "sync", 1 }, "Oscillator sync", false));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID { "sub", 1 }, "Sub oscillator", 0.f, 1.f, 0.f));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID { "drive", 1 }, "Drive", 0.f, 1.f, 0.f));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID { "drift", 1 }, "Analog drift", 0.f, 1.f, .25f));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID { "velocity", 1 }, "Velocity amount", 0.f, 1.f, .5f));
    l.add(std::make_unique<AudioParameterInt>(ParameterID { "bend", 1 }, "Bend range", 0, 12, 2));
    l.add(std::make_unique<AudioParameterChoice>(ParameterID { "priority", 1 }, "Note priority", StringArray { "Last", "Low", "High" }, 0));
    l.add(std::make_unique<AudioParameterBool>(ParameterID { "legato", 1 }, "Legato", false));
    l.add(std::make_unique<AudioParameterChoice>(ParameterID { "lfosync", 1 }, "LFO tempo sync", lfoDivisions, 0));
    return l;
}

MS30Processor::MS30Processor()
    : AudioProcessor(BusesProperties().withInput("Sidechain", juce::AudioChannelSet::stereo(), false)
                                      .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      params(*this, nullptr, "MS30", layout()) {
    for (int i = 0; i < NUM_KNOBS; ++i) raw[i] = params.getRawParameterValue(knobInfo[i].id);
    pSync = params.getRawParameterValue("sync"); pSub = params.getRawParameterValue("sub");
    pDrive = params.getRawParameterValue("drive"); pDrift = params.getRawParameterValue("drift");
    pVel = params.getRawParameterValue("velocity"); pBend = params.getRawParameterValue("bend");
    pPriority = params.getRawParameterValue("priority"); pLegato = params.getRawParameterValue("legato");
    pLfoSync = params.getRawParameterValue("lfosync");
    loadPreset(0);
}

bool MS30Processor::isBusesLayoutSupported(const BusesLayout& b) const {
    const auto out = b.getMainOutputChannelSet(), in = b.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return in.isDisabled() || in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

void MS30Processor::prepareToPlay(double sr, int block) {
    for (int i = 0; i < NUM_KNOBS; ++i) engine.knob[i] = raw[i]->load();
    engine.prepare(sr);
    side.assign((size_t) juce::jmax(block, 64), 0.f);
    mono.assign((size_t) juce::jmax(block, 64), 0.f);
    keyboard.reset();
    setLatencySamples(Engine::latencySamples());
}

void MS30Processor::handle(const juce::MidiMessage& m) {
    if (m.isNoteOn()) engine.noteOn(m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff()) engine.noteOff(m.getNoteNumber());
    else if (m.isPitchWheel()) engine.pitchBend((float) (m.getPitchWheelValue() - 8192) / 8192.f);
    else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    else if (m.isController()) {
        if (m.getControllerNumber() == 1) engine.modWheel((float) m.getControllerValue() / 127.f);
        else if (m.getControllerNumber() == 64) engine.sustain(m.getControllerValue() >= 64);
        else if (m.getControllerNumber() == 16) midiTouch = (float) m.getControllerValue() / 127.f * 10.f - 5.f;
    }
}

void MS30Processor::render(juce::AudioBuffer<float>& buffer, const float* ext, int start, int num) {
    // hosts may hand over longer blocks than promised, so work through them in pieces
    while (num > 0) {
        const int n = juce::jmin(num, (int) mono.size());
        engine.process(mono.data(), ext ? ext + start : nullptr, n);
        auto out = getBusBuffer(buffer, false, 0);
        for (int c = 0; c < out.getNumChannels(); ++c) out.copyFrom(c, start, mono.data(), n);
        int pos = scopePos.load(std::memory_order_relaxed);
        for (int i = 0; i < n; ++i) { scope[pos].store(mono[(size_t) i], std::memory_order_relaxed); pos = (pos + 1) % scopeSize; }
        scopePos.store(pos, std::memory_order_relaxed);
        start += n; num -= n;
    }
}

void MS30Processor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    keyboard.processNextMidiBuffer(midi, 0, n, true);

    // the sidechain shares the buffer with the output, so copy it before writing
    const float* ext = nullptr;
    if (getBusCount(true) > 0 && getChannelCountOfBus(true, 0) > 0) {
        auto in = getBusBuffer(buffer, true, 0);
        if ((int) side.size() < n) side.resize((size_t) n);   // only if the host breaks its promise
        for (int i = 0; i < n; ++i) {
            float s = 0;
            for (int c = 0; c < in.getNumChannels(); ++c) s += in.getSample(c, i);
            side[(size_t) i] = s / (float) in.getNumChannels();
        }
        ext = side.data();
    }

    for (int i = 0; i < NUM_KNOBS; ++i) engine.knob[i].store(raw[i]->load(), std::memory_order_relaxed);
    auto& x = engine.extra;
    x.sync = pSync->load() > .5f; x.sub = pSub->load(); x.drive = pDrive->load(); x.drift = pDrift->load();
    x.velocity = pVel->load(); x.bendRange = pBend->load(); x.priority = juce::roundToInt(pPriority->load());
    x.legato = pLegato->load() > .5f;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
            if (auto bpm = pos->getBpm()) hostBpm = *bpm;
    const int div = juce::jlimit(0, 8, juce::roundToInt(pLfoSync->load()));
    x.lfoSyncHz = div ? (float) (hostBpm / 60.0 / lfoBeats[div]) : 0.f;
    engine.touchStrip(touched.load() ? touch.load() : midiTouch, touched.load());

    int done = 0;
    for (const auto meta : midi) {
        const int at = juce::jlimit(done, n, meta.samplePosition);
        render(buffer, ext, done, at - done);
        done = at;
        handle(meta.getMessage());
    }
    render(buffer, ext, done, n - done);
    midi.clear();
}

void MS30Processor::setPatch(int input, int output) {
    if (juce::isPositiveAndBelow(input, (int) NUM_IN)) engine.patch[input] = juce::isPositiveAndBelow(output, (int) NUM_OUT) ? output : -1;
}

void MS30Processor::loadPreset(int index) {
    if (!juce::isPositiveAndBelow(index, numPresets)) return;
    program = index;
    const auto& p = presets[index];
    float v[NUM_KNOBS];
    for (int i = 0; i < NUM_KNOBS; ++i) v[i] = knobInfo[i].def;
    for (int i = 0; i < p.nk; ++i) v[p.k[i].knob] = p.k[i].value;
    for (int i = 0; i < NUM_KNOBS; ++i) params.getParameter(knobInfo[i].id)->setValueNotifyingHost(v[i]);
    auto set = [this](const char* id, float value) { auto* q = params.getParameter(id); q->setValueNotifyingHost(q->convertTo0to1(value)); };
    set("sub", p.x.sub); set("drive", p.x.drive); set("drift", p.x.drift);
    set("lfosync", (float) p.x.lfo); set("sync", p.x.sync ? 1.f : 0.f); set("legato", p.x.legato ? 1.f : 0.f);
    for (int i = 0; i < NUM_IN; ++i) engine.patch[i] = -1;
    for (int i = 0; i < p.nc; ++i) setPatch(p.c[i].in, p.c[i].out);
}

void MS30Processor::setCurrentProgram(int i) { if (i != program) loadPreset(i); }

void MS30Processor::getStateInformation(juce::MemoryBlock& data) {
    auto state = params.copyState();
    juce::StringArray cables;
    for (int i = 0; i < NUM_IN; ++i) cables.add(juce::String(engine.patch[i].load()));
    state.setProperty("cables", cables.joinIntoString(","), nullptr);
    state.setProperty("program", program, nullptr);
    state.setProperty("keysBase", keysBase.load(), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary(*xml, data);
}

void MS30Processor::setStateInformation(const void* data, int size) {
    auto xml = getXmlFromBinary(data, size);
    if (xml == nullptr || !xml->hasTagName(params.state.getType())) return;
    auto state = juce::ValueTree::fromXml(*xml);
    auto cables = juce::StringArray::fromTokens(state.getProperty("cables").toString(), ",", "");
    program = juce::jlimit(0, numPresets - 1, (int) state.getProperty("program", 0));
    keysBase = juce::jlimit(12, 84, (int) state.getProperty("keysBase", defaultKeysBase)) / 12 * 12;
    params.replaceState(state);
    for (int i = 0; i < NUM_IN; ++i) setPatch(i, i < cables.size() ? cables[i].getIntValue() : -1);
}

juce::AudioProcessorEditor* MS30Processor::createEditor() { return new MS30Editor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MS30Processor(); }
