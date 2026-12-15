/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The wall cue's driver (primer docs/a11y/cues.md, "The wall cue"): a
 * steady hiss on the left or right while a wall is beside you, on the
 * ground and in the air, the stage's underside included. The snapshot's
 * nearest wall each side decides; pan and loudness say how near, with the
 * ledge warning's mapping (beside_targets): fully to that side at the
 * range, moving towards the centre as you close in and stopping at the pan
 * floor at the wall, while the level rises from the level floor to full.
 * Silent while you hang on a ledge, where the stage's side is always
 * beside you. A side that sounds keeps sounding for its wall's face out to
 * the release margin past the range, and while the margin casts find that
 * face above the collision box's top or below its bottom; which face each
 * side sounds for is its only state. The box sways with the animation, and without it a wall at the
 * range's edge, or one whose end is level with your head or feet, chops
 * the hiss on and off while you stand still. */
#pragma once
#include "cue_engine.hpp"
#include "game_access.h"
#include <algorithm>
#include <optional>

namespace a11y {

/* The wall cue's mapping, as its settings hold it. */
struct WallMapping {
    /* World units from your collision box's side at which a wall's voice
     * starts. Onett's Drugstore wall is about 11 from player 1's start. */
    float range = 60.0f;
    /* Pan at the wall itself, short of the centre. */
    float pan_floor = 0.1f;
    /* Gain at the range, so the start is heard rather than a fade from
     * silence: 0 to 1. Lower than the ledge warning's, since a wall is
     * safe. */
    float level_floor = 0.3f;
    /* World units past the range, and beyond the collision box's top and
     * bottom, that a side already sounding keeps sounding, so the box's sway
     * standing still does not cross back out. Measured idle on Onett's
     * awning, every character's sideways sway is under 5, Ganondorf's and
     * Bowser's the widest at about 4.5, ten characters' none. The top
     * sways more, Bowser's 8.7, every other character's under 3.5, and the
     * bottom not at all on the ground; the box's own top cast is
     * A11Y_WALL_INSET (2) inside the top, so this need only pass 6.7. The
     * snapshot searches out to the range plus this, and casts this far
     * beyond the box's top and bottom (A11yWall.margin). */
    float release_margin = 7.0f;

    /* How far from your side a side already sounding is kept: the range
     * plus the release margin, never below the range. The snapshot's search
     * reaches as far (MatchCues::search). */
    float release() const { return range + std::max(release_margin, 0.0f); }
};

/* The wall cue's two voices this tick, each none while silent. */
struct WallTargets {
    std::optional<VoiceTargets> left;
    std::optional<VoiceTargets> right;
};

/* The driver: a voice for each side with a wall within the range, or the
 * face that side sounds for still within the release margin past it, met by
 * the box's casts or by a margin cast. */
class WallCue {
public:
    /* Once a tick. Silent outside a match, while paused, before GO, while
     * you are out and while you hang on a ledge, which also forgets which
     * sides sounded. */
    WallTargets tick(const A11yMatchState& match, const WallMapping& mapping);
    /* The sides forgotten: the next tick starts a side only within the
     * range. */
    void forget();

private:
    /* The face each side's voice sounded for last tick (A11yWall.face),
     * none while silent. */
    std::optional<int> m_left;
    std::optional<int> m_right;
};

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
