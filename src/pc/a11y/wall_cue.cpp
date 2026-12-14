/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "wall_cue.hpp"
#include "ledge_warning.hpp"
#include "match_state.hpp"
#include <algorithm>

namespace a11y {
namespace {

/* A voice for a wall the given distance from your collision box's side on
 * one side (-1 left, 1 right), or none beyond the range. */
std::optional<VoiceTargets> wall_side(float distance, int side, const WallMapping& mapping) {
    return beside_targets(distance, side, mapping.range, mapping.pan_floor, mapping.level_floor);
}

/* One side this tick: a wall the box's casts meet within the range sounds;
 * once sounding, the same face met by the box's casts keeps it out to the
 * release margin past the range, never another wall there. A margin cast
 * beyond the collision box's top or bottom counts only for the face sounded
 * last tick or the box's wall's, never starting the hiss alone. The nearest
 * of those decides, at the range's pan and level at most. sounding, the
 * face sounded for, is updated to match. */
std::optional<VoiceTargets> held_side(
    const A11yWall& wall, int side, const WallMapping& mapping, std::optional<int>& sounding) {
    const float release = mapping.release();
    const bool box_counts = wall.found && (wall.distance <= mapping.range ||
                                              (sounding == wall.face && wall.distance <= release));
    std::optional<int> face;
    float distance = 0.0f; /* the face's, once there is one */
    if (box_counts) {
        face = wall.face;
        distance = wall.distance;
    }
    const auto keeps = [&](int cast_face) {
        return (sounding.has_value() && cast_face == *sounding) ||
               (box_counts && cast_face == wall.face);
    };
    for (const A11yWallCast& cast : wall.margin) {
        if (cast.found && keeps(cast.face) && cast.distance <= release &&
            (!face.has_value() || cast.distance < distance))
        {
            distance = cast.distance;
            face = cast.face;
        }
    }
    sounding = face;
    if (!face.has_value()) {
        return std::nullopt;
    }
    return wall_side(std::min(distance, mapping.range), side, mapping);
}

}  // namespace

void WallCue::forget() {
    m_left.reset();
    m_right.reset();
}

WallTargets WallCue::tick(const A11yMatchState& match, const WallMapping& mapping) {
    /* Hanging from a ledge the stage's side is always beside you, and the
     * gap warning says what matters there. */
    if (!you_in_play(match) || match.you.on_ledge) {
        forget();
        return WallTargets{};
    }
    WallTargets targets;
    targets.left = held_side(match.wall_left, -1, mapping, m_left);
    targets.right = held_side(match.wall_right, 1, mapping, m_right);
    return targets;
}

std::optional<WallTargets> wall_cue_preview(double seconds, const WallMapping& mapping) {
    const double right_from = kWallPreviewSide + kWallPreviewPause;
    if (seconds >= right_from + kWallPreviewSide) {
        return std::nullopt;
    }
    /* From the range at a side's start to touching, then held there. */
    const auto nearing = [&](double into) {
        const double share = std::clamp(into / kWallPreviewNearing, 0.0, 1.0);
        return mapping.range * static_cast<float>(1.0 - share);
    };
    WallTargets targets;
    if (seconds < kWallPreviewSide) {
        targets.left = wall_side(nearing(seconds), -1, mapping);
    } else if (seconds >= right_from) {
        targets.right = wall_side(nearing(seconds - right_from), 1, mapping);
    }
    return targets;
}

}  // namespace a11y
