/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The platform-above cue's and the ceiling cue's driver (primer
 * docs/a11y/cues.md, "The platform-above cue and the ceiling cue"): the
 * nearest thing straight above you, from the snapshot, picks which of the
 * two sounds, never both. A floor above, which a jump passes up through and
 * lands on, platform flag or not, plays the platform-above cue; solid stage,
 * which stops a jump, the ceiling cue. Each sounds within its own range,
 * centred and looped, its gain rising from its level floor at the range
 * to full right above you, on the ground and in the air. A short hold on
 * losing what was above keeps the cue from stuttering under a platform's
 * end. */
#pragma once
#include "cue_engine.hpp"
#include "game_access.h"
#include <optional>

namespace a11y {

/* One of the two cues' mapping, as its settings hold it. */
struct AboveCueMapping {
    /* World units above your feet at which the cue starts: it sounds for
     * anything of its kind at this height or lower. */
    float range = 60.0f;
    /* Gain at the range, so the start is heard rather than a fade from
     * silence; it rises linearly to full right above your feet: 0 to 1. */
    float level_floor = 0.2f;
};

/* Both cues' mapping, as their settings hold it. */
struct AboveMapping {
    /* Reaching Battlefield's top platform from the main floor, 54.4 up. */
    AboveCueMapping platform{60.0f, 0.2f};
    /* Reaching Yoshi's Island's and Mushroom Kingdom's blocks, 34 above
     * their floors, from the floor. */
    AboveCueMapping ceiling{50.0f, 0.2f};
    /* Ticks a cue sounds on, at its last targets, once what was above stops
     * being found. */
    int hold_ticks = 10;
};

/* The two voices' targets this tick, at most one of them sounding. */
struct AboveTargets {
    std::optional<VoiceTargets> platform;
    std::optional<VoiceTargets> ceiling;
};

/* How far the snapshot's nearest thing above is above your feet, never
 * below 0; 0 for nothing. Both cues measure from the feet, which stay put
 * through an animation, where the collision box's top, the snapshot's
 * A11yAbove.rise to a ceiling, moves by several units on landing: so one
 * height is one gain for both cues, and a ceiling's gain never reaches
 * full, your head meeting it first. */
float above_height(const A11yMatchState& match);

/* The gain at a height for a cue's mapping: its level floor at the range,
 * full at 0, linear between. */
float above_gain(float height, const AboveCueMapping& mapping);

/* The driver: what is above, with the hold, its only state. */
class AboveCues {
public:
    /* Once a tick: at most one voice's targets. Silent outside a match,
     * while paused, before GO and while you are out, at once, hold or
     * not. */
    AboveTargets tick(const A11yMatchState& match, const AboveMapping& mapping);
    /* The hold forgotten: the next tick decides from its snapshot alone. */
    void forget();

private:
    enum class Kind { none, platform, ceiling };

    Kind m_last = Kind::none;    /* the cue that sounded last */
    VoiceTargets m_last_targets; /* its targets then */
    int m_hold = 0;              /* ticks left to sound with nothing found */
};

/* How long either cue's preview takes to rise to full; it holds there to
 * its end. */
constexpr double kAbovePreviewRise = 1.5;

/* Either cue's preview (cue_preview.hpp), for the seconds since the preview
 * began, none once it has ended: kPreviewSeconds of the sound, centred, the
 * gain rising from the level floor at the start to full at
 * kAbovePreviewRise, as something above coming near from the range, then
 * held right above you. */
std::optional<VoiceTargets> above_cue_preview(double seconds, const AboveCueMapping& mapping);

}  // namespace a11y
