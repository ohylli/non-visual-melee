/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The wall cue's driver (primer docs/a11y/cues.md, "The wall cue"): a
 * steady hiss on the left or right while a wall is beside you, on the
 * ground and in the air, the stage's underside included. The snapshot's
 * nearest wall each side decides; pan and loudness say how near, with the
 * ledge warning's mapping (beside_targets): fully to that side at the
 * range, moving towards the centre as you close in and stopping at the pan
 * floor at the wall, while the level rises from the level floor to full.
 * Silent while you hang on a ledge, where the stage's side is always
 * beside you. */
#pragma once
#include "cue_engine.hpp"
#include "game_access.h"
#include <optional>

namespace a11y {

/* The wall cue's mapping, as its settings hold it. */
struct WallMapping {
    /* World units from your collision box's side at which a wall's voice
     * starts; also how far beside you the snapshot searches. Onett's
     * Drugstore wall is about 11 from player 1's start. */
    float range = 30.0f;
    /* Pan at the wall itself, short of the centre. */
    float pan_floor = 0.1f;
    /* Gain at the range, so the start is heard rather than a fade from
     * silence: 0 to 1. Lower than the ledge warning's, since a wall is
     * safe. */
    float level_floor = 0.3f;
};

/* The wall cue's two voices this tick, each none while silent. */
struct WallTargets {
    std::optional<VoiceTargets> left;
    std::optional<VoiceTargets> right;
};

/* The driver, a pure function of the snapshot: silent outside a match,
 * while paused, before GO, while you are out and while you hang on a
 * ledge; otherwise a voice for each side with a wall within the range. */
WallTargets wall_cue(const A11yMatchState& match, const WallMapping& mapping);

/* The wall cue's preview: seconds a side, the part of them spent nearing,
 * and the pause between the sides. */
constexpr double kWallPreviewSide = 0.9;
constexpr double kWallPreviewNearing = 0.7;
constexpr double kWallPreviewPause = 0.2;

/* The wall cue's preview (cue_preview.hpp), for the seconds since the
 * preview began, none once it has ended: a wall nearing on the left from the
 * range to touching you, held there to the side's end, the pause, then the
 * same on the right, about kPreviewSeconds in all. */
std::optional<WallTargets> wall_cue_preview(double seconds, const WallMapping& mapping);

}  // namespace a11y
