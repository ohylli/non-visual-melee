/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Making cue sounds, at engine start: a cue's sound is a mono buffer
 * (Sound, cue_engine.hpp), filled here by code, from any miniaudio data
 * source, or from a file, and its copies at other pitches. */
#pragma once
#include "cue_engine.hpp"
#include <functional>
#include <memory>
#include <string>

/* miniaudio.h's own declaration, so including this header does not pull in
 * all of miniaudio. */
typedef void ma_data_source;

namespace a11y {

/* Up to frames of a data source that gives 32-bit float mono at kCueRate (a
 * waveform, noise, a decoder set to that format); fewer if it ends first. */
Sound read_sound(ma_data_source* source, int frames);

/* Raised-cosine edges of the given length at both ends, so the sound starts
 * and ends in silence. */
void shape_edges(Sound& sound, float seconds);

/* A raised-cosine edge of the given length at the start alone, for a soft
 * attack. */
void fade_in(Sound& sound, float seconds);

/* A raised-cosine edge of the given length at the end alone, so the sound
 * ends in silence. */
void fade_out(Sound& sound, float seconds);

/* Silence of the given length before the sound: room for the start ramp, so
 * it does not eat the sound's attack. */
void lead_in(Sound& sound, float seconds);

/* The lead-in a pulse or one-shot needs, about twice the start ramp, the
 * Star Fox 64 fork's finding. tools/a11y/prepare_sounds.py counts it in its
 * report: change both together. */
constexpr float kLeadInSeconds = 0.012f;

/* A soft, woody knock, the platform cues' placeholder sound (primer
 * docs/a11y/cues.md, "The platform cue"): a tone at hz with the next two
 * modes of a wooden bar struck free, 2.76 and 5.40 times higher, each dying
 * away faster than the one below, so the attack has a little wood in it and
 * the body is a short, damped tone. 140 ms after kLeadInSeconds, peaking
 * at 0.9 of full scale, at every hz: the platform cue plays it at 165 Hz,
 * and a sibling of the family at a higher hz sounds the same kind of thing
 * higher up. */
Sound wood_sound(float hz);

/* A dull, muffled thud, the ceiling cue's placeholder sound (primer
 * docs/a11y/cues.md, "The platform-above cue and the ceiling cue"), so
 * "blocked" differs from the platform cues' "can pass" in kind, not only in
 * pitch: a low body whose pitch falls from 110 to 65 Hz, under the gap
 * warning's 120 Hz hum and the platform cue's 165 Hz knock, with a burst of
 * noise low-passed at 450 Hz, the part small speakers play, both dying away
 * fast. 130 ms after kLeadInSeconds, peaking at 0.9 of full scale, the same
 * on every run. */
Sound thud_sound();

/* A dry knock of noise, the wall cue's placeholder sound (primer
 * docs/a11y/cues.md, "The wall cue"): a burst of noise band-passed broadly
 * around 1.2 kHz, rising in a millisecond and dying away within a few
 * hundredths of a second, so it is heard as a tap on something hard. Noise
 * and no tone, it sets itself apart from every tonal cue whatever their
 * pitch, the ledge warning's chord above all (a wall is safe, a ledge
 * deadly), and from the ceiling cue's low, muffled thud by being bright and
 * short; a broad band gives the pan clear onsets to place. 60 ms after
 * kLeadInSeconds, peaking at 0.9 of full scale, the same on every run. */
Sound knock_sound();

/* A sound from a file, its path UTF-8: WAV, FLAC or MP3, any rate and
 * channel count, decoded by miniaudio to mono at kCueRate, with kLeadInSeconds
 * before it, as tools/a11y/prepare_sounds.py leaves files without. Empty when
 * the file is missing or cannot be decoded, which is logged naming the file
 * and why: the cue playing it stays silent. */
Sound load_sound(const std::string& path);

/* A sound's copies a semitone apart, from lowest up to highest or less
 * than a semitone past it, each made by make at its pitch: made again by
 * the code that made the sound, or a file's sound moved there by
 * shift_pitch (pitch_shift.hpp). A voice that plays them keeps the sound's
 * length at every pitch (cue_engine.hpp, VoiceSpec). */
std::shared_ptr<const PitchedCopies> pitched_copies(
    float lowest, float highest, const std::function<Sound(float pitch)>& make);

}  // namespace a11y
