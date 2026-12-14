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

/* One side this tick: within the range it sounds; once sounding, it keeps
 * sounding out to the release margin past the range, or found only by the
 * edge casts beyond the collision box's top or bottom, at the range's pan
 * and level at most. sounding is updated to match. */
std::optional<VoiceTargets> held_side(
    const A11yWall& wall, int side, const WallMapping& mapping, bool& sounding) {
    const float release = mapping.range + std::max(mapping.release_margin, 0.0f);
    const bool kept_by_box = wall.found && wall.distance <= release;
    const bool kept_by_edge = wall.edge_found && wall.edge_distance <= release;
    sounding = (wall.found && wall.distance <= mapping.range) ||
               (sounding && (kept_by_box || kept_by_edge));
    if (!sounding) {
        return std::nullopt;
    }
    const float distance = kept_by_box ? wall.distance : wall.edge_distance;
    return wall_side(std::min(distance, mapping.range), side, mapping);
}

}  // namespace

void WallCue::forget() {
    m_left = false;
    m_right = false;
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
