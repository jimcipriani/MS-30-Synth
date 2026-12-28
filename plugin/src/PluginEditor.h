// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "PluginProcessor.h"

// The whole instrument seen from above. The body is a picture (assets/face.jpg, rendered from the
// 3D model); everything that moves is drawn over it. Units: the instrument is 400 wide, 235 high.
static constexpr float faceW = 400.f, faceH = 235.f;
class PanelView : public juce::Component, private juce::Timer {
public:
    explicit PanelView(MS30Processor&);
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    std::function<void(const juce::String&)> onReadout;

private:
    void timerCallback() override { repaint(); }
    juce::Point<float> toMm(juce::Point<float> p) const { return p / scale(); }
    float scale() const { return (float) getWidth() / faceW; }
    int knobAt(juce::Point<float>) const;
    int jackAt(juce::Point<float>) const;
    int cableAt(juce::Point<float>) const;           // returns the input it feeds, or -1
    float value(int knob) const;
    void set(int knob, float v);
    void setHover(int knob, int jack, int cable);
    juce::Path cable(juce::Point<float>, juce::Point<float>) const;
    void describe(int knob);
    void describeJack(int jack);

    MS30Processor& proc;
    juce::Image face, scaled;
    int dragKnob = -1, dragJack = -1, picked = -1, hover = -1, hoverKnob = -1, hoverJack = -1;
    float dragStart = 0, dragOrigin = 0;
    bool moved = false, lifted = false;
    juce::Point<float> mouse;
};

class TouchStrip : public juce::Component {
public:
    explicit TouchStrip(MS30Processor& p) : proc(p) {}
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent& e) override { move(e); }
    void mouseDrag(const juce::MouseEvent& e) override { move(e); }
    void mouseUp(const juce::MouseEvent&) override { proc.touched = false; repaint(); }
private:
    void move(const juce::MouseEvent&);
    MS30Processor& proc;
};

// The 37 keys, laid out like the ones in the picture. Only pressed keys are drawn.
class Keys : public juce::MidiKeyboardComponent {
public:
    explicit Keys(juce::MidiKeyboardState&);
    void setBase(int lowestC);
    int base() const { return low; }
protected:
    void drawWhiteNote(int, juce::Graphics&, juce::Rectangle<float>, bool, bool, juce::Colour, juce::Colour) override;
    void drawBlackNote(int, juce::Graphics&, juce::Rectangle<float>, bool, bool, juce::Colour) override;
    juce::Range<float> getKeyPosition(int, float) const override;
private:
    int low = 36;
};

class DarkLook : public juce::LookAndFeel_V4 {
public:
    DarkLook();
    juce::Font getTextButtonFont(juce::TextButton&, int) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText(juce::ComboBox&, juce::Label&) override;
    void drawLinearSlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
    juce::Font font(float size) const { return juce::Font(juce::FontOptions(medium).withHeight(size * ui)); }
    float ui = 1;                                    // how far the window is scaled
private:
    juce::Typeface::Ptr medium;
};

class MS30Editor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit MS30Editor(MS30Processor&);
    ~MS30Editor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void shift(int octaves);
    bool wasShowing = false;
    juce::Rectangle<int> device;
    MS30Processor& proc;
    DarkLook look;
    PanelView panel;
    TouchStrip strip;
    Keys keys;
    juce::ComboBox preset, priority, lfoSync;
    juce::TextButton prev { "<" }, next { ">" }, clear { "Remove cables" }, octDown { "-" }, octUp { "+" };
    juce::ToggleButton sync { "Sync" }, legato { "Legato" };
    juce::Slider sub, drive, drift, velocity, bend;
    juce::Label readout, lSub, lDrive, lDrift, lVel, lBend, lPri, lLfo, lOct, octave;
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::vector<std::unique_ptr<SA>> sliderLinks;
    std::unique_ptr<BA> syncLink, legatoLink;
    std::unique_ptr<CA> priorityLink, lfoLink;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MS30Editor)
};
