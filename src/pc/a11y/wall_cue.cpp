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

}  // namespace

WallTargets wall_cue(const A11yMatchState& match, const WallMapping& mapping) {
    /* Hanging from a ledge the stage's side is always beside you, and the
     * gap warning says what matters there. */
    if (!you_in_play(match) || match.you.on_ledge) {
        return WallTargets{};
    }
    WallTargets targets;
    if (match.wall_left.found) {
        targets.left = wall_side(match.wall_left.distance, -1, mapping);
    }
    if (match.wall_right.found) {
        targets.right = wall_side(match.wall_right.distance, 1, mapping);
    }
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
