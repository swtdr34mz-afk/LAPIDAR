/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (LAPIDAR) */
#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace lpp;
namespace { constexpr int RING = 8192, TAP = 32, PHASE = 512; constexpr float LEVEL = .74f; }

juce::String lpp::keyName(int n) { static const char *k[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; return k[n % 12] + juce::String(n / 12 - 2); }
juce::String lpp::chordName(int c) { if (c < 0) return {}; static const char *k[] = { "C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" }; const int q = c & 255; return juce::String(k[(c >> 8) % 12]) + (q == 255 ? "*" : lap::Chord::kindName(q)); }
juce::String lpp::rhythmName(int i, bool sixties) { return (sixties ? lap::RHYTHMS60 : lap::RHYTHMS)[lap::rhythmFor(i)].name; }
juce::String lpp::nameOf(int p, bool sixties) { return sixties && p == DIRT ? "DRIVE" : sixties && p == SPRING ? "CHAMBER" : DEF[p].name; }
juce::String lpp::shownAs(int p, float v, bool sixties) { const int i = juce::roundToInt(v); if (p == RHYTHM) return rhythmName(i, sixties); if (p == SCALE && sixties) return lap::SCALES60[juce::jlimit(0, lap::NSCALE - 1, i)].name; if (p == WHEEL && sixties) return i ? "BAR" : "VIBRATO"; return shownAs(p, v); }
juce::String lpp::shownAs(int p, float v)
{
    const int i = juce::roundToInt(v);
    if (p == RHYTHM) return lap::RHYTHMS[lap::rhythmFor(i)].name;
    if (p == WHEEL) return i ? "BAR" : "VIBRATO";
    if (p == STRINGS) return i >= 3 ? juce::String("KEYS") : juce::String(juce::jlimit(1, 3, i + 1));
    if (p == SPLIT) return keyName(juce::jlimit(0, 127, i));
    if (p == OCTAVE) return (i > 0 ? "+" : "") + juce::String(i);
    if (p == SCALE) return lap::SCALES[juce::jlimit(0, lap::NSCALE - 1, i)].name;
    if (p == KEY) return i <= 0 ? juce::String("AUTO") : chordName(((i - 1) % 12) << 8);
    if (p == STYLE) return i ? "60s" : "DIRTY";
    if (isChoice(p)) return i ? "ON" : "OFF";
    if (p == VOL) return (v > .05f ? "+" : "") + juce::String(v, 1) + " dB";
    return juce::String(juce::roundToInt(100 * v)) + " %";
}
juce::AudioProcessorValueTreeState::ParameterLayout LapProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int p = 0; p < NPARAM; p++) {
        auto &d = DEF[p]; const juce::ParameterID id { d.id, 1 }; const auto name = juce::String(d.name).toLowerCase();
        if (isChoice(p)) { juce::StringArray a; for (int i = 0; i <= (int)d.hi; i++) a.add(shownAs(p, (float)i)); l.add(std::make_unique<juce::AudioParameterChoice>(id, name, a, (int)startOf(p, true))); continue; }
        l.add(std::make_unique<juce::AudioParameterFloat>(id, name, juce::NormalisableRange<float>(d.lo, d.hi, p == SPLIT || p == OCTAVE ? 1.f : 0.f), startOf(p, true), juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([p](float v, int) { return shownAs(p, v); })
            .withValueFromStringFunction([p](const juce::String &t) { if (p == SPLIT) { for (int n = 0; n < 128; n++) if (keyName(n).equalsIgnoreCase(t.trim())) return (float)n; return t.getFloatValue(); } return p == VOL || p == OCTAVE ? t.getFloatValue() : t.getFloatValue() / 100; })));
    }
    return l;
}
LapProcessor::LapProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "LAPIDAR", layout())
{
    for (int p = 0; p < NPARAM; p++) { params[p] = apvts.getParameter(DEF[p].id); raw[p] = apvts.getRawParameterValue(DEF[p].id); }
    trio = std::make_unique<lap::Trio>(); clicks.ensureSize(2048); clicked.ensureSize(2048); tones->need();
}
bool LapProcessor::isBusesLayoutSupported(const BusesLayout &l) const { auto o = l.getMainOutputChannelSet(); return o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo(); }
void LapProcessor::prepareToPlay(double sr, int)
{
    tones->need(); made = false; trio->prepare(&tones->tank); same = std::abs(sr - 48000.0) < .5; stepBy = 48000.0 / sr; for (auto &r : ring) r.assign(RING, 0.f); wrote = 0; readAt = 0;
    const double cut = juce::jmin(1.0, sr / 48000.0) * .94; sincs.assign((PHASE + 1) * TAP, 0.f);
    for (int p = 0; p <= PHASE; p++) { double sum = 0; for (int t = 0; t < TAP; t++) { const double x = t - (TAP / 2 - 1) - (double)p / PHASE, y = juce::MathConstants<double>::pi * x * cut, w = .5 + .5 * std::cos(juce::MathConstants<double>::pi * juce::jlimit(-1.0, 1.0, x / (TAP / 2))); const double v = (std::abs(y) < 1e-9 ? 1.0 : std::sin(y) / y) * w; sincs[(size_t)(p * TAP + t)] = (float)v; sum += v; } for (int t = 0; t < TAP; t++) sincs[(size_t)(p * TAP + t)] /= (float)sum; }
    guard.prepare((float)sr, .74f); vol = juce::Decibels::decibelsToGain(value(VOL), -30.0f); asleep = 1 << 20;
    setLatencySamples((int)(sr * .002) + (same ? 0 : (int)(TAP / 2 / stepBy))); controls();
}
void LapProcessor::controls()
{
    auto &k = trio->k; k.slide = value(SLIDE); k.glide = value(GLIDE); k.vib = value(VIB); k.sustain = value(SUSTAIN); k.guitar = value(GUITAR); k.bass = value(BASS); k.swing = value(SWING); k.loose = value(LOOSE); k.dirt = value(DIRT); k.tremolo = value(TREMOLO); k.spring = value(SPRING); k.room = value(ROOM); k.tone = value(TONE);
    k.rhythm = choice(RHYTHM); k.bar = choice(WHEEL) > 0; k.magnet = choice(MAGNET) > 0; k.sixties = choice(STYLE) > 0; k.autos = choice(STRINGS) == 3; k.strings = std::min(choice(STRINGS) + 1, 3); k.hold = choice(HOLD) > 0; k.solo = choice(SOLO) > 0; if (const bool m = choice(MPE) > 0; m != k.mpe) { k.mpe = m; trio->steel.quiet(); }      /* (a held key would be let go on another channel) */ k.spread = choice(SPREAD) > 0; k.split = choice(SPLIT); trio->har.tune = choice(SCALE); trio->har.tonic = choice(KEY) - 1; trio->har.octave = choice(OCTAVE) + (choice(HIGH) > 0 ? 1 : 0); trio->bpm = bpm;
}
/* 64 more samples of the three */
void LapProcessor::more()
{
    float L[lap::Q], R[lap::Q]; controls(); trio->rolling = rolling; trio->ppq = ppq0 + ((double)wrote - read0) / 48000.0 * bpm / 60.0; if (made && trio->busy()) asleep = 0; else if (asleep < 1 << 20) { asleep++; if (asleep > 750 && asleep < 1 << 19 && (asleep & 255) == 0 && trio->rest() < 2e-5f) asleep = 1 << 19; }      /* the spring and the room ring out first */
    if (!made || asleep >= 1 << 19 || asleep > 750 * 30) { std::fill(L, L + lap::Q, 0.f); std::fill(R, R + lap::Q, 0.f); trio->glow = 0; } else trio->render(L, R);
    for (int i = 0; i < lap::Q; i++) { const auto k = (size_t)((wrote + i) & (RING - 1)); ring[0][k] = L[i] * LEVEL; ring[1][k] = R[i] * LEVEL; if (!std::isfinite(L[i]) || !std::isfinite(R[i])) { ring[0][k] = ring[1][k] = 0; asleep = -1; } }
    wrote += lap::Q; if (asleep < 0) { trio->prepare(&tones->tank); asleep = 0; }
}
void LapProcessor::handle(const juce::MidiMessage &m)
{
    if (!made) return; auto &b = *trio; const int ch = juce::jlimit(1, 16, m.getChannel()); const bool own = value(MPE) > .5f && ch > 1;
    if (m.isNoteOn()) { const int n = m.getNoteNumber(); if (tuning.skips(n)) return; if (asleep >= 1 << 19) trio->awake = true; asleep = 0; if (own) b.steel.chNow[ch] = b.steel.chBend[ch]; b.on(n, m.getFloatVelocity(), own ? ch : 1); }
    else if (m.isNoteOff()) b.off(m.getNoteNumber(), own ? ch : 1);
    else if (m.isPitchWheel()) { const float x = (float)(m.getPitchWheelValue() - 8192) / 8192.f; if (own) b.steel.chBend[ch] = x; else b.steel.bendTo = x; }
    else if (m.isChannelPressure()) b.steel.press = (float)m.getChannelPressureValue() / 127.f; else if (m.isAftertouch()) b.steel.press = (float)m.getAfterTouchValue() / 127.f;
    else if (m.isAllSoundOff() || m.isAllNotesOff()) b.quiet();
    else if (m.isController()) { const float x = (float)m.getControllerValue() / 127.f; if (m.getControllerNumber() == 1) b.steel.wheel = x; else if (m.getControllerNumber() == 64) b.steel.pedal(x >= .5f); }
}
void LapProcessor::processBlock(juce::AudioBuffer<float> &buf, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); tuning.update(); trio->semis = tuning.semis; if (isNonRealtime() && !loaded()) tones->wait(30000); if (!made && loaded()) { trio->prepare(&tones->tank); made = true; } controls();      /* (a switch and a key in the same moment: the switch first) */
    rolling = false; if (auto *h = getPlayHead()) if (const auto p = h->getPosition()) { if (const auto t = p->getBpm()) bpm = juce::jlimit(20.0, 400.0, *t); if (const auto t = p->getTimeSignature(); t && t->numerator > 0 && t->denominator > 0) trio->meter = 4.0 * t->numerator / t->denominator; if (p->getIsPlaying()) if (const auto q = p->getPpqPosition()) { rolling = true; ppq0 = *q; read0 = readAt; } }
    float *l = buf.getNumChannels() > 0 ? buf.getWritePointer(0) : nullptr, *r = buf.getNumChannels() > 1 ? buf.getWritePointer(1) : nullptr; if (l == nullptr) return; const float to = juce::Decibels::decibelsToGain(value(VOL), -30.0f), kv = 1 - std::exp(-1.f / (.02f * (float)getSampleRate()));
    auto out = [&](int from, int till) {
        for (int i = from; i < till; i++) {
            float x, y; if (same) { const auto k = (juce::int64)readAt; while (wrote <= k) more(); x = ring[0][(size_t)(k & (RING - 1))]; y = ring[1][(size_t)(k & (RING - 1))]; readAt += 1; }
            else { const auto k = (juce::int64)readAt; while (wrote <= k + TAP) more(); const double f = (readAt - (double)k) * PHASE; const int p = (int)f; const float w = (float)(f - p); const float *a = &sincs[(size_t)(p * TAP)], *b = p < PHASE ? a + TAP : a; x = y = 0; for (int t = 0; t < TAP; t++) { const float c = a[t] + w * (b[t] - a[t]); const auto q = (size_t)((k + t) & (RING - 1)); x += c * ring[0][q]; y += c * ring[1][q]; } readAt += stepBy; }
            vol += (to - vol) * kv; x *= vol; y *= vol; guard.run(x, y); auto safe = [](float v) { return v > .9f ? .9f + .07f * std::tanh((v - .9f) / .07f) : v < -.9f ? -.9f + .07f * std::tanh((v + .9f) / .07f) : v; }; x = safe(x); y = safe(y); if (r != nullptr) { l[i] = x; r[i] = y; } else l[i] = .5f * (x + y); } };
    clicked.clear(); { const juce::SpinLock::ScopedTryLockType t(clickLock); if (t.isLocked()) clicked.swapWith(clicks); } for (const auto meta : clicked) handle(meta.getMessage());
    int pos = 0; for (const auto meta : midi) { const int at = juce::jlimit(0, n, meta.samplePosition); if (at > pos) { out(pos, at); pos = at; } if (meta.numBytes > 3) continue; const auto m = meta.getMessage(); if (!midiLearn.handle(m, *this, value(MPE) > .5f && m.getChannel() > 1)) handle(m); }
    if (pos < n) out(pos, n); for (int ch = 2; ch < buf.getNumChannels(); ch++) buf.clear(ch, 0, n);
}
void LapProcessor::setCurrentProgram(int i)
{
    if (i < 0 || i >= getNumPrograms()) return;
    program = i; setUserName({}); float v[NPARAM]; for (int p = 0; p < NPARAM; p++) v[p] = DEF[p].def; for (auto &s : presets()[(size_t)i].set) v[s.p] = s.v;
    if (const int to = (int)v[STYLE], now = choice(STYLE); to != now) { hands(now, to); }
    for (int p = 0; p < NPARAM; p++) if (ofTheSound(p)) params[p]->setValueNotifyingHost(params[p]->convertTo0to1(v[p]));
}
/* HIGH and the scale belong to the side, not to the sound: the drive-in begins high and in SUNSET, the beach bar as it always did */
void LapProcessor::hands(int now, int to)
{
    auto &a = own[now]; a = { true, choice(HIGH), choice(SCALE) }; const auto b = own[to].been ? own[to] : Own { true, to, to }; for (auto [p, v] : { std::pair<int, int> { HIGH, b.high }, { SCALE, b.scale } }) params[p]->setValueNotifyingHost(params[p]->convertTo0to1((float)v));
}
void LapProcessor::dress(int style)
{
    const int now = choice(STYLE); if (style == now || style < 0 || style > 1) return; auto &a = left[now]; a.been = true; a.program = program; a.user = userName(); for (int p = 0; p < NPARAM; p++) a.v[p] = value(p);
    auto &b = left[style]; if (!b.been) { setCurrentProgram(FIRST[style]); return; }
    hands(now, style); program = b.program; setUserName(b.user); for (int p = 0; p < NPARAM; p++) if (ofTheSound(p)) params[p]->setValueNotifyingHost(params[p]->convertTo0to1(p == STYLE ? (float)style : b.v[p]));
}
void LapProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto st = apvts.copyState(); st.setProperty("uiScale", uiScale, nullptr); st.setProperty("program", program.load(), nullptr); st.setProperty("user", userName(), nullptr); midiLearn.save(st, *this); tuning.save(st);
    if (auto x = st.createXml()) copyXmlToBinary(*x, dest);
}
void LapProcessor::setStateInformation(const void *data, int size)
{
    if (auto x = getXmlFromBinary(data, size)) if (x->hasTagName(apvts.state.getType())) { auto t = juce::ValueTree::fromXml(*x); uiScale = (double)t.getProperty("uiScale", 0.0); program = juce::jlimit(0, getNumPrograms() - 1, (int)t.getProperty("program", 0)); setUserName(t.getProperty("user", "").toString()); midiLearn.load(t, *this); tuning.load(t);
        /* a song from before STYLE: it was made on the beach. What it does not know is as it was then, not as a new LAPIDAR begins */
        for (int p = 0; p < NPARAM; p++) if (!t.getChildWithProperty("id", DEF[p].id).isValid()) { juce::ValueTree c("PARAM"); c.setProperty("id", DEF[p].id, nullptr); c.setProperty("value", DEF[p].def, nullptr); t.appendChild(c, nullptr); }
        apvts.replaceState(t); }
}
juce::AudioProcessorEditor *LapProcessor::createEditor() { return new LapEditor(*this); }
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new LapProcessor(); }
