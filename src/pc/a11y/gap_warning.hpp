/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The gap warning's driver (primer docs/a11y/cues.md, "The gap warning"): a
 * held, centred tone while you are in the air with no floor below you, so
 * that falling straight down would take you past the bottom blast zone. The
 * snapshot's downward cast decides; a short hold on leaving a gap keeps the
 * tone from flickering at a floor's edge. With rising on, its pitch climbs
 * as you fall toward the bottom blast zone, so how near death is heard. */
#pragma once
#include "cue_engine.hpp"
#include "game_access.h"
#include <optional>

namespace a11y {

/* The gap warning's mapping, as its settings hold it. */
struct GapMapping {
    /* Ticks the warning sounds on after you leave a gap. */
    int hold_ticks = 10;
    /* The pitch climbs as you near the bottom blast zone; off, the hum
     * keeps its own pitch. */
    bool rises = false;
    /* How far above the bottom blast zone the climb starts. Final
     * Destination's blast zone is 140 units below its floor, Battlefield's
     * about 109, so the climb starts above the floor on every tournament
     * stage: the hum, heard as you leave the stage, is already raised. */
    float rise_distance = 200.0f;
    /* Octaves the pitch climbs from the rise distance to the blast zone. */
    float pitch_range = 2.0f;
};

/* The widest rise: two octaves take the hum to 4 times its own pitch, the
 * cue engine's highest (kHighestPitch in cue_engine.cpp), which would cut a
 * wider rise short near the blast zone. */
constexpr float kWidestGapRise = 2.0f;

/* How long the gap warning's preview takes to rise to full and to fall
 * away again. */
constexpr double kGapPreviewRamp = 0.3;

/* The snapshot's gap: you are in the air and it found no floor below you.
 * Whether you are in play is the driver's (you_in_play). */
bool over_gap(const A11yMatchState& match);

/* The hum's pitch for your height: its own above the rise distance over
 * the bottom blast zone, climbing linearly in octaves to the top of the
 * pitch range at the blast zone, held beyond; its own whenever rising is
 * off. */
float gap_pitch(const A11yMatchState& match, const GapMapping& mapping);

/* The driver: over_gap with the hold, whose count is its only state. */
class GapWarning {
public:
    /* Once a tick: the voice's targets, or none while it is silent. Silent
     * outside a match, while paused, before GO and while you are out, at
     * once, hold or not. */
    std::optional<VoiceTargets> tick(const A11yMatchState& match, const GapMapping& mapping);
    /* The hold forgotten: the next tick decides from its snapshot alone. */
    void forget() { m_hold = 0; }

private:
    int m_hold = 0; /* ticks left to sound with no gap */
};

/* The gap warning's preview (cue_preview.hpp), for the seconds since the
 * preview began, none once it has ended: the hum, centred, rising to full
 * over kGapPreviewRamp, held, and falling away again by kPreviewSeconds; at
 * its own pitch, or with rising on climbing through the pitch range as a
 * fall from the rise distance to the blast zone would. */
std::optional<VoiceTargets> gap_warning_preview(double seconds, const GapMapping& mapping);

}  // namespace a11y
