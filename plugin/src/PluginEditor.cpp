// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginEditor.h"
#include "BinaryData.h"

using namespace ms30;
using juce::Colour;
using P = juce::Point<float>;

static const Colour surround(0xff131415), bar(0xff1c1d1f), edge(0xff34363a), letters(0xffd3d5d8), quiet(0xff96999e), lit(0xffff9a78);
static const juce::uint32 cableTones[] = { 0xfff0f0ee, 0xff8f9296, 0xff5f6267, 0xffc3c5c8 };
static float X(float x) { return x + 200.f; }
static float Y(float y) { return 62.5f - y; }
static P jackPos(int j) { return { X(jackInfo[j].x), Y(jackInfo[j].y) }; }
static int jackFor(bool input, int index) {
    for (int j = 0; j < NUM_IN + NUM_OUT; ++j) if (jackInfo[j].input == input && jackInfo[j].index == index) return j;
    return 0;
}

PanelView::PanelView(MS30Processor& p) : proc(p) {
    face = juce::ImageFileFormat::loadFrom(BinaryData::face_jpg, (size_t) BinaryData::face_jpgSize);
    startTimerHz(30); setTitle("MS-30 front panel");
}

float PanelView::value(int i) const { return proc.params.getRawParameterValue(knobInfo[i].id)->load(); }
void PanelView::set(int i, float v) {
    v = juce::jlimit(0.f, 1.f, v);
    if (knobInfo[i].steps) v = std::round(v * (float) knobInfo[i].steps) / (float) knobInfo[i].steps;
    proc.params.getParameter(knobInfo[i].id)->setValueNotifyingHost(v);
}

juce::Path PanelView::cable(P a, P b) const {
    const float m = juce::jmin(26.f, 8.f + a.getDistanceFrom(b) * .22f), o = std::abs(b.x - a.x) < 14 ? 9.f : 0.f;
    juce::Path p;
    p.startNewSubPath(a);
    p.cubicTo(a.x + (b.x - a.x) * .15f + o, a.y + m, b.x - (b.x - a.x) * .15f + o, b.y + m * (o > 0 ? .5f : 1.f), b.x, b.y);
    return p;
}

// a soft round glow
static void glow(juce::Graphics& g, P c, float r, Colour col, float strength) {
    g.setGradientFill(juce::ColourGradient(col.withAlpha(strength), c, col.withAlpha(0.f), c.translated(r, 0), true));
    g.fillEllipse(c.x - r, c.y - r, 2 * r, 2 * r);
}
static void disc(juce::Graphics& g, P c, float r) { g.fillEllipse(c.x - r, c.y - r, 2 * r, 2 * r); }

void PanelView::paint(juce::Graphics& g) {
    const float s = scale(), px = g.getInternalContext().getPhysicalPixelScaleFactor();
    const int w = juce::jmax(1, juce::roundToInt(getWidth() * px)), h = juce::jmax(1, juce::roundToInt(getHeight() * px));
    if (scaled.getWidth() != w || scaled.getHeight() != h) scaled = face.rescaled(w, h, juce::Graphics::highResamplingQuality);
    {
        juce::Graphics::ScopedSaveState keep(g);
        juce::Path outline;
        outline.addRoundedRectangle(getLocalBounds().toFloat(), 2.2f * s);
        g.reduceClipRegion(outline);
        g.drawImage(scaled, getLocalBounds().toFloat());
    }
    g.addTransform(juce::AffineTransform::scale(s));

    // small screen
    {
        const int end = proc.scopePos.load();
        auto at = [&](int i) { return proc.scope[(size_t) ((i + MS30Processor::scopeSize) % MS30Processor::scopeSize)].load(); };
        int start = end - 1500;
        for (int i = 0; i < 700; ++i) if (at(start + i) < 0 && at(start + i + 1) >= 0) { start += i; break; }
        juce::Path trace;
        for (int i = 0; i <= 160; ++i) {
            const float v = juce::jlimit(-1.f, 1.f, at(start + juce::roundToInt(i * 4.5f)) * 1.6f);
            const P q(X(-155.6f) + i * (21.6f / 160), Y(-50) - v * 4.6f);
            if (i == 0) trace.startNewSubPath(q); else trace.lineTo(q);
        }
        g.setColour(Colour(0x30e8edf0));
        g.strokePath(trace, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(Colour(0xfff2f4f5));
        g.strokePath(trace, juce::PathStrokeType(.62f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // knob pointers
    for (int i = 0; i < NUM_KNOBS; ++i) {
        const auto& k = knobInfo[i];
        const P c(X(k.x), Y(k.y));
        const bool big = k.kind == 2;
        const float v = value(i);
        if (i == hoverKnob || i == dragKnob) { g.setColour(Colour(i == dragKnob ? 0x1effffff : 0x12ffffff)); disc(g, c, big ? 8.3f : 4.95f); }
        static const float stepAngles[4] = { -116, -64, 64, 116 };
        const float angle = juce::degreesToRadians(k.steps ? stepAngles[juce::jlimit(0, 3, juce::roundToInt(v * 3))] : -150.f + 300.f * v);
        const float wide = big ? 1.2f : .96f, tip = big ? 8.15f : 4.9f, root = .9f;
        juce::Path mark;
        mark.addRoundedRectangle(-wide / 2, -tip, wide, tip - root, wide * .3f);
        const auto turn = juce::AffineTransform::rotation(angle).translated(c.x, c.y);
        // light raised lines on the dark knobs, dark cut lines on the grey ones
        g.setColour(k.kind ? Colour(0x38ffffff) : Colour(0x58000000)); g.fillPath(mark, turn.translated(.12f, .2f));
        g.setColour(Colour(k.kind ? 0xff232427 : 0xffdcdee0)); g.fillPath(mark, turn);
    }

    static const float ledAt[4][2] = { {37.5f,50},{4.5f,-46},{4.5f,-53},{37.5f,-25} };
    for (int i = 0; i < 4; ++i)
        if (proc.engine.leds[i].load() > .5f) {
            const P c(X(ledAt[i][0]), Y(ledAt[i][1]));
            glow(g, c, 5.f, Colour(0xffff6a3c), .42f);
            g.setColour(Colour(0xffff8a62)); disc(g, c, 1.6f);
            g.setColour(Colour(0xfffff0e8)); disc(g, c, 1.05f);
        }

    // light up the patch points that can take the cable being made
    const int from = dragJack >= 0 && moved ? dragJack : picked;
    auto ring = [&g](P c, Colour col, float wide) { g.setColour(col); g.drawEllipse(c.x - 5.7f, c.y - 5.7f, 11.4f, 11.4f, wide); };
    if (from >= 0) {
        for (int j = 0; j < NUM_IN + NUM_OUT; ++j)
            if (j == from || jackInfo[j].input != jackInfo[from].input) ring(jackPos(j), j == from ? juce::Colours::white : Colour(0xb0ffffff), j == from ? .8f : .45f);
    } else if (hoverJack >= 0) ring(jackPos(hoverJack), Colour(0x90ffffff), .45f);

    // cables: a soft shadow, the round cable, then a line of light along it
    using Stroke = juce::PathStrokeType;
    auto line = [&g](const juce::Path& path, float wide, Colour col, float dx, float dy) {
        g.setColour(col); g.strokePath(path, Stroke(wide, Stroke::curved, Stroke::rounded), juce::AffineTransform::translation(dx, dy));
    };
    auto cord = [&](const juce::Path& path, Colour tone) {
        line(path, 5.2f, Colour(0x16000000), 1.5f, 3.f);
        line(path, 3.9f, Colour(0x26000000), 1.2f, 2.4f);
        line(path, 2.7f, Colour(0x40000000), .9f, 1.8f);
        line(path, 2.5f, tone.darker(.75f), 0, 0);
        line(path, 1.9f, tone.darker(.12f), -.08f, -.12f);
        line(path, .7f, tone.brighter(.5f).withAlpha(.75f), -.3f, -.42f);
    };
    auto plug = [&](P c, Colour tone) {
        g.setColour(Colour(0x40000000)); disc(g, c.translated(.6f, 1.2f), 4.f);
        g.setGradientFill(juce::ColourGradient(Colour(0xff3c3e42), c.translated(-2.4f, -2.8f), Colour(0xff121315), c.translated(2.2f, 3.f), false)); disc(g, c, 3.7f);
        g.setColour(tone.darker(.6f)); disc(g, c, 1.75f);
        g.setColour(tone); disc(g, c.translated(-.1f, -.15f), 1.45f);
    };
    int n = 0;
    for (int in = 0; in < NUM_IN; ++in) {
        const int out = proc.engine.patch[in].load();
        if (out < 0) continue;
        const P a = jackPos(jackFor(false, out)), b = jackPos(jackFor(true, in));
        Colour tone(cableTones[n++ % 4]);
        if (hover == in) tone = juce::Colours::white;
        plug(a, tone); plug(b, tone);
        cord(cable(a, b), tone);
    }
    if (dragJack >= 0 && moved) { plug(jackPos(dragJack), juce::Colours::white); cord(cable(jackPos(dragJack), mouse), juce::Colours::white); }
}

int PanelView::knobAt(P p) const {
    for (int i = 0; i < NUM_KNOBS; ++i)
        if (p.getDistanceFrom({ X(knobInfo[i].x), Y(knobInfo[i].y) }) <= (knobInfo[i].kind == 2 ? 9.8f : 6.8f)) return i;
    return -1;
}
int PanelView::jackAt(P p) const {
    for (int j = 0; j < NUM_IN + NUM_OUT; ++j) if (p.getDistanceFrom(jackPos(j)) <= 6.5f) return j;
    return -1;
}
int PanelView::cableAt(P p) const {
    for (int in = NUM_IN - 1; in >= 0; --in) {
        const int out = proc.engine.patch[in].load();
        if (out < 0) continue;
        auto path = cable(jackPos(jackFor(false, out)), jackPos(jackFor(true, in)));
        P near;
        path.getNearestPoint(p, near);
        if (near.getDistanceFrom(p) < 2.5f) return in;
    }
    return -1;
}

void PanelView::describe(int i) { if (onReadout) onReadout(juce::String(knobInfo[i].name) + "   " + MS30Processor::reading(i, value(i))); }
void PanelView::describeJack(int j) {
    if (!onReadout) return;
    juce::String s = juce::String(jackInfo[j].label) + (jackInfo[j].input ? " in" : " out");
    if (jackInfo[j].input) { const int out = proc.engine.patch[jackInfo[j].index].load(); if (out >= 0) s += "   fed by " + juce::String(jackInfo[jackFor(false, out)].label); }
    onReadout(s);
}

void PanelView::mouseDown(const juce::MouseEvent& e) {
    const P p = toMm(e.position);
    mouse = p; moved = lifted = false;
    if (const int i = knobAt(p); i >= 0) {
        dragKnob = i; dragStart = value(i); dragOrigin = e.position.y - e.position.x;
        proc.params.getParameter(knobInfo[i].id)->beginChangeGesture();
        describe(i);
    } else if (const int j = jackAt(p); j >= 0) {
        dragJack = j;
    } else if (const int in = cableAt(p); in >= 0) {
        proc.setPatch(in, -1);
        if (onReadout) onReadout("Cable removed");
    } else picked = -1;
}

void PanelView::mouseDrag(const juce::MouseEvent& e) {
    mouse = toMm(e.position);
    if (dragKnob >= 0) {
        const float span = e.mods.isShiftDown() ? 900.f : knobInfo[dragKnob].steps ? 120.f : 200.f;
        set(dragKnob, dragStart + (dragOrigin - (e.position.y - e.position.x)) / span);
        describe(dragKnob);
    } else if (dragJack >= 0 && !moved && e.getDistanceFromDragStart() > 5) {
        moved = true; picked = -1;
        // dragging from a fed input picks up the cable that is already there
        if (jackInfo[dragJack].input) {
            const int out = proc.engine.patch[jackInfo[dragJack].index].load();
            if (out >= 0) { proc.setPatch(jackInfo[dragJack].index, -1); dragJack = jackFor(false, out); lifted = true; }
        }
    }
    repaint();
}

void PanelView::mouseUp(const juce::MouseEvent& e) {
    auto join = [this](int a, int b) {
        if (jackInfo[a].input == jackInfo[b].input) { if (onReadout) onReadout("A cable runs from an output (light collar) to an input (dark collar)"); return; }
        const int in = jackInfo[a].input ? a : b, out = jackInfo[a].input ? b : a;
        proc.setPatch(jackInfo[in].index, jackInfo[out].index);
        if (onReadout) onReadout(juce::String(jackInfo[out].label) + " to " + jackInfo[in].label);
    };
    if (dragKnob >= 0) proc.params.getParameter(knobInfo[dragKnob].id)->endChangeGesture();
    else if (dragJack >= 0) {
        if (moved) { if (const int j = jackAt(toMm(e.position)); j >= 0) join(dragJack, j); }
        else if (picked >= 0 && picked != dragJack && jackInfo[picked].input != jackInfo[dragJack].input) { join(picked, dragJack); picked = -1; }
        else { picked = picked == dragJack ? -1 : dragJack; describeJack(dragJack); }
    }
    dragKnob = dragJack = -1; moved = false;
    repaint();
}

void PanelView::setHover(int knob, int jack, int wire) {
    hoverKnob = knob; hoverJack = jack; hover = wire;
    setMouseCursor(knob >= 0 ? juce::MouseCursor::UpDownResizeCursor : jack >= 0 ? juce::MouseCursor::CrosshairCursor
                   : wire >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
}
void PanelView::mouseMove(const juce::MouseEvent& e) {
    const P p = toMm(e.position);
    if (const int i = knobAt(p); i >= 0) { describe(i); setHover(i, -1, -1); }
    else if (const int j = jackAt(p); j >= 0) { describeJack(j); setHover(-1, j, -1); }
    else setHover(-1, -1, cableAt(p));
}
void PanelView::mouseExit(const juce::MouseEvent&) { setHover(-1, -1, -1); }

void PanelView::mouseDoubleClick(const juce::MouseEvent& e) {
    if (const int i = knobAt(toMm(e.position)); i >= 0) { set(i, knobInfo[i].def); describe(i); }
}
void PanelView::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) {
    const int i = knobAt(toMm(e.position));
    if (i < 0 || w.deltaY == 0) return;
    const float step = knobInfo[i].steps ? 1.f / (float) knobInfo[i].steps : .02f;
    auto* param = proc.params.getParameter(knobInfo[i].id);
    param->beginChangeGesture();
    set(i, value(i) + (w.deltaY > 0 ? step : -step));
    param->endChangeGesture();
    describe(i);
}

void TouchStrip::move(const juce::MouseEvent& e) {
    const float v = juce::jlimit(-5.f, 5.f, 5.f - 10.f * e.position.y / (float) getHeight());
    proc.touch = v; proc.touched = true; repaint();
}
void TouchStrip::paint(juce::Graphics& g) {
    const auto b = getLocalBounds().toFloat();
    const float s = b.getWidth() / 25.2f, y = b.getCentreY() - (proc.touched.load() ? proc.touch.load() : 0.f) / 10.f * b.getHeight();
    if (proc.touched.load()) glow(g, { b.getCentreX(), y }, 11 * s, juce::Colours::white, .16f);
    g.setColour(Colour(0xffdcdee0));
    g.fillRoundedRectangle(b.getCentreX() - 4.4f * s, juce::jlimit(b.getY() + 2 * s, b.getBottom() - 2 * s, y) - .36f * s, 8.8f * s, .72f * s, .3f * s);
}

// ---- keys

static constexpr float keyPitch = 19.625f;           // mm from one white key to the next, as in the 3D model

Keys::Keys(juce::MidiKeyboardState& s) : MidiKeyboardComponent(s, horizontalKeyboard) {
    setColour(whiteNoteColourId, juce::Colours::transparentBlack);   // the picture shows through
    setColour(shadowColourId, juce::Colours::transparentBlack);
    setColour(keySeparatorLineColourId, juce::Colours::transparentBlack);
    setScrollButtonsVisible(false);
    setKeyPressBaseOctave(4);
    setBase(36);
}
void Keys::setBase(int lowestC) {
    low = juce::jlimit(12, 84, lowestC);
    setAvailableRange(low, low + 36);
    setKeyPressBaseOctave(low / 12 + 1);
}
juce::Range<float> Keys::getKeyPosition(int note, float wide) const {
    static const int white[12] = { 0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6 };
    static const float centre[12] = { 0, 18.12f, 0, 40.75f, 0, 0, 76.5f, 0, 98.12f, 0, 119.75f, 0 };
    const float start = (float) (note / 12 * 7) * wide, mm = wide / keyPitch;
    const int k = note % 12;
    if (white[k] >= 0) return { start + (float) white[k] * wide, start + (float) (white[k] + 1) * wide };
    return { start + (centre[k] - 5.25f) * mm, start + (centre[k] + 5.25f) * mm };
}
void Keys::drawWhiteNote(int note, juce::Graphics& g, juce::Rectangle<float> area, bool down, bool, Colour, Colour) {
    if (!down) return;
    juce::Graphics::ScopedSaveState keep(g);
    for (int n : { note - 1, note + 1 })             // leave the black keys beside it alone
        if (juce::MidiMessage::isMidiNoteBlack(n) && n > low && n < low + 36) g.excludeClipRegion(getRectangleForKey(n).getSmallestIntegerContainer());
    area = area.reduced(area.getWidth() * .02f, 0);
    g.setGradientFill(juce::ColourGradient(Colour(0x70101114), 0, area.getY(), Colour(0x30101114), 0, area.getBottom(), false));
    g.fillRect(area);
    g.setGradientFill(juce::ColourGradient(Colour(0x60000000), area.getX(), 0, Colour(0x00000000), area.getX() + area.getWidth() * .16f, 0, false));
    g.fillRect(area);
}
void Keys::drawBlackNote(int, juce::Graphics& g, juce::Rectangle<float> area, bool down, bool, Colour) {
    if (!down) return;
    g.setGradientFill(juce::ColourGradient(Colour(0x18ffffff), 0, area.getY(), Colour(0x48ffffff), 0, area.getBottom(), false));
    g.fillRect(area.reduced(area.getWidth() * .06f, 0).withTrimmedBottom(area.getHeight() * .02f));
}

// ---- controls round the instrument

DarkLook::DarkLook()
    : medium(juce::Typeface::createSystemTypefaceFor(BinaryData::BarlowSemiCondensedMedium_ttf, (size_t) BinaryData::BarlowSemiCondensedMedium_ttfSize)) {
    setColour(juce::ComboBox::textColourId, letters);
    setColour(juce::ComboBox::arrowColourId, quiet);
    setColour(juce::PopupMenu::backgroundColourId, Colour(0xff232426));
    setColour(juce::PopupMenu::textColourId, letters);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, Colour(0xff3d3f43));
    setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour(juce::TextButton::textColourOffId, letters);
    setColour(juce::ToggleButton::textColourId, letters);
    setColour(juce::Label::textColourId, letters);
    setColour(juce::TooltipWindow::backgroundColourId, Colour(0xff232426));
    setColour(juce::BubbleComponent::backgroundColourId, Colour(0xff232426));
    setColour(juce::BubbleComponent::outlineColourId, edge);
}
juce::Font DarkLook::getTextButtonFont(juce::TextButton&, int) { return font(17.f); }
juce::Font DarkLook::getComboBoxFont(juce::ComboBox&) { return font(17.f); }
juce::Font DarkLook::getPopupMenuFont() { return font(17.f); }

static void field(juce::Graphics& g, juce::Rectangle<float> b, float r, bool over, bool on) {
    b = b.reduced(.5f);
    g.setColour(on ? letters : over ? Colour(0xff2f3134) : Colour(0xff26272a)); g.fillRoundedRectangle(b, r);
    g.setColour(over && !on ? Colour(0xff55585d) : on ? letters : edge); g.drawRoundedRectangle(b, r, 1.f);
}
void DarkLook::drawButtonBackground(juce::Graphics& g, juce::Button& b, const Colour&, bool over, bool down) {
    field(g, b.getLocalBounds().toFloat(), 4 * ui, over || down || b.hasKeyboardFocus(true), false);
}
void DarkLook::drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool over, bool) {
    const bool on = b.getToggleState();
    field(g, b.getLocalBounds().toFloat(), 4 * ui, over || b.hasKeyboardFocus(true), on);
    g.setColour(on ? Colour(0xff17181a) : letters);
    g.setFont(font(17.f));
    g.drawText(b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
}
void DarkLook::drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& c) {
    field(g, { (float) w, (float) h }, 4 * ui, c.isMouseOver(true) || c.hasKeyboardFocus(true), false);
    juce::Path p;
    const float x = (float) w - 14 * ui, y = (float) h / 2;
    p.startNewSubPath(x - 4 * ui, y - 2 * ui); p.lineTo(x, y + 2 * ui); p.lineTo(x + 4 * ui, y - 2 * ui);
    g.setColour(quiet); g.strokePath(p, juce::PathStrokeType(1.5f * ui, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
void DarkLook::positionComboBoxText(juce::ComboBox& c, juce::Label& l) {
    l.setBounds(juce::roundToInt(4 * ui), 1, c.getWidth() - juce::roundToInt(26 * ui), c.getHeight() - 2);
    l.setFont(getComboBoxFont(c));
}
void DarkLook::drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider& s) {
    const float cy = (float) y + (float) h / 2, x0 = (float) x, x1 = (float) (x + w), r = 6 * ui;
    g.setColour(Colour(0xff3a3c40)); g.fillRoundedRectangle(x0, cy - 1.25f * ui, x1 - x0, 2.5f * ui, 1.25f * ui);
    g.setColour(quiet); g.fillRoundedRectangle(x0, cy - 1.25f * ui, pos - x0, 2.5f * ui, 1.25f * ui);
    g.setColour(s.isMouseOverOrDragging() || s.hasKeyboardFocus(true) ? juce::Colours::white : letters);
    g.fillEllipse(pos - r, cy - r, 2 * r, 2 * r);
}

static constexpr int baseW = 1200, baseH = 798;

MS30Editor::MS30Editor(MS30Processor& p)
    : AudioProcessorEditor(p), proc(p), panel(p), strip(p), keys(p.keyboard) {
    setLookAndFeel(&look);
    addAndMakeVisible(panel); addAndMakeVisible(strip); addAndMakeVisible(keys);

    for (int c = 0; c < numCategories; ++c) {
        preset.addSectionHeading(categories[c].name);
        const int end = c + 1 < numCategories ? categories[c + 1].first : numPresets;
        for (int i = categories[c].first; i < end; ++i) preset.addItem(presets[i].name, i + 1);
    }
    preset.setSelectedId(proc.getCurrentProgram() + 1, juce::dontSendNotification);
    preset.onChange = [this] { proc.loadPreset(preset.getSelectedId() - 1); };
    preset.setTitle("Sound");
    addAndMakeVisible(preset);
    clear.onClick = [this] { for (int i = 0; i < NUM_IN; ++i) proc.setPatch(i, -1); };
    addAndMakeVisible(clear);
    prev.onClick = [this] { proc.loadPreset((proc.getCurrentProgram() + numPresets - 1) % numPresets); timerCallback(); };
    next.onClick = [this] { proc.loadPreset((proc.getCurrentProgram() + 1) % numPresets); timerCallback(); };
    prev.setTitle("Previous sound"); next.setTitle("Next sound");
    octDown.onClick = [this] { shift(-1); };
    octUp.onClick = [this] { shift(1); };
    octDown.setTitle("Keys one octave down"); octUp.setTitle("Keys one octave up");
    for (auto* c : { &prev, &next, &octDown, &octUp }) addAndMakeVisible(c);
    lOct.setText("Keys start at", juce::dontSendNotification); addAndMakeVisible(lOct);
    octave.setJustificationType(juce::Justification::centred); addAndMakeVisible(octave);
    readout.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(readout);
    panel.onReadout = [this](const juce::String& s) { readout.setText(s, juce::dontSendNotification); };

    auto slider = [this](juce::Slider& s, juce::Label& l, const char* text, const char* id) {
        s.setSliderStyle(juce::Slider::LinearHorizontal);
        s.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
        s.setPopupDisplayEnabled(true, false, this);
        s.setTitle(text);
        l.setText(text, juce::dontSendNotification);
        addAndMakeVisible(s); addAndMakeVisible(l);
        sliderLinks.push_back(std::make_unique<SA>(proc.params, id, s));
    };
    slider(sub, lSub, "Sub osc", "sub");
    slider(drive, lDrive, "Drive", "drive");
    slider(drift, lDrift, "Drift", "drift");
    slider(velocity, lVel, "Velocity", "velocity");
    slider(bend, lBend, "Bend range", "bend");

    addAndMakeVisible(sync); addAndMakeVisible(legato);
    syncLink = std::make_unique<BA>(proc.params, "sync", sync);
    legatoLink = std::make_unique<BA>(proc.params, "legato", legato);

    auto combo = [this](juce::ComboBox& c, juce::Label& l, const char* text, const char* id, std::unique_ptr<CA>& link) {
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*>(proc.params.getParameter(id))) c.addItemList(choice->choices, 1);
        l.setText(text, juce::dontSendNotification);
        c.setTitle(text);
        addAndMakeVisible(c); addAndMakeVisible(l);
        link = std::make_unique<CA>(proc.params, id, c);
    };
    combo(priority, lPri, "Note priority", "priority", priorityLink);
    combo(lfoSync, lLfo, "LFO tempo sync", "lfosync", lfoLink);

    for (auto* l : { &lSub, &lDrive, &lDrift, &lVel, &lBend, &lPri, &lLfo, &lOct }) { l->setColour(juce::Label::textColourId, quiet); l->setBorderSize({}); }
    for (auto* s : { &sub, &drive, &drift, &velocity, &bend }) s->setMouseCursor(juce::MouseCursor::PointingHandCursor);
    keys.setBase(proc.keysBase);                     // where the player left it
    shift(0);

    int w = proc.editorWidth;                        // read first: setting limits resizes the window
    setResizable(true, true);
    setResizeLimits(baseW * 2 / 3, baseH * 2 / 3, baseW * 2, baseH * 2);
    getConstrainer()->setFixedAspectRatio((double) baseW / baseH);
    if (w <= 0) {                                    // first time: as large as fits, up to full size
        w = baseW;
        if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            w = juce::jlimit(baseW * 2 / 3, baseW, juce::roundToInt(.9f * juce::jmin((float) d->userBounds.getWidth(), (float) d->userBounds.getHeight() * baseW / baseH)));
    }
    setSize(w, juce::roundToInt((double) w * baseH / baseW));
    startTimerHz(15);

    // the computer keyboard should always play, so clicking a control leaves the focus on the keys
    std::function<void(juce::Component&)> keepFocus = [&](juce::Component& c) {
        if (&c != &keys) c.setMouseClickGrabsKeyboardFocus(false);
        for (auto* child : c.getChildren()) keepFocus(*child);
    };
    keepFocus(*this);
}

MS30Editor::~MS30Editor() { proc.touched = false; setLookAndFeel(nullptr); }

void MS30Editor::timerCallback() {
    // a newly opened window takes the focus once; otherwise the music app plays the computer keys at its own octave
    const bool opened = isShowing() && ! wasShowing;
    wasShowing = isShowing();
    if (opened && juce::Process::isForegroundProcess() && juce::Component::getCurrentlyModalComponent() == nullptr)
        keys.grabKeyboardFocus();

    if (isShowing() && juce::Component::getCurrentlyModalComponent() == nullptr && ! keys.hasKeyboardFocus(true)) {
        auto* focused = juce::Component::getCurrentlyFocusedComponent();
        auto* window = getPeer();
        // after that, only take the focus from our own window, never from the music app
        if (focused != nullptr ? (focused == this || isParentOf(focused) || focused == getTopLevelComponent())
                               : (window != nullptr && window->isFocused()))
            keys.grabKeyboardFocus();
    }

    if (preset.getSelectedId() != proc.getCurrentProgram() + 1) preset.setSelectedId(proc.getCurrentProgram() + 1, juce::dontSendNotification);
    if (keys.base() != proc.keysBase) { keys.setBase(proc.keysBase); shift(0); }   // a project was loaded
}

void MS30Editor::shift(int octaves) {
    keys.setBase(keys.base() + 12 * octaves);
    if (proc.keysBase.exchange(keys.base()) != keys.base())   // tell the music app there is something to save
        proc.updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));
    octave.setText(juce::MidiMessage::getMidiNoteName(keys.base(), true, true, 3), juce::dontSendNotification);
    octDown.setEnabled(keys.base() > 12); octUp.setEnabled(keys.base() < 84);
    if (getWidth() > 0) resized();
}

void MS30Editor::paint(juce::Graphics& g) {
    g.fillAll(surround);
    // the instrument's shadow on the table
    juce::DropShadow(Colour(0xc0000000), juce::roundToInt(18 * look.ui), { 0, juce::roundToInt(6 * look.ui) }).drawForRectangle(g, device.reduced(2));
}

void MS30Editor::resized() {
    const float s = (float) getWidth() / baseW;
    look.ui = s;
    proc.editorWidth = getWidth();
    auto at = [s](juce::Component& c, float x, float y, float w, float h) { c.setBounds(juce::Rectangle<float>(x * s, y * s, w * s, h * s).toNearestInt()); };

    at(prev, 14, 11, 30, 30); at(preset, 48, 11, 216, 30); at(next, 268, 11, 30, 30);
    at(clear, 312, 11, 124, 30);
    at(readout, 460, 11, 726, 30);
    readout.setFont(look.font(19.f));

    // the instrument, always at its own proportions
    const float dw = 1172, dh = dw * faceH / faceW, dx = 14, dy = 52;
    at(panel, dx, dy, dw, dh);
    device = panel.getBounds();
    const float u = dw / faceW;
    // positions in the picture, from the 3D model
    at(strip, dx + 10.6f * u, dy + 140.6f * u, 22.4f * u, 77.4f * u);
    const float kx = 45.4f, kw = 15.7f, ky = 144.3f;
    at(keys, dx + kx * u, dy + ky * u, 22 * kw * u, (faceH - .5f - ky) * u);
    keys.setKeyWidth((float) keys.getWidth() / 22.f);
    keys.setBlackNoteLengthProportion((202.f - ky) / (faceH - .5f - ky));

    float x = 14;
    const float ty = 747, cy = 764;
    auto small = [this](juce::Label& l) { l.setFont(look.font(15.f)); };
    auto place = [&](juce::Label& l, juce::Component& c, float w) { small(l); at(l, x, ty, w, 16); at(c, x, cy, w, 26); x += w + 18; };
    place(lSub, sub, 98); place(lDrive, drive, 98); place(lDrift, drift, 98); place(lVel, velocity, 98); place(lBend, bend, 98);
    place(lPri, priority, 96); place(lLfo, lfoSync, 104);
    at(sync, x, cy, 58, 26); at(legato, x + 64, cy, 68, 26);
    small(lOct); at(lOct, 1072, ty, 100, 16);
    at(octDown, 1072, cy, 28, 26); at(octave, 1102, cy, 40, 26); at(octUp, 1144, cy, 28, 26);
    octave.setFont(look.font(17.f));
    for (auto* c : { &preset, &priority, &lfoSync }) c->lookAndFeelChanged();
    repaint();
}
