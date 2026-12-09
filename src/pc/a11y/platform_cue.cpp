/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "platform_cue.hpp"
#include "cue_preview.hpp"
#include "match_state.hpp"

namespace a11y {
namespace {

/* Centred, at the cue's own pitch, pace and level. */
VoiceTargets platform_targets(const PlatformMapping& mapping) {
    VoiceTargets targets;
    targets.gain = mapping.level;
    targets.interval = mapping.interval;
    return targets;
}

}  // namespace

bool on_platform(const A11yMatchState& match) {
    /* On the ground the snapshot's floor below is the one under your feet
     * (game_access.h, A11yFloorBelow). Dropping through one is the Pass
     * state, in the air. */
    return !match.you.airborne && match.below.found && match.below.platform;
}

std::optional<VoiceTargets> platform_cue(
    const A11yMatchState& match, const PlatformMapping& mapping) {
    if (!you_in_play(match) || !on_platform(match)) {
        return std::nullopt;
    }
    return platform_targets(mapping);
}

std::optional<VoiceTargets> platform_cue_preview(double seconds, const PlatformMapping& mapping) {
    if (seconds >= pulses_seconds(mapping.interval, preview_pulses(mapping.interval))) {
        return std::nullopt;
    }
    return platform_targets(mapping);
}

}  // namespace a11y
