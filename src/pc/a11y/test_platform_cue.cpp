/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The platform cue's driver against hand-written match snapshots, with
 * Battlefield's lines as measured (.scratch/platform-wall-ceiling-cues/
 * issues/01-above-and-beside-you.md): standing on a side platform, on the
 * main floor, in the air above a platform, dropping through one, on a bare
 * floor with no platform flag, and silent while paused, before GO, while
 * knocked out and outside a match; the mapping's pace and level, and the
 * preview's moments. */
#include "platform_cue.hpp"
#include "cue_preview.hpp"
#include "test_match_snapshot.hpp"
#include <cassert>
#include <cmath>
#include <iostream>

namespace {

using namespace match_test;
using a11y::PlatformMapping;

/* Battlefield's main floor's middle piece and its left platform. */
constexpr int kMainFloor = 1;
constexpr int kLeftPlatform = 2;

/* You at (x, y) with the opponent at the centre and no floor below you
 * until one is given. */
A11yMatchState match_at(float x, float y, bool airborne) {
    A11yMatchState match{};
    match.running = true;
    match.you = fighter(0, x, y);
    match.you.airborne = airborne;
    match.below.line = -1;
    match.opponent_count = 1;
    match.opponents[0] = fighter(1, 0.0f, 0.0f);
    match.stage = final_destination();
    return match;
}

A11yMatchState with_floor(A11yMatchState match, int line, float y, bool platform) {
    match.below.found = true;
    match.below.line = line;
    match.below.y = y;
    match.below.platform = platform;
    return match;
}

/* Standing on Battlefield's left platform, 27.2 up. */
A11yMatchState on_the_platform() {
    return with_floor(match_at(-40.0f, 27.2f, false), kLeftPlatform, 27.2f, true);
}

/* Standing on the main floor, which has no platform flag. */
A11yMatchState on_the_main_floor() {
    return with_floor(match_at(0.0f, 0.0f, false), kMainFloor, 0.0f, false);
}

bool near(float a, float b) {
    return std::fabs(a - b) < 1e-4f;
}

void a_platform_underfoot_sounds_centred_at_its_pace_and_level() {
    assert(a11y::on_platform(on_the_platform()));
    auto targets = a11y::platform_cue(on_the_platform(), PlatformMapping{});
    assert(targets.has_value());
    const PlatformMapping defaults;
    assert(targets->pan == 0.0f && targets->pitch == 1.0f);
    assert(targets->gain == defaults.level && targets->interval == defaults.interval);
    /* The mapping's own pace and level, the same wherever on the
     * platform. */
    const PlatformMapping tuned{1.5f, 0.3f};
    A11yMatchState end = on_the_platform();
    end.you.x = -57.0f;
    auto at_end = a11y::platform_cue(end, tuned);
    assert(at_end.has_value() && at_end->pan == 0.0f);
    assert(near(at_end->interval, 1.5f) && near(at_end->gain, 0.3f));
}

void solid_floor_is_silent() {
    assert(!a11y::on_platform(on_the_main_floor()));
    assert(!a11y::platform_cue(on_the_main_floor(), PlatformMapping{}).has_value());
    /* Fourside's UFO and the like: a floor with no platform flag, which a
     * down press does not drop through. */
    A11yMatchState bare = with_floor(match_at(10.0f, 40.0f, false), 30, 40.0f, false);
    assert(!a11y::platform_cue(bare, PlatformMapping{}).has_value());
}

void the_air_is_silent() {
    /* Jumping above the platform: it is below you, flagged, but you are not
     * standing on it. */
    A11yMatchState above = with_floor(match_at(-40.0f, 50.0f, true), kLeftPlatform, 27.2f, true);
    assert(!a11y::on_platform(above));
    assert(!a11y::platform_cue(above, PlatformMapping{}).has_value());
    /* Dropping through (Pass): in the air, the main floor below by then,
     * or the platform still found under the feet on the first tick. */
    A11yMatchState dropping = with_floor(match_at(-40.0f, 25.0f, true), kMainFloor, 0.0f, false);
    assert(!a11y::platform_cue(dropping, PlatformMapping{}).has_value());
    A11yMatchState leaving = on_the_platform();
    leaving.you.airborne = true;
    assert(!a11y::platform_cue(leaving, PlatformMapping{}).has_value());
    /* Over a gap. */
    assert(!a11y::platform_cue(match_at(-100.0f, -20.0f, true), PlatformMapping{}).has_value());
}

void silent_while_paused_before_go_out_and_outside_a_match() {
    A11yMatchState paused = on_the_platform();
    paused.paused = true;
    assert(!a11y::platform_cue(paused, PlatformMapping{}).has_value());
    A11yMatchState before_go = on_the_platform();
    before_go.you.can_move = false;
    assert(!a11y::platform_cue(before_go, PlatformMapping{}).has_value());
    A11yMatchState out = on_the_platform();
    out.you.out = true;
    assert(!a11y::platform_cue(out, PlatformMapping{}).has_value());
    A11yMatchState none{};
    none.below.line = -1;
    assert(!a11y::on_platform(none));
    assert(!a11y::platform_cue(none, PlatformMapping{}).has_value());
    /* Slow motion's skipped ticks are no pause. */
    A11yMatchState held = on_the_platform();
    held.fighters_held = true;
    assert(a11y::platform_cue(held, PlatformMapping{}).has_value());
}

void the_preview_pulses_at_its_pace_and_level() {
    const PlatformMapping mapping{0.5f, 0.4f};
    const int pulses = a11y::preview_pulses(mapping.interval);
    assert(pulses >= 2);
    const double end = a11y::pulses_seconds(mapping.interval, pulses);
    for (double seconds : {0.0, 0.3, end - 0.01}) {
        auto targets = a11y::platform_cue_preview(seconds, mapping);
        assert(targets.has_value());
        assert(targets->pan == 0.0f && targets->pitch == 1.0f);
        assert(near(targets->gain, 0.4f) && near(targets->interval, 0.5f));
    }
    assert(!a11y::platform_cue_preview(end, mapping).has_value());
    assert(!a11y::platform_cue_preview(a11y::kPreviewSeconds + 1.0, mapping).has_value());
    /* At its default pace, at least two pulses, ending by about two
     * seconds. */
    const PlatformMapping defaults;
    assert(a11y::platform_cue_preview(defaults.interval, defaults).has_value());
    assert(!a11y::platform_cue_preview(a11y::kPreviewSeconds + 0.5, defaults).has_value());
}

}  // namespace

int main() {
    a_platform_underfoot_sounds_centred_at_its_pace_and_level();
    solid_floor_is_silent();
    the_air_is_silent();
    silent_while_paused_before_go_out_and_outside_a_match();
    the_preview_pulses_at_its_pace_and_level();
    std::cout << "platform_cue: all tests passed\n";
    return 0;
}
