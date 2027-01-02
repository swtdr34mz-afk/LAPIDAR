/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (LAPIDAR) */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "BinaryData.h"
#include "WindowSize.h"
#include "UserPresets.h"
#include "TipsText.h"
#include "ManualText.h"
using namespace lp_ui; using namespace lpp; using juce::Colour; using lap::RHYTHMS;

/* the layout is that of tools/design/scene.py */
namespace {
const Colour BONE(0xffe6dcc0), CHERRY(0xff7c1420);
constexpr float KX0 = 91, KDX = 119.8f, KY = 690, FROM = -135, SPAN = 270;
const juce::Rectangle<int> DISPLAY(500, 812, 500, 58), PREV(504, 814, 60, 54), NEXT(936, 814, 60, 54), NAME(568, 816, 364, 50);
struct Group { const char *name; int from, to; }; constexpr Group GROUPS[] = { { "BAR", 0, 3 }, { "BAND", 4, 7 }, { "AMP", 8, 11 } };
void glowText(juce::Graphics &g, juce::Colour halo, const juce::String &t, juce::Rectangle<float> r, juce::Colour c, float a = 1, int how = juce::Justification::centred) { for (int ring = 0; ring < 3; ring++) for (int i = 0; i < 10; i++) { const float q = (float)i * juce::MathConstants<float>::twoPi / 10 + (float)ring, d = 1.6f + 2.4f * (float)ring; g.setColour(halo.withAlpha((.095f - .026f * (float)ring) * a)); g.drawText(t, r.translated(d * std::cos(q), d * std::sin(q)), how, false); } g.setColour(c.withMultipliedAlpha(a)); g.drawText(t, r, how, false); }
}

Control::Control(Panel &p, int pr, int i) : param(pr), at(i), panel(p) { setMouseCursor(juce::MouseCursor::UpDownResizeCursor); setTitle(DEF[pr].name); }
bool Control::hitTest(int x, int y) { const float c = (float)getWidth() * 0.5f; return juce::Point<float>((float)x + .5f, (float)y + .5f).getDistanceFrom({ c, c }) < (at < 0 ? 32.0f : 58.0f); }
void Control::paint(juce::Graphics &g)
{
    auto *pr = panel.proc.param(param); const float v = drawn = pr->getValue(), c = (float)getWidth() * 0.5f, rad = juce::MathConstants<float>::pi / 180;
    if (at < 0) { const float a = (FROM + SPAN * v) * rad; const juce::Point<float> m { c - (param == TONE ? 5.8f : 3.5f), c - 7.5f };      /* the cap stands above the skirt: seen from here it lies a little higher */ auto line = [&](float r0, float r1, float w, float o, Colour q) { g.setColour(q); g.drawLine(m.x + o + r0 * std::sin(a), m.y + o - r0 * std::cos(a), m.x + o + r1 * std::sin(a), m.y + o - r1 * std::cos(a), w); }; line(9.0f, 17.6f, 3.2f, .7f, juce::Colours::black.withAlpha(.6f)); line(9.0f, 17.4f, 2.3f, 0, panel.style ? CHERRY : BONE); }
    else {
        const float f = v * (float)(Panel::FRAMES - 1); const int n = juce::jlimit(0, Panel::FRAMES - 1, juce::roundToInt(f)); const auto &im = panel.grip((at * 2 + at / 4) % 3, n);
        if (im.isValid()) { juce::Graphics::ScopedSaveState s(g); g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality); if (std::abs(f - (float)n) > .02f) g.addTransform(juce::AffineTransform::rotation((f - (float)n) * SPAN / (float)(Panel::FRAMES - 1) * rad, c, c)); g.setOpacity(1); g.drawImage(im, getLocalBounds().toFloat()); }
    }
    if (panel.proc.midiLearn.isLearning(pr->getParameterIndex())) { const float r = at < 0 ? 31.0f : 57.0f; g.setColour(panel.aqua()); g.drawEllipse(c - r, c - r, 2 * r, 2 * r, 2.5f); }
}
void Control::mouseEnter(const juce::MouseEvent &) { panel.show(param); }
void Control::mouseExit(const juce::MouseEvent &) { if (!open) panel.show(-1); }
void Control::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param);
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    if (e.mods.isCommandDown()) return;      /* (typing a value: swtd::ValueEntry) */
    start = p->getValue(); open = true; swtd::gestureBegin(p); panel.show(param);
}
void Control::mouseDrag(const juce::MouseEvent &e)
{
    if (!open) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, start - (float)e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1100.0f : 240.0f)), to = p->convertTo0to1(p->convertFrom0to1(v));
    if (std::abs(to - p->getValue()) > 1e-6f) p->setValueNotifyingHost(to);
}
void Control::mouseUp(const juce::MouseEvent &) { if (!open) return; open = false; swtd::gestureEnd(panel.proc.param(param)); if (!isMouseOver()) panel.show(-1); }
void Control::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    auto *p = panel.proc.param(param); swtd::gestureTouch(this, p); p->setValueNotifyingHost(p->convertTo0to1(startOf(param, panel.style > 0))); start = p->getValue();
}
void Control::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    const int s = swtd::wheelSteps(this, w); if (s == 0) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, p->getValue() + (float)s * 0.02f); if (std::abs(v - p->getValue()) < 1e-6f) return;
    swtd::gestureTouch(this, p); p->setValueNotifyingHost(v);
}


Key::Key(Panel &p, Kind kd, int w) : kind(kd), which(w), panel(p) { setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(kd == CARD ? RHYTHMS[w].name : kd == SAVE ? "SAVE" : kd == INIT ? "INIT" : kd == DRESS ? w ? "60s" : "DIRTY" : DEF[w].name); }
bool Key::hitTest(int x, int y) { const auto r = getLocalBounds(); if (which == HIGH && kind == SWITCH) return r.withSizeKeepingCentre(78, r.getHeight()).withTrimmedBottom(8).withTrimmedTop(4).contains(x, y); return kind == CARD ? r.reduced(6, 2).contains(x, y) : r.withSizeKeepingCentre(78, 31).contains(x, y); }
void Key::tick(float dt)
{
    auto &t = *panel.proc.trio; float to = down ? 1.0f : 0.0f; if (kind == SWITCH) to = panel.proc.value(which) > .5f ? 1.0f : 0.0f; else if (kind == DRESS) to = panel.style == which ? 1.0f : 0.0f; else if (kind == CARD) { to = panel.proc.choice(RHYTHM) == which ? panel.proc.value(SOLO) > .5f ? .25f : 1.0f : 0.0f; if (const int h = t.two.lamp; h != hits) { hits = h; beat = 1; } beat = juce::jmax(0.0f, beat - dt * 4); if (to > .5f && t.two.beating) to = .80f + .20f * beat; }
    glow = glow < 0 ? to : glow + (to - glow) * juce::jmin(1.0f, dt * (to > glow ? 30 : 14)); if (std::abs(glow - to) < 0.01f) glow = to; if (std::abs(glow - shown) > 0.006f || (param() >= 0 && panel.proc.midiLearn.isLearning(panel.proc.param(param())->getParameterIndex()))) repaint();
}
void Key::paint(juce::Graphics &g)
{
    shown = glow; panel.shine(g, *this, kind == CARD ? Panel::CARDS + which : Panel::SMALL + (kind == DRESS ? Panel::STY - Panel::SMALL + which : which == HOLD ? 0 : which == SOLO ? 1 : which == MPE ? 2 : which == SPREAD ? 3 : which == HIGH ? Panel::HI - Panel::SMALL : kind == DRESS ? Panel::STY - Panel::SMALL + which : kind == SAVE ? 4 : 5), juce::jmax(0.0f, glow));
    if (param() >= 0 && panel.proc.midiLearn.isLearning(panel.proc.param(param())->getParameterIndex()) && (kind != CARD || panel.proc.choice(RHYTHM) == which)) { g.setColour(panel.aqua()); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(3), 6, 2.5f); }
}
void Key::mouseDown(const juce::MouseEvent &e)
{
    if (kind == DRESS) { if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(STYLE)); return; } swtd::gestureTouch(this, panel.proc.param(STYLE)); panel.proc.dress(which); panel.say(which ? "60s" : "DIRTY"); return; }
    if (e.mods.isPopupMenu()) { if (param() >= 0) swtd::MidiLearn::showMenuFor(*this, panel.proc.param(param())); return; }
    if (kind == CARD) { panel.set(RHYTHM, (float)which); if (panel.proc.value(SOLO) > .5f) panel.set(SOLO, 0); panel.say(rhythmName(which, panel.style > 0)); } else if (kind == SWITCH) { panel.set(which, panel.proc.value(which) > .5f ? 0.0f : 1.0f); panel.say(juce::String(DEF[which].name) + "   " + shownAs(which, panel.proc.value(which), panel.style > 0)); }
    else { down = true; if (kind == SAVE) panel.save(); else { panel.proc.setCurrentProgram(FIRST[panel.style > 0 ? 1 : 0]); panel.say("INIT"); } }
}
void Key::mouseUp(const juce::MouseEvent &) { down = false; }

Toggle::Toggle(Panel &p, int pr) : param(pr), panel(p) { setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(DEF[pr].name); }
bool Toggle::hitTest(int x, int y) { return getLocalBounds().reduced(6).contains(x, y); }
void Toggle::tick() { const int v = panel.proc.choice(param); if (v != seen || panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) { seen = v; repaint(); } }
void Toggle::paint(juce::Graphics &g)
{
    const int v = panel.proc.choice(param), i = param == WHEEL ? v == 1 ? 0 : -1 : param == MAGNET ? v == 0 ? 1 : -1 : v == 1 ? 3 : v == 2 ? -1 : 2;      /* STRINGS: KEYS on top (and one string, from old songs), 3 in the middle, 2 below */ 
    if (panel.style > 0) {      /* the chrome ones of all plugins, on a plate without any */
        const int at = param == WHEEL ? 0 : param == MAGNET ? 1 : 2; const float x[] = { 88, 256, 390 }; int size = 0; const char *d = BinaryData::getNamedResource("togglechrome_png", size); toggles->load(d, size);
        toggles->draw(g, juce::Point<float>(x[at], 882) - getPosition().toFloat(), 1.75f, swtd::ToggleSheet::way(at < 2 ? param == WHEEL ? v : 1 - v : v == 1 ? 2 : v == 2 ? 1 : 0, at < 2 ? 2 : 3, true), at);
    } else if (i >= 0) panel.shine(g, *this, Panel::SWT + i, 1);
    if (panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) { g.setColour(panel.aqua()); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(3), 6, 2.5f); }
}
void Toggle::mouseDown(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(param)); return; } const int v = panel.proc.choice(param);
    panel.set(param, param == STRINGS ? e.x > getWidth() / 2 ? (float)(e.y < 58 ? 3 : e.y < 84 ? 2 : 1) : (float)(v <= 1 ? 3 : v - 1) : (float)(1 - v)); panel.say(juce::String(DEF[param].name) + "   " + shownAs(param, panel.proc.value(param), panel.style > 0));      /* (a click on a figure: that one) */
}
void Toggle::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) { const int s = swtd::wheelSteps(this, w); if (s == 0) return; panel.set(param, (float)juce::jlimit(param == STRINGS ? 1 : 0, (int)DEF[param].hi, panel.proc.choice(param) + (param == WHEEL ? -s : s))); panel.say(juce::String(DEF[param].name) + "   " + shownAs(param, panel.proc.value(param), panel.style > 0)); }

/* ---- the strings and the bar */
Neck::Neck(Panel &p) : panel(p) {}
float Neck::fretX(float f) const { return 121 + (panel.style ? 1120.f : 1424.f) * std::pow(2.f, -f / 12); }
juce::Point<float> Neck::on(float x, float y) { static const float a = -1.15f * juce::MathConstants<float>::pi / 180; const float u = x - 228, v = y - 342; return { 228 + u * std::cos(a) - v * std::sin(a), 342 + u * std::sin(a) + v * std::cos(a) }; }
juce::Rectangle<int> Neck::barBox(float f) const { const auto d = on(fretX(f), 334) - on(fretX(7), 334); return juce::Rectangle<float>((panel.style ? 809.f : 1012.f) + d.x - X, 205 + d.y - Y, 120, 215).getSmallestIntegerContainer().expanded(1); }
bool Neck::hitTest(int x, int y) { return barBox(fret).reduced(34, 24).contains(x, y); }
void Neck::step(float dt)
{
    due += dt; if (due < .015f) return; dt = juce::jmin(due, .05f); due = 0; phase += dt; auto &s = panel.proc.trio->steel; const float to = juce::jlimit(.6f, panel.style ? 19.0f : 23.0f, s.barAt.load()); fret += (to - fret) * juce::jmin(1.0f, dt * 38); if (std::abs(to - fret) < .002f) fret = to;
    if (std::abs(fretX(fret) - fretX(drawn)) > .12f) { repaint(barBox(drawn).getUnion(barBox(fret))); drawn = fret; }
    for (int i = 0; i < 6; i++) { const float l = std::pow(juce::jlimit(0.0f, 1.0f, s.shown[i].loud.load() * 14.0f), .5f); swing[i] += (l - swing[i]) * juce::jmin(1.0f, dt * (l > swing[i] ? 40.0f : 10.0f)); if (swing[i] < .02f) swing[i] = 0; if (swing[i] > 0 || was[i] > 0) { was[i] = swing[i]; const float y = 342 - 46 + 18.4f * (float)i; const auto a = on(121, y), b = on(fretX(fret), y); repaint(juce::Rectangle<float>(a, b).translated(-(float)X, -(float)Y).expanded(2, 9).getSmallestIntegerContainer()); } }
}
void Neck::paint(juce::Graphics &g)
{
    g.addTransform(juce::AffineTransform::translation(-(float)X, -(float)Y));
    { juce::Graphics::ScopedSaveState s(g); g.excludeClipRegion({ 252, 240, 169, 190 });      /* (the magnets reach over the strings) */
      for (int i = 0; i < 6; i++) { if (swing[i] <= 0) continue; const float y0 = 342 - 46 + 18.4f * (float)i, x1 = fretX(fret), y1 = 342 + (-46 + 18.4f * (float)i) * (1 - .07f * (x1 - 121) / 1454); const auto a = on(121, y0), b = on(x1, y1), m = (a + b) * .5f; const float amp = swing[i] * (4.6f - .4f * (float)i), wob = std::sin(phase * (31 + 7 * (float)i)) * .3f;
          for (int k = -3; k <= 3; k++) { juce::Path c; c.startNewSubPath(a); c.quadraticTo(m.x, m.y + 2 * amp * ((float)k / 3 + wob * .3f), b.x, b.y); g.setColour(Colour(0xffe9f2ea).withAlpha((std::abs(k) == 3 ? .30f : .12f) * juce::jmin(1.0f, .3f + swing[i]))); g.strokePath(c, juce::PathStrokeType(1.5f - .12f * (float)i)); } } }
    if (const auto &im = panel.look().bar; im.isValid()) { const auto d = on(fretX(fret), 334) - on(fretX(7), 334); g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality); g.setOpacity(1); g.drawImage(im, juce::Rectangle<float>((panel.style ? 809.f : 1012.f) + d.x, 205 + d.y, 120, 215)); }
}

Panel::Panel(LapProcessor &p) : proc(p), neck(*this)
{
    style = p.sixties() ? 1 : 0; setSize(W, H); setOpaque(true); { const auto m = pics::data("JosefinBold_ttf"); face = juce::Typeface::createSystemTypefaceFor(m.getData(), m.getSize()); }
    neck.setBounds(Neck::X, Neck::Y, Neck::W_, Neck::H_); addAndMakeVisible(neck);
    for (int i = 0; i < 12; i++) { auto *q = controls.add(new Control(*this, SLIDE + i, i)); q->setBounds(juce::roundToInt(KX0 + KDX * (float)i) - 60, (int)KY - 60, 120, 120); addAndMakeVisible(q); }
    for (int i = 0; i < 2; i++) { auto *q = controls.add(new Control(*this, i ? VOL : TONE, -1)); const auto c = i ? Neck::on(305, 481) : Neck::on(163, 484); q->setBounds(juce::roundToInt(c.x) - 34, juce::roundToInt(c.y) - 34, 68, 68); addAndMakeVisible(q); }
    auto key = [&](Key::Kind k, int w, int piece) { auto *q = keys.add(new Key(*this, k, w)); q->setBounds(place(piece)); addAndMakeVisible(q); }; for (int i = 0; i < 6; i++) key(Key::CARD, i, CARDS + i); { int i = 0; for (int w : { HOLD, SOLO, MPE, SPREAD }) key(Key::SWITCH, w, SMALL + i++); } key(Key::SWITCH, HIGH, HI); key(Key::SAVE, -1, SMALL + 4); key(Key::INIT, -2, SMALL + 5); key(Key::DRESS, 0, STY); key(Key::DRESS, 1, STY + 1);
    { int i = 0; for (int w : { WHEEL, MAGNET, STRINGS }) { auto *q = toggles.add(new Toggle(*this, w)); q->setBounds(place(SWT + i++)); addAndMakeVisible(q); } }
    help.withTuning(proc.tuning).withManual(kManual, "LAPIDAR"); help.setBounds(1050 - 21, 841 - 21, 42, 42); addAndMakeVisible(help); kofi.setBounds(1050 - 21, 903 - 21, 42, 42); addAndMakeVisible(kofi);
    entry.setBounds(NAME.reduced(3, 4)); entry.setFont(font(20)); entry.setJustification(juce::Justification::centred); entry.setInputRestrictions(24); entry.setSelectAllWhenFocused(true); entry.setTextToShowWhenEmpty("NAME", aqua().withAlpha(0.4f));
    entry.setColour(juce::TextEditor::backgroundColourId, Colour(0xff06110f)); entry.setColour(juce::TextEditor::outlineColourId, aqua().withAlpha(0.5f)); entry.setColour(juce::TextEditor::focusedOutlineColourId, aqua()); entry.setColour(juce::TextEditor::textColourId, ink()); entry.setColour(juce::TextEditor::highlightColourId, aqua().withAlpha(0.35f)); entry.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    entry.onReturnKey = [this] { done(true); }; entry.onEscapeKey = [this] { done(false); }; addChildComponent(entry);
    startTimerHz(60);
}
std::vector<szoom::Section> Panel::sections()
{
    std::vector<szoom::Section> v; for (auto &q : GROUPS) { const float x = KX0 + KDX * (float)q.from - 58, w = KDX * 3 + 116; v.push_back({ { x, 596, w, 194 }, juce::Rectangle<float>(x, 598, w, 24).withSizeKeepingCentre(130, 24) }); } return v;
}
juce::Rectangle<int> Panel::place(int i, bool six)
{
    if (i < SMALL) return six ? juce::Rectangle<int>(juce::roundToInt(467.f + 134.f * (float)i) - 1, 402, 136, 150) : juce::Rectangle<int>(juce::roundToInt(469.2f + 168.6f * (float)i) - 1, 402, 170, 150); if (i < SWT) return { 535 + 86 * (i - SMALL) - 43, 905 - 24, 86, 48 }; if (i >= STY) return { 1287 + 86 * (i - STY) - 43, 841 - 24, 86, 48 };
    return i == SWT ? juce::Rectangle<int>(36, 802, 170, 126) : i == SWT + 1 ? juce::Rectangle<int>(212, 802, 126, 126) : i == HI ? juce::Rectangle<int>(1094, 815, 86, 114) : i < SIGN ? juce::Rectangle<int>(346, 802, 126, 126) : six ? juce::Rectangle<int>(0, 44, 330, 186) : juce::Rectangle<int>(456, 4, 1036, 190);
}
/* the other place: other pictures, the cards where they lie there, the neck's own measure */
void Panel::restyle()
{
    style = proc.sixties() ? 1 : 0; for (auto *k : keys) k->setBounds(place(k->kind == Key::CARD ? CARDS + k->which : k->kind == Key::DRESS ? STY + k->which : k->kind == Key::SAVE ? SMALL + 4 : k->kind == Key::INIT ? SMALL + 5 : k->which == HIGH ? HI : SMALL + (k->which == HOLD ? 0 : k->which == SOLO ? 1 : k->which == MPE ? 2 : 3)));
    for (auto *k : keys) if (k->kind == Key::CARD) k->setTitle(rhythmName(k->which, style > 0)); entry.setColour(juce::TextEditor::outlineColourId, aqua().withAlpha(0.5f)); entry.setColour(juce::TextEditor::focusedOutlineColourId, aqua()); entry.setColour(juce::TextEditor::textColourId, ink()); entry.setColour(juce::TextEditor::highlightColourId, aqua().withAlpha(0.35f)); entry.setColour(juce::TextEditor::backgroundColourId, Colour(style ? 0xff14070a : 0xff06110f));
    closer.px = 0; if (size > 0) fit(size, near_); repaint(); for (auto *c : getChildren()) c->repaint(); if (dressed) dressed();
}
void Panel::shine(juce::Graphics &g, const juce::Component &c, int i, float o) const { const auto &im = look().piece[i]; if (o <= 0.004f || !im.isValid()) return; g.setOpacity(juce::jmin(1.0f, o)); g.drawImage(im, (place(i) - c.getPosition()).toFloat()); g.setOpacity(1); }
void Panel::fit(double s, double near)
{
    size = s; near_ = near; bool changed = zoomed != (near > 0); zoomed = near > 0; near = juce::jmin(near, 2.0);
    if (std::abs(s - plain[style].px) > 1e-4) { make(plain[style], s); changed = true; } if (zoomed && near <= s) near = s;
    if (zoomed && std::abs(near - closer.px) > 1e-4) { make(closer, near); changed = true; } if (changed) repaint();
}
/* a piece with soft edges; or only its light, to be added */
static juce::Image cutOut(const pics::Rgb &a, juce::Rectangle<int> r, float across, float feather, int light)
{
    juce::Image im(juce::Image::ARGB, juce::jmax(1, r.getWidth()), juce::jmax(1, r.getHeight()), true, juce::SoftwareImageType()); const juce::Image::BitmapData b(im, juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < r.getHeight(); y++) for (int x = 0; x < r.getWidth(); x++) {
        const int sx = r.getX() + x, sy = r.getY() + y; if (sx < 0 || sy < 0 || sx >= a.w || sy >= a.h) continue; const uint8_t *q = &a.p[(size_t)((sy * a.w + sx) * 3)]; float c[3] = { (float)q[0], (float)q[1], (float)q[2] }, al = 255;
        if (light) { const float k = juce::jlimit(0.0f, 1.0f, ((light > 1 ? c[0] - .95f * c[1] - 60 : c[1] - .8f * c[0] - 14)) / 90) * (light > 1 ? .55f : .62f); for (auto &v : c) v *= k; al = juce::jmax(c[0], c[1], c[2]); }
        auto soft = [](int n, int most, float f) { const float v = juce::jlimit(0.0f, 1.0f, ((float)juce::jmin(n, most - 1 - n) + .5f) / juce::jmax(1.0f, f)); return v * v * (3 - 2 * v); }; const float k = soft(x, r.getWidth(), across) * soft(y, r.getHeight(), feather);
        ((juce::PixelARGB *)b.getPixelPointer(x, y))->setARGB((uint8_t)(k * al), (uint8_t)juce::jmin(k * al, k * c[0]), (uint8_t)juce::jmin(k * al, k * c[1]), (uint8_t)juce::jmin(k * al, k * c[2])); }
    return im;
}
void Panel::make(Look &l, double s)
{
    const int w = juce::jmax(1, juce::roundToInt(W * s)), h = juce::jmax(1, juce::roundToInt(H * s)); l.px = s; const juce::String pre = style ? "s60_" : ""; const bool six = style > 0; pics::Rgb a[3], sheet[3], cover[3]; const pics::Rgb raw = pics::unpack(pics::load(pre + "panel_jpg")); const char *kinds[] = { "knob0", "knob1", "knob2" }, *covers[] = { "cover0", "cover1", "cover2" };
    auto onto = [&pre](pics::Rgb &d, const char *n, int x, int y) { const auto q = pics::unpack(pics::load(pre + n)); for (int j = 0; j < q.h && y + j < d.h; j++) std::copy_n(&q.p[(size_t)(j * q.w * 3)], (size_t)(juce::jmin(q.w, d.w - x) * 3), &d.p[(size_t)(((y + j) * d.w + x) * 3)]); };
    pics::each(7, [&](int i) { if (i < 3) { pics::Rgb t; const pics::Rgb *from = &raw; if (i > 0) { t = raw; if (i == 1) { onto(t, "lit0_jpg", 900, 784); onto(t, "lit1_jpg", 960, 1740); onto(t, "lit2_jpg", 2184, 1624); if (!six) onto(t, "t1_jpg", 60, 1592); } else if (!six) onto(t, "t2_jpg", 672, 1592); from = &t; } a[i].w = w; a[i].h = h; a[i].p.resize((size_t)(w * h * 3)); pics::scale(from->p.data(), from->w, from->h, from->w * 3, a[i].p.data(), w, h, 3); }
        else if (i < 6) { sheet[i - 3] = pics::unpack(pics::load(pre + kinds[i - 3] + "_jpg")); cover[i - 3] = pics::unpack(pics::load(pre + covers[i - 3] + "_png")); } else l.bar = pics::clear(pre + "bar_png", juce::jmax(1, juce::roundToInt(120 * s)), juce::jmax(1, juce::roundToInt(215 * s))); });
    l.dark = pics::finished(pics::image(a[0])); l.bar = pics::finished(l.bar); juce::Image out[PIECES]; std::vector<juce::Image> g((size_t)(3 * FRAMES)); const int k = juce::jmax(1, juce::roundToInt(120 * s));
    pics::each(PIECES + 3 * FRAMES, [&](int i) {
        if (i < PIECES) { const auto r = place(i, six); const auto q = juce::Rectangle<int>::leftTopRightBottom(juce::roundToInt(r.getX() * s), juce::roundToInt(r.getY() * s), juce::roundToInt(r.getRight() * s), juce::roundToInt(r.getBottom() * s)); out[i] = cutOut(a[i == SIGN ? 0 : i == SWT + 3 ? 2 : 1], q, (float)((i < SMALL ? six ? 22 : 30 : i < SWT ? 7 : i < SIGN ? 5 : i != SIGN ? 7 : 26) * s), (float)((i < SMALL ? 5 : i < SWT ? 7 : i < SIGN ? 5 : i != SIGN ? 7 : 26) * s), i == SIGN ? six ? 2 : 1 : 0)      /* (across a card wide: in the lit picture its neighbours shine too) */; return; }
        const int n = i - PIECES, kd = n / FRAMES, f = n % FRAMES; const auto &c = sheet[kd], &m = cover[kd]; if (c.w < 1920 || m.w < 1920) return; std::vector<uint8_t> from(240 * 240 * 4), to((size_t)(k * k * 4)); uint8_t *o = from.data();
        for (int y = 0; y < 240; y++) for (int x = 0; x < 240; x++, o += 4) { const size_t j = (size_t)(((f / 8 * 240 + y) * c.w + f % 8 * 240 + x) * 3); o[3] = m.p[j]; for (int z = 0; z < 3; z++) o[z] = juce::jmin(o[3], c.p[j + (size_t)z]); }
        pics::scale(from.data(), 240, 240, 240 * 4, to.data(), k, k, 4); juce::Image im(juce::Image::ARGB, k, k, true, juce::SoftwareImageType()); { juce::Image::BitmapData b(im, juce::Image::BitmapData::writeOnly); const uint8_t *q = to.data(); for (int y = 0; y < k; y++) for (int x = 0; x < k; x++, q += 4) ((juce::PixelARGB *)b.getPixelPointer(x, y))->setARGB(q[3], juce::jmin(q[0], q[3]), juce::jmin(q[1], q[3]), juce::jmin(q[2], q[3])); } g[(size_t)n] = im; });
    for (int i = 0; i < PIECES; i++) l.piece[i] = pics::finished(out[i]); for (int i = 0; i < 3 * FRAMES; i++) l.grip[i / FRAMES][i % FRAMES] = g[(size_t)i].isValid() ? pics::finished(g[(size_t)i]) : juce::Image();
}
void Panel::paint(juce::Graphics &g)
{
    if (const auto &d = look().dark; d.isValid()) { g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality); g.setOpacity(1); g.drawImage(d, juce::Rectangle<float>(0, 0, W, H)); } else g.fillAll(juce::Colours::black); const auto clip = g.getClipBounds();
    if (neonShown > 0 && clip.intersects(place(SIGN))) { g.setOpacity(juce::jmin(1.0f, neonShown)); g.drawImage(look().piece[SIGN], place(SIGN).toFloat()); g.setOpacity(1); }
    if (!clip.intersects(DISPLAY)) return; const juce::String t = shown >= 0 ? nameOf(shown, style > 0) + "   " + shownAs(shown, proc.value(shown), style > 0) : note.isNotEmpty() ? note : !proc.loaded() ? juce::String("LOADING") : soundName(); const bool side = shown < 0 && note.isEmpty() && chord.isNotEmpty();
    { auto r = NAME.toFloat().translated(0, 3); if (side) r = r.withTrimmedRight(74).withTrimmedLeft(20); auto f = font(30, .05f); if (const float w = juce::GlyphArrangement::getStringWidth(f, t), room = r.getWidth() - 8; w > room) f = f.withHeight(juce::jmax(17.0f, 30 * room / w)); g.setFont(f); glowText(g, aqua(), t, r, ink()); }
    if (side) { g.setFont(font(20, .02f)); glowText(g, aqua(), chord, { 846, 819, 86, 50 }, aqua(), .95f, juce::Justification::centredRight); }
    auto arrow = [&](juce::Rectangle<int> b, float d) { const auto c = b.getCentre().toFloat(); juce::Path p; p.addTriangle(c.x - d * 5, c.y - 9, c.x - d * 5, c.y + 9, c.x + d * 8, c.y); for (int i = 3; i > 0; i--) { g.setColour(aqua().withAlpha(.13f)); g.strokePath(p, juce::PathStrokeType((float)i * 3)); } g.setColour(ink()); g.fillPath(p); }; arrow(PREV, -1); arrow(NEXT, 1);
}
void Panel::show(int p) { shown = p; repaint(DISPLAY); }
void Panel::say(const juce::String &t, double ms) { note = t; noteEnd = juce::Time::getMillisecondCounterHiRes() + ms; repaint(DISPLAY); }
void Panel::set(int p, float v) { auto *q = proc.param(p); const float to = q->convertTo0to1(v); if (std::abs(to - q->getValue()) < 1e-6f) return; swtd::gestureTouch(this, q); q->setValueNotifyingHost(to); }
/* the row: the built-in sounds, then the player's own */
void Panel::step(int d)
{
    done(false); const auto own = userpresets::names(); const int f = proc.getNumPrograms(), n = f + own.size(); const auto u = proc.userName(); const int at = u.isNotEmpty() && own.contains(u) ? f + own.indexOf(u) : proc.program.load(), to = (at + d + n) % n;
    if (to < f) proc.setCurrentProgram(to); else userpresets::load(proc, own[to - f]);
}
void Panel::askName() { entry.setText(proc.userName(), false); entry.setVisible(true); entry.grabKeyboardFocus(); repaint(DISPLAY); }
void Panel::done(bool keep)
{
    if (!entry.isVisible()) return;
    const auto t = entry.getText(); if (keep && t.trim().isEmpty()) return;
    entry.setVisible(false); repaint(DISPLAY); if (keep) say(userpresets::save(proc, t, proc.userName()).isNotEmpty() ? "SAVED" : "NOT SAVED");
}
void Panel::menu()
{
    enum { ASK = 1, OVER, DEL, OPEN, FACTORY = 100, OCTS = 200, KEYS = 300, TUNES = 500, ROOTS = 520, OWN = 1000 }; const auto u = proc.userName(); const auto own = userpresets::names(); juce::PopupMenu m;
    for (int i = 0; i < proc.getNumPrograms(); i++) { if (i == 0 || i == 4) m.addSectionHeader(i ? "60s" : "DIRTY"); m.addItem(FACTORY + i, proc.getProgramName(i), true, u.isEmpty() && i == proc.program); }
    if (!own.isEmpty()) { m.addSectionHeader("YOUR SOUNDS"); for (int i = 0; i < own.size(); i++) m.addItem(OWN + i, own[i], true, own[i] == u); }
    m.addSeparator(); if (u.isNotEmpty()) m.addItem(OVER, "Save \"" + u + "\""); m.addItem(ASK, "Save as..."); if (u.isNotEmpty() && own.contains(u)) { juce::PopupMenu d; d.addItem(DEL, "Yes, delete it"); m.addSubMenu("Delete \"" + u + "\"", d); } m.addItem(OPEN, "Open the folder");
    { m.addSeparator(); juce::PopupMenu d, q; for (int i = 0; i < lap::NSCALE; i++) { d.addItem(TUNES + i, shownAs(SCALE, (float)i), true, proc.choice(SCALE) == i); if (i == 0) d.addSeparator(); } for (int i = 0; i <= 12; i++) { q.addItem(ROOTS + i, i == 0 ? juce::String("AUTO: the white keys, or what your chords say") : shownAs(KEY, (float)i), true, proc.choice(KEY) == i); if (i == 0) q.addSeparator(); }
      m.addSubMenu("Scale: " + shownAs(SCALE, proc.value(SCALE)), d); { const int h = proc.trio->har.home; const bool heard = proc.choice(KEY) == 0 && h >= 0; m.addSubMenu("Key of the scale: " + shownAs(KEY, proc.value(KEY)) + (heard ? ", now " + chordName(h << 8) + " major / " + chordName(((h + 9) % 12) << 8) + " minor" : juce::String()), q); } }
    { juce::PopupMenu d; for (int n = 36; n <= 84; n++) d.addItem(KEYS + n, keyName(n) + (n == 60 ? "   (middle C)" : ""), true, proc.choice(SPLIT) == n); m.addSeparator(); { juce::PopupMenu o; static const char *t[] = { "2 octaves lower", "1 octave lower", "As played", "1 octave higher" }; const int at = juce::jlimit(-2, 1, proc.choice(OCTAVE)); for (int i = 1; i >= -2; i--) o.addItem(OCTS + 2 + i, t[i + 2], true, i == at); m.addSubMenu(juce::String("Melody sounds: ") + t[at + 2], o); } m.addSubMenu("The melody begins at the key " + keyName(proc.choice(SPLIT)), d); }
    juce::Component::SafePointer<Panel> me(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(DISPLAY)), [me, own, u](int r) {
        if (me == nullptr || r == 0) return;
        auto &p = me->proc;
        if (r >= OWN) userpresets::load(p, own[r - OWN]); else if (r >= TUNES) { if (r >= ROOTS) me->set(KEY, (float)(r - ROOTS)); else me->set(SCALE, (float)(r - TUNES)); me->say("SCALE   " + (p.choice(SCALE) == 0 ? juce::String("OFF") : shownAs(KEY, p.value(KEY)) + " " + shownAs(SCALE, p.value(SCALE)))); } else if (r >= KEYS) { me->set(SPLIT, (float)(r - KEYS)); me->say("MELODY FROM " + keyName(r - KEYS)); } else if (r >= OCTS) { me->set(OCTAVE, (float)(r - OCTS - 2)); me->say("MELODY OCTAVE " + shownAs(OCTAVE, p.value(OCTAVE))); } else if (r >= FACTORY) p.setCurrentProgram(r - FACTORY); else if (r == ASK) me->askName();
        else if (r == OVER) me->say(userpresets::save(p, u, u).isNotEmpty() ? "SAVED" : "NOT SAVED"); else if (r == DEL) { userpresets::file(u).moveToTrash(); p.setCurrentProgram(p.program); }
        else if (r == OPEN) { userpresets::folder().createDirectory(); userpresets::folder().startAsProcess(); }
    });
}
void Panel::save() { if (entry.isVisible()) done(true); else askName(); }
juce::String Panel::at(juce::Point<int> p) const { return NAME.contains(p) ? "THE DISPLAY" : ""; }
void Panel::mouseDown(const juce::MouseEvent &e) { const auto q = e.getPosition(); if (PREV.contains(q)) step(-1); else if (NEXT.contains(q)) step(1); else if (DISPLAY.contains(q)) menu(); else done(false); }
void Help::paint(juce::Graphics &g) { if (isMouseOver()) { const auto c = getLocalBounds().toFloat().reduced(2); if (auto *p = dynamic_cast<Panel *>(getParentComponent())) g.setColour(p->aqua().withAlpha(.35f)); g.drawEllipse(c, 2.5f); } }      /* (the button itself is part of the picture) */
void Coffee::paint(juce::Graphics &g) { if (isMouseOver()) { const auto c = getLocalBounds().toFloat().reduced(2); if (auto *p = dynamic_cast<Panel *>(getParentComponent())) g.setColour(p->aqua().withAlpha(.35f)); g.drawEllipse(c, 2.5f); } }
void Panel::tick(float dt)
{
    if ((style > 0) != proc.sixties()) restyle(); neck.step(dt); for (auto *k : keys) k->tick(dt); for (auto *k : toggles) k->tick(); { const float to = proc.trio->glow; neon += (to - neon) * juce::jmin(1.0f, dt * (to > neon ? 16.0f : 4.0f)); if (neon < .01f) neon = 0; const float q = std::round(neon * 28) / 28; if (std::abs(q - neonShown) > 1e-4f) { neonShown = q; repaint(place(SIGN)); } }
    for (auto *c : controls) { auto *p = proc.param(c->param); if (std::abs(p->getValue() - c->drawn) > 1e-5f) { c->repaint(); if (c->param == shown) repaint(DISPLAY); } else if (proc.midiLearn.isLearning(p->getParameterIndex())) c->repaint(); }
    if (const auto c = proc.trio->two.beating ? chordName(proc.trio->two.name) : juce::String(); c != chord) { chord = c; repaint(DISPLAY); }
    if (note.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() > noteEnd) { note = {}; repaint(DISPLAY); }
    if (const auto now = proc.loaded() ? soundName() : juce::String("LOADING"); seen != now) { seen = now; repaint(DISPLAY); }
}
void Panel::timerCallback() { const double now = juce::Time::getMillisecondCounterHiRes(); const float dt = last > 0 ? (float)juce::jlimit(0.001, 0.05, (now - last) * 0.001) : 0.016f; last = now; tick(dt); }

LapEditor::LapEditor(LapProcessor &p) : AudioProcessorEditor(p), panel(p), zoom(*this, panel, Panel::W, Panel::H, panel.aqua(), panel.aqua()), proc(p)
{
    addAndMakeVisible(panel); zoom.setSections(Panel::sections()); panel.dressed = [this] { zoom.setColour(panel.aqua()); };
    setResizable(true, true); setResizeLimits(Panel::W * 2 / 5, Panel::H * 2 / 5, Panel::W * 2, Panel::H * 2); getConstrainer()->setFixedAspectRatio((double)Panel::W / Panel::H);
    const bool kept = proc.uiScale > 0.1; double s = kept ? proc.uiScale : winsize::last(0);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) { const auto a = d->userArea; const double part = s > 0.1 ? 0.92 : 0.70, most = juce::jmin(a.getWidth() * part / Panel::W, a.getHeight() * part / Panel::H); s = s > 0.1 ? juce::jmin(s, most) : juce::jmin(1.0, most); }
    if (s <= 0.1) s = 0.8;
    s = juce::jlimit(0.4, 2.0, s); setSize(juce::roundToInt(Panel::W * s), juce::roundToInt(Panel::H * s)); ready = true; sharp();
    tips = std::make_unique<swtd::Tips>(this, "lapidar", kTips);
    tips->setFinder([this](juce::Component &c, juce::Point<int> at) {
        swtd::Found f; if (auto *k = dynamic_cast<Control *>(&c)) { f.param = proc.param(k->param); f.label = nameOf(k->param, panel.style > 0); }
        else if (auto *b = dynamic_cast<Key *>(&c)) f.label = b->kind == Key::CARD ? rhythmName(b->which, panel.style > 0) : b->kind == Key::DRESS ? juce::String("STYLE") : b->kind == Key::SAVE ? "SAVE" : b->kind == Key::INIT ? "INIT" : DEF[b->which].name;
        else if (auto *t = dynamic_cast<Toggle *>(&c)) f.label = DEF[t->param].name; else if (&c == &panel.neck) f.label = "THE BAR"; else if (&c == &panel) f.label = panel.at(at);
        return f; });
    values = std::make_unique<swtd::ValueEntry>(this, *tips);
    welcome::firstRun("LAPIDAR", false);
    if (welcome::pending("LAPIDAR")) {
        welcome::Card::Info i; i.plugin = "LAPIDAR"; i.title = "Lapidar"; i.signature = { "DRIVE-IN", "TWO STRAWS", "TAIL LIGHTS" }; i.glow = panel.aqua();
        card = std::make_unique<welcome::Card>(i); card->onClose = [me = juce::Component::SafePointer<LapEditor>(this)] { if (me != nullptr) me->card.reset(); }; addAndMakeVisible(*card); card->setBounds(getLocalBounds());
    }
}
LapEditor::~LapEditor() { stopTimer(); if (proc.uiScale > 0.1) winsize::remember(proc.uiScale); }
double LapEditor::wanted() const
{
    double screen = 1; if (auto *d = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds())) screen = d->scale;
    return juce::jlimit(0.3, 2.5, (double)getWidth() / Panel::W * screen * (double)juce::jmax(0.1f, juce::Component::getApproximateScaleFactorForComponent(this)));
}
void LapEditor::timerCallback()      /* also when the window moves to a screen with other pixels */
{
    const double s = wanted(), near = zoom.zoomedSection() < 0 ? 0.0 : s * panel.getTransform().mat00 * Panel::W / juce::jmax(1, getWidth());
    if (std::abs(near - nearBefore) < 1e-4) panel.fit(s, near);      /* (under way to a section: wait) */
    nearBefore = near; startTimer(150);
}
void LapEditor::resized()
{
    const float s = (float)getWidth() / (float)Panel::W; panel.setTopLeftPosition(0, 0); zoom.resized(); if (card != nullptr) card->setBounds(getLocalBounds());
    if (ready) { proc.uiScale = s; startTimer(160); }       /* while it is drawn larger the pictures only stretch */
}
