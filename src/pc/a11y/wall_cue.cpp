/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "wall_cue.hpp"
#include "cue_preview.hpp"
#include "ledge_warning.hpp"
#include "match_state.hpp"
#include <algorithm>

namespace a11y {
namespace {

/* A voice for a wall the given distance from your collision box's side on
 * one side (-1 left, 1 right), or none beyond the range. */
std::optional<VoiceTargets> wall_side(float distance, int side, const WallMapping& mapping) {
    return beside_targets(
        distance, side, mapping.range, mapping.pan_floor, mapping.level_floor, mapping.interval);
}

/* How many pulses the preview plays on each side. */
int preview_side_pulses(const WallMapping& mapping) {
    return std::max(2, preview_pulses(mapping.interval) / 2);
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
    const int pulses = preview_side_pulses(mapping);
    const double interval = mapping.interval;
    const double side = pulses_seconds(mapping.interval, pulses);
    const double right_from = (pulses + 1) * interval;
    if (seconds >= right_from + side) {
        return std::nullopt;
    }
    /* From the range on a side's first pulse to the wall on its last, a
     * step a pulse: each pulse's place holds until the next, so a side
     * starts at the range whichever frame first finds it. */
    const auto nearing = [&](double into) {
        /* A hair over, so a pulse's own moment, summed in doubles, counts
         * as its own. */
        const int pulse = std::clamp(static_cast<int>(into / interval + 1e-6), 0, pulses - 1);
        const float share = static_cast<float>(pulse) / static_cast<float>(pulses - 1);
        return mapping.range * (1.0f - share);
    };
    WallTargets targets;
    if (seconds < side) {
        targets.left = wall_side(nearing(seconds), -1, mapping);
    } else if (seconds >= right_from) {
        targets.right = wall_side(nearing(seconds - right_from), 1, mapping);
    }
    return targets;
}

}  // namespace a11y
