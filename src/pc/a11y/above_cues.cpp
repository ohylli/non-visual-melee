/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "above_cues.hpp"
#include "cue_preview.hpp"
#include "match_state.hpp"
#include <algorithm>

namespace a11y {
namespace {

/* Centred, at the cue's own pitch and pace, at a gain. */
VoiceTargets above_targets(float gain, const AboveCueMapping& mapping) {
    VoiceTargets targets;
    targets.gain = gain;
    targets.interval = mapping.interval;
    return targets;
}

}  // namespace

float above_height(const A11yMatchState& match) {
    if (match.above.kind == A11Y_ABOVE_NOTHING) {
        return 0.0f;
    }
    return std::max(0.0f, match.above.y - match.you.y);
}

float above_gain(float height, const AboveCueMapping& mapping) {
    if (!(mapping.range > 0.0f)) {
        return 1.0f;
    }
    const float share = std::clamp(1.0f - height / mapping.range, 0.0f, 1.0f);
    return mapping.level_floor + (1.0f - mapping.level_floor) * share;
}

void AboveCues::forget() {
    m_last = Kind::none;
    m_hold = 0;
}

AboveTargets AboveCues::tick(const A11yMatchState& match, const AboveMapping& mapping) {
    if (!you_in_play(match)) {
        forget();
        return {};
    }
    /* What is found this tick: the snapshot's nearest thing above, if it is
     * within its own cue's range. */
    Kind found = Kind::none;
    const AboveCueMapping* cue = nullptr;
    if (match.above.kind == A11Y_ABOVE_FLOOR) {
        found = Kind::platform;
        cue = &mapping.platform;
    } else if (match.above.kind == A11Y_ABOVE_CEILING) {
        found = Kind::ceiling;
        cue = &mapping.ceiling;
    }
    const float height = above_height(match);
    if (cue != nullptr && height <= cue->range) {
        /* Found: it takes over at once, ending any hold of the other. */
        m_last = found;
        m_last_targets = above_targets(above_gain(height, *cue), *cue);
        m_hold = mapping.hold_ticks;
    } else if (m_last != Kind::none && m_hold > 0) {
        m_hold--;
    } else {
        m_last = Kind::none;
        return {};
    }
    AboveTargets targets;
    (m_last == Kind::platform ? targets.platform : targets.ceiling) = m_last_targets;
    return targets;
}

std::optional<VoiceTargets> above_cue_preview(double seconds, const AboveCueMapping& mapping) {
    const int pulses = preview_pulses(mapping.interval);
    if (seconds >= pulses_seconds(mapping.interval, pulses)) {
        return std::nullopt;
    }
    /* From the range on the first pulse to right above on the last. */
    const double last = (pulses - 1) * static_cast<double>(mapping.interval);
    const double share = last > 0.0 ? std::clamp(seconds / last, 0.0, 1.0) : 1.0;
    const float height = mapping.range * static_cast<float>(1.0 - share);
    return above_targets(above_gain(height, mapping), mapping);
}

}  // namespace a11y
