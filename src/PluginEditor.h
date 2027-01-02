/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (LAPIDAR) */
/* A steel guitar on the counter of a beach bar, a neon sign above it, a box with six rhythms, an amp of bamboo and green pearl. The bar of steel lies where the note is and slides with it, the
 * strings behind it swing, the sign burns brighter with the sound. All of it is a rendered 3D model (tools/design): one picture at rest, pieces of a second one with the lights on, and what moves by itself. */
#pragma once
#include "../common/SwtdPicture.h"
#include "SwtdToggle.h"
#include "PluginProcessor.h"
#include "Pictures.h"
#include "SwtdKofi.h"
#include "SwtdHelp.h"
#include "SwtdWelcome.h"
#include "SectionZoom.h"

namespace lp_ui {
class Panel;
class Control : public juce::Component      /* a knob: a rendered grip for each place of the turn; the two on the guitar only turn their line */
{
public:
    Control(Panel &, int param, int at);
    void paint(juce::Graphics &) override;
    bool hitTest(int, int) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void mouseEnter(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override;
    const int param; const int at; float drawn = -1;      /* at: which one of the twelve, -1 on the guitar */
private:
    Panel &panel; float start = 0; bool open = false;
};
class Key : public juce::Component        /* a card with its key, or a small key: lit from within */
{
public:
    enum Kind { CARD, SWITCH, SAVE, INIT, DRESS };
    Key(Panel &, Kind, int which);
    void paint(juce::Graphics &) override; void mouseDown(const juce::MouseEvent &) override; void mouseUp(const juce::MouseEvent &) override; bool hitTest(int, int) override;
    void tick(float dt); int param() const { return kind == CARD ? lpp::RHYTHM : kind == SWITCH ? which : -1; }
    const Kind kind; const int which;
private:
    Panel &panel; float glow = -1, shown = -1, beat = 0; int hits = 0; bool down = false;
};
class Toggle : public juce::Component
{
public:
    Toggle(Panel &, int param); void paint(juce::Graphics &) override; void mouseDown(const juce::MouseEvent &) override; void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override; bool hitTest(int, int) override; void tick(); const int param;
private:
    Panel &panel; int seen = -1; juce::SharedResourcePointer<swtd::ToggleSheet> toggles;
};
class Neck : public juce::Component       /* the strings and the bar of steel */
{
public:
    explicit Neck(Panel &); void paint(juce::Graphics &) override; bool hitTest(int, int) override; void step(float dt);
    float fretX(float f) const; static juce::Point<float> on(float x, float y);      /* along the neck, which lies a little askew */
    static constexpr int X = 110, Y = 200, W_ = 1390, H_ = 232; juce::Image bar; float fret = 7;
private:
    juce::Rectangle<int> barBox(float f) const; Panel &panel; float drawn = 7, swing[6] {}, was[6] {}, phase = 0, due = 0;
};
class Help : public swtd::HelpButton { public: using swtd::HelpButton::HelpButton; void paint(juce::Graphics &) override; bool hitTest(int x, int y) override { return juce::Point<int>(x, y).getDistanceFrom(getLocalBounds().getCentre()) <= getWidth() / 2; } };
class Coffee : public swtd::KofiButton { public: void paint(juce::Graphics &) override; bool hitTest(int x, int y) override { return juce::Point<int>(x, y).getDistanceFrom(getLocalBounds().getCentre()) <= getWidth() / 2; } };
class Panel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1500, H = 960;
    explicit Panel(LapProcessor &);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void step(int dir); void askName(); void save(); juce::String at(juce::Point<int>) const;
    juce::String soundName() const { const auto u = proc.userName(); return u.isNotEmpty() ? u : proc.getProgramName(proc.program); }
    void fit(double scale, double near = 0);
    static std::vector<szoom::Section> sections();
    void show(int p); void say(const juce::String &t, double ms = 1300); void set(int p, float v); void tick(float dt);
    juce::Font font(float h, float kern = .06f) const { return juce::Font(juce::FontOptions(face)).withHeight(h).withExtraKerningFactor(kern); }
    LapProcessor &proc; juce::Typeface::Ptr face;
    juce::OwnedArray<Control> controls; juce::OwnedArray<Key> keys; juce::OwnedArray<Toggle> toggles; Neck neck; Coffee kofi; Help help { "lapidar" };
    enum { CARDS = 0, SMALL = 6, SWT = 12, SIGN = 16, HI = 17, STY = 18, PIECES = 20 };      /* SWT: WHEEL on BAR, MAGNET off, STRINGS on KEYS, on 2; HI: the key and the lamp above it */
    static constexpr int FRAMES = 48;
    struct Look { juce::Image dark, piece[PIECES], grip[3][FRAMES], bar; double px = 0; };
    static juce::Rectangle<int> place(int piece, bool sixties); juce::Rectangle<int> place(int piece) const { return place(piece, style > 0); }
    int style = 0; juce::Colour aqua() const { return juce::Colour(style ? 0xffff5470 : 0xff28dcc8); } juce::Colour ink() const { return juce::Colour(style ? 0xffffdfe0 : 0xffa8fff2); } void restyle(); std::function<void()> dressed;      /* 0: the beach bar, 1: the drive-in */
    void shine(juce::Graphics &, const juce::Component &, int piece, float opacity) const;
    const Look &look() const { return zoomed && closer.px > 0 ? closer : plain[style]; } const juce::Image &grip(int kind, int frame) const { return look().grip[kind][frame]; }
private:
    void make(Look &, double s); Look plain[2], closer; double size = 0, near_ = 0; bool zoomed = false; float neon = 0, neonShown = 0; juce::String chord;
    void timerCallback() override; void menu(); void done(bool keep);
    juce::TextEditor entry; int shown = -1; juce::String seen, note; double noteEnd = 0, last = 0;
};
}
class LapEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit LapEditor(LapProcessor &);
    ~LapEditor() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff060708)); }
    void resized() override;
    void sharp() { stopTimer(); timerCallback(); timerCallback(); }
    lp_ui::Panel panel;
    szoom::Driver zoom;                      /* (after the panel: gone before it) */
    juce::Component *welcomeCard() const { return card.get(); }
private:
    void timerCallback() override;
    std::unique_ptr<swtd::Tips> tips; std::unique_ptr<swtd::ValueEntry> values; std::unique_ptr<welcome::Card> card;
    double wanted() const;
    LapProcessor &proc; bool ready = false; double nearBefore = 0;
    swtd::SoftWindow softWindow { *this };      /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LapEditor)
};
