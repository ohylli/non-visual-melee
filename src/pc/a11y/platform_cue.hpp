/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The platform cue's driver (primer docs/a11y/cues.md, "The platform cue"):
 * a quiet, steady, centred tone all the while you stand on a platform, a
 * floor a down press drops you through. The snapshot's floor under your
 * feet and its platform flag decide; the level is fixed, so the cue says
 * only that you are on one. */
#pragma once
#include "cue_engine.hpp"
#include "game_access.h"
#include <optional>

namespace a11y {

/* The platform cue's mapping, as its settings hold it. */
struct PlatformMapping {
    /* The tone's gain, 0 to 1: quiet, so a sound heard all the while you
     * stand on a platform stays under the other cues. */
    float level = 0.5f;
};

/* The snapshot's platform underfoot: you are on the ground and the floor
 * under your feet has the platform flag. Whether you are in play is the
 * driver's (you_in_play). */
bool on_platform(const A11yMatchState& match);

/* The driver, a pure function of the snapshot: centred at the mapping's
 * level while you stand on a platform; silent in the air,
 * dropping through one included, on solid floor, outside a match, while
 * paused, before GO and while you are out. */
std::optional<VoiceTargets> platform_cue(
    const A11yMatchState& match, const PlatformMapping& mapping);

/* The platform cue's preview (cue_preview.hpp), for the seconds since the
 * preview began, none once it has ended: kPreviewSeconds of the tone,
 * centred, at the mapping's level. */
std::optional<VoiceTargets> platform_cue_preview(double seconds, const PlatformMapping& mapping);

}  // namespace a11y
