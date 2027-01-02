/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (LAPIDAR) */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "Tones.h"
#include "guard.h"
#include "SwtdMidiLearn.h"
#include "SwtdTuning.h"

namespace lpp {
enum Param { SLIDE, GLIDE, VIB, SUSTAIN, GUITAR, BASS, SWING, LOOSE, DIRT, TREMOLO, SPRING, ROOM, TONE, VOL, RHYTHM, WHEEL, MAGNET, STRINGS, HOLD, SOLO, MPE, SPREAD, SCALE, KEY, SPLIT, OCTAVE, HIGH, STYLE, NPARAM };
juce::String shownAs(int param, float value); juce::String shownAs(int param, float value, bool sixties); juce::String nameOf(int param, bool sixties); juce::String rhythmName(int i, bool sixties); juce::String keyName(int note); juce::String chordName(int packed);
inline bool ofTheSound(int p) { return p != VOL && p != MPE && p != HOLD && p != SCALE && p != KEY && p != SPLIT && p != OCTAVE && p != HIGH; }
inline bool isChoice(int p) { return (p >= RHYTHM && p < SPLIT) || p == HIGH || p == STYLE; }
struct Def { const char *id, *name; float lo, hi, def; };
inline const Def DEF[NPARAM] = {
    { "slide", "SLIDE", 0, 1, 0 }, { "glide", "GLIDE", 0, 1, .68f }, { "vib", "VIBRATO", 0, 1, .55f }, { "sustain", "SUSTAIN", 0, 1, .66f },
    { "guitar", "GUITAR", 0, 1, .62f }, { "bass", "BASS", 0, 1, .70f }, { "swing", "SWING", 0, 1, .55f }, { "loose", "LOOSE", 0, 1, .50f },
    { "dirt", "DIRT", 0, 1, .74f }, { "tremolo", "TREMOLO", 0, 1, .18f }, { "spring", "SPRING", 0, 1, .33f }, { "room", "ROOM", 0, 1, .27f },
    { "tone", "TONE", 0, 1, .80f }, { "vol", "VOLUME", -30, 12, 0 }, { "rhythm", "RHYTHM", 0, 5, 0 }, { "wheel", "WHEEL", 0, 1, 0 }, { "magnet", "MAGNET", 0, 1, 1 }, { "strings", "STRINGS", 0, 3, 3 },
    { "hold", "HOLD", 0, 1, 0 }, { "solo", "SOLO", 0, 1, 0 }, { "mpe", "MPE", 0, 1, 0 }, { "spread", "SPREAD", 0, 1, 0 }, { "scale", "SCALE", 0, 7, 0 }, { "key", "KEY", 0, 12, 0 }, { "split", "SPLIT", 36, 84, 60 }, { "octave", "OCTAVE", -2, 1, -1 }, { "high", "HIGH", 0, 1, 0 }, { "style", "STYLE", 0, 1, 0 } };
struct Set { int p; float v; };
struct Preset { const char *name; std::vector<Set> set; };
inline const std::vector<Preset> &presets()
{
    static const std::vector<Preset> p {
        /* STRINGS: 0, 1, 2 are one, two, three strings under one finger, as in the first songs (0 has no place on the switch any more); 3 is KEYS */
        { "INIT", {} },
        { "BLUE SMOKE", { { SLIDE, .0f }, { GLIDE, .70f }, { VIB, .74f }, { SUSTAIN, .78f }, { GUITAR, .56f }, { BASS, .72f }, { SWING, .62f }, { LOOSE, .55f }, { DIRT, .66f }, { TREMOLO, .34f }, { SPRING, .50f }, { ROOM, .34f }, { TONE, .70f }, { RHYTHM, 1 }, { STRINGS, 3 } } },
        { "LAST PALM", { { SLIDE, .0f }, { GLIDE, .80f }, { VIB, .62f }, { SUSTAIN, 1.f }, { GUITAR, .46f }, { BASS, .60f }, { SWING, .55f }, { LOOSE, .50f }, { DIRT, .34f }, { TREMOLO, .52f }, { SPRING, .74f }, { ROOM, .56f }, { TONE, .62f }, { RHYTHM, 5 }, { STRINGS, 3 } } },
        { "RUSTY BOAT", { { SLIDE, .0f }, { GLIDE, .50f }, { VIB, .40f }, { SUSTAIN, .84f }, { GUITAR, .66f }, { BASS, .78f }, { SWING, .50f }, { LOOSE, .34f }, { DIRT, 1.f }, { TREMOLO, .0f }, { SPRING, .30f }, { ROOM, .40f }, { TONE, .92f }, { RHYTHM, 0 }, { STRINGS, 3 } } },
        /* the sixties: STYLE brings its own steel, amp and chamber (DIRT is DRIVE there, SPRING the CHAMBER) */
        { "DRIVE-IN", { { STYLE, 1 }, { SLIDE, .0f }, { GLIDE, .68f }, { VIB, .62f }, { SUSTAIN, .40f }, { GUITAR, .54f }, { BASS, .62f }, { SWING, .66f }, { LOOSE, .30f }, { DIRT, .0f }, { TREMOLO, .08f }, { SPRING, .50f }, { ROOM, .22f }, { TONE, .86f }, { RHYTHM, 0 }, { STRINGS, 3 } } },
        { "TWO STRAWS", { { STYLE, 1 }, { SLIDE, .0f }, { GLIDE, .58f }, { VIB, .74f }, { SUSTAIN, .52f }, { GUITAR, .54f }, { BASS, .62f }, { SWING, .62f }, { LOOSE, .36f }, { DIRT, .0f }, { TREMOLO, .16f }, { SPRING, .58f }, { ROOM, .26f }, { TONE, .80f }, { RHYTHM, 5 }, { STRINGS, 3 } } },
        { "TAIL LIGHTS", { { STYLE, 1 }, { SLIDE, .0f }, { GLIDE, .72f }, { VIB, .55f }, { SUSTAIN, .80f }, { GUITAR, .46f }, { BASS, .56f }, { SWING, .60f }, { LOOSE, .30f }, { DIRT, .22f }, { TREMOLO, .34f }, { SPRING, .74f }, { ROOM, .34f }, { TONE, .72f }, { RHYTHM, 2 }, { STRINGS, 3 } } } };
    return p;
}
/* where a side begins: the beach bar with the values above, the drive-in with its first sound, high and in SUNSET. A new LAPIDAR opens in the drive-in */
constexpr int FIRST[2] = { 0, 4 };
inline float startOf(int p, bool sixties) { float v = DEF[p].def; if (sixties) { if (p == HIGH || p == SCALE) return 1; for (auto &s : presets()[(size_t)FIRST[1]].set) if (s.p == p) v = s.v; } return v; }
}
class LapProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    swtd::MidiLearn midiLearn;
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    LapProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "LAPIDAR"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    bool supportsMPE() const override { return true; }
    double getTailLengthSeconds() const override { return 20.0; }
    int getNumPrograms() override { return (int)lpp::presets().size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override { return i >= 0 && i < getNumPrograms() ? lpp::presets()[(size_t)i].name : ""; }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;
    juce::RangedAudioParameter *param(int p) const { return params[p]; }
    float value(int p) const { return raw[p]->load(); }
    int choice(int p) const { return juce::roundToInt(value(p)); }
    void fromPanel(const juce::MidiMessage &m) { const juce::SpinLock::ScopedLockType l(clickLock); clicks.addEvent(m, 0); }      /* a key, clicked */
    bool loaded() const { return tones->ready(); }
    juce::String userName() const { const juce::ScopedLock l(nameLock); return user; }
    void setUserName(const juce::String &n) { const juce::ScopedLock l(nameLock); user = n; }
    float passed() const { return guard.g; }      /* what the guard lets through, 1: everything */
    std::unique_ptr<lap::Trio> trio;
    juce::SharedResourcePointer<Tones> tones;
    double uiScale = 0.0;
    std::atomic<int> program { lpp::FIRST[1] };
    bool sixties() const { return value(lpp::STYLE) > .5f; }
    void hands(int now, int to); struct Own { bool been = false; int high = 0, scale = 0; } own[2];      /* what each side keeps for itself */
    void dress(int style);      /* the other style, with the knobs as they were left there; the first time its own first sound */
    juce::AudioProcessorValueTreeState apvts;
private:
    struct Left { bool been = false; int program = 0; juce::String user; float v[lpp::NPARAM] {}; } left[2];
public:
    swtd::Tuning tuning;                                                /* M1CR0 or another MTS-ESP master sets the scale */
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handle(const juce::MidiMessage &); void more(); void controls();
    bool made = false; ss::Guard guard; int asleep = 1 << 20;
    /* the three play at 48 kHz; what the host wants is read from their sound with a 32 point filter */
    std::vector<float> ring[2]; juce::int64 wrote = 0; double readAt = 0, stepBy = 1; std::vector<float> sincs; bool same = true; double ppq0 = 0, read0 = 0; bool rolling = false; double bpm = 120;
    juce::SpinLock clickLock; juce::MidiBuffer clicks, clicked; float vol = 1; juce::RangedAudioParameter *params[lpp::NPARAM] {}; std::atomic<float> *raw[lpp::NPARAM] {};
    juce::CriticalSection nameLock; juce::String user;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LapProcessor)
};
