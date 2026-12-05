/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The ear delay (ITD, interaural time difference; primer docs/a11y/cues.md,
 * "The ear delay"): a sound to one side reaches the far ear a little later,
 * which the ear hears as direction beside the louder near ear. The game sets
 * it on its own sounds in stereo, from their pan, up to 31 samples of its
 * 32 kHz mix, about a millisecond, and the base port's mixer plays it
 * (mix_voice in src/pc/audio.c). The cue engine gives every cue the same
 * delay for the same pan, so a cue and a game sound from one place sound
 * alike. The Ear delay tuning value scales both. */
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>

namespace a11y {

/* The game's longest delay, fully to one side: 31 samples at 32 kHz. */
constexpr float kGameEarDelaySeconds = 31.0f / 32000.0f;

/* The longest Ear delay, as a share of the game's: the mixer's history
 * (ITD_HISTORY in src/pc/audio.c) holds twice the game's delay. */
constexpr float kMostEarDelayScale = 2.0f;

namespace detail {
/* The Ear delay as a share of the game's, set on the game thread, read by
 * the mixer's audio thread. */
inline std::atomic<float> ear_delay_scale{1.0f};
}  // namespace detail

inline void set_ear_delay_scale(float scale) {
    detail::ear_delay_scale.store(
        std::clamp(scale, 0.0f, kMostEarDelayScale), std::memory_order_relaxed);
}

/* Any thread. */
inline float ear_delay_scale() {
    return detail::ear_delay_scale.load(std::memory_order_relaxed);
}

/* The far ear's delay in seconds for a pan from -1 (left) to 1 (right) at a
 * scale of the game's delay. Shaped as the game shapes it (synth.c's
 * HSD_SynthSFXUpdateMix, from its pan by a table): none near the middle,
 * rising evenly to about two thirds of the longest by a third of the way to
 * the side, then levelling off to the longest a fifth short of the side. */
inline float ear_delay_seconds(float pan, float scale) {
    struct Knot {
        float pan;   /* how far to the side, 0 to 1 */
        float share; /* of the game's longest delay */
    };
    /* The game's table, its 128 steps to a side and 31 samples, as knots. */
    static constexpr std::array<Knot, 8> kKnots{{
        {0.0f, 0.0f},
        {3.0f / 127.0f, 0.0f},
        {47.0f / 127.0f, 22.0f / 31.0f},
        {62.0f / 127.0f, 26.0f / 31.0f},
        {75.0f / 127.0f, 28.0f / 31.0f},
        {92.0f / 127.0f, 30.0f / 31.0f},
        {102.0f / 127.0f, 1.0f},
        {1.0f, 1.0f},
    }};
    const float side = std::clamp(std::fabs(pan), 0.0f, 1.0f);
    float share = 1.0f;
    for (std::size_t i = 1; i < kKnots.size(); ++i) {
        if (side <= kKnots[i].pan) {
            const Knot& a = kKnots[i - 1];
            const Knot& b = kKnots[i];
            share = a.share + (b.share - a.share) * (side - a.pan) / (b.pan - a.pan);
            break;
        }
    }
    return share * kGameEarDelaySeconds * std::max(scale, 0.0f);
}

}  // namespace a11y
