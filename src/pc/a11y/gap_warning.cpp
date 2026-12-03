/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "gap_warning.hpp"
#include "cue_preview.hpp"
#include "match_state.hpp"
#include <algorithm>
#include <cmath>

namespace a11y {

bool over_gap(const A11yMatchState& match) {
    return match.you.airborne && !match.below.found;
}

namespace {

/* Linear in octaves: each unit fallen raises the pitch by the same ratio.
 * share is 0 at the start of the climb and 1 at its end. */
float rise_pitch(double share, const GapMapping& mapping) {
    return static_cast<float>(std::exp2(std::clamp(share, 0.0, 1.0) * mapping.pitch_range));
}

}  // namespace

float gap_pitch(const A11yMatchState& match, const GapMapping& mapping) {
    if (!mapping.rises || !(mapping.rise_distance > 0.0f)) {
        return 1.0f;
    }
    const double above = static_cast<double>(match.you.y) - match.stage.blast_bottom;
    return rise_pitch(1.0 - above / mapping.rise_distance, mapping);
}

std::optional<VoiceTargets> GapWarning::tick(
    const A11yMatchState& match, const GapMapping& mapping) {
    if (!you_in_play(match)) {
        m_hold = 0;
        return std::nullopt;
    }
    if (over_gap(match)) {
        m_hold = mapping.hold_ticks;
    } else if (m_hold > 0) {
        m_hold--;
    } else {
        return std::nullopt;
    }
    /* Centred and at full gain: the tone says that there is a gap, and
     * with rising on its pitch how near the bottom blast zone you are. */
    VoiceTargets targets;
    targets.pitch = gap_pitch(match, mapping);
    return targets;
}

std::optional<VoiceTargets> gap_warning_preview(double seconds, const GapMapping& mapping) {
    if (seconds >= kPreviewSeconds) {
        return std::nullopt;
    }
    VoiceTargets targets;
    const double rise = seconds / kGapPreviewRamp;
    const double fall = (kPreviewSeconds - seconds) / kGapPreviewRamp;
    targets.gain = static_cast<float>(std::min({1.0, rise, fall}));
    if (mapping.rises) {
        targets.pitch = rise_pitch(seconds / kPreviewSeconds, mapping);
    }
    return targets;
}

}  // namespace a11y
