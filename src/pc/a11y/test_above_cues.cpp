/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The platform-above cue's and the ceiling cue's driver against
 * hand-written match snapshots, with the stages' heights as measured
 * (.scratch/platform-wall-ceiling-cues/issues/01-above-and-beside-you.md):
 * a platform above, a bare floor above, a ceiling above, whichever the
 * snapshot found nearer, each out of its range, the gain at its ends and
 * middle, the hold kept, ended by a find and ended by the other cue, both
 * sounding on the ground and in the air, and silent while paused, before
 * GO, while knocked out and outside a match; and the previews' moments. */
#include "above_cues.hpp"
#include "cue_preview.hpp"
#include "test_match_snapshot.hpp"
#include <cassert>
#include <cmath>
#include <iostream>

namespace {

using namespace match_test;
using a11y::AboveCueMapping;
using a11y::AboveCues;
using a11y::AboveMapping;
using a11y::AboveTargets;

/* Battlefield's top platform, Yoshi's Island's block row above player 1's
 * start, and Fourside's UFO, a floor with no platform flag. */
constexpr int kTopPlatform = 3;
constexpr int kBlocks = 23;
constexpr int kUfo = 40;

bool near(float a, float b) {
    return std::fabs(a - b) < 1e-4f;
}

/* You at (x, y), the opponent at the centre, nothing above until given. */
A11yMatchState match_at(float x, float y, bool airborne) {
    A11yMatchState match{};
    match.running = true;
    match.you = fighter(0, x, y);
    match.you.airborne = airborne;
    match.below.line = -1;
    match.above.line = -1;
    match.opponent_count = 1;
    match.opponents[0] = fighter(1, 0.0f, 0.0f);
    match.stage = final_destination();
    return match;
}

/* A floor above at height y, its rise from your feet. */
A11yMatchState with_floor_above(A11yMatchState match, int line, float y, bool platform) {
    match.above.kind = A11Y_ABOVE_FLOOR;
    match.above.line = line;
    match.above.platform = platform;
    match.above.y = y;
    match.above.rise = std::fmax(0.0f, y - match.you.y);
    return match;
}

/* Solid stage above at height y, its rise from the top of a collision box
 * 15 units tall, as Link's standing. */
A11yMatchState with_ceiling(A11yMatchState match, int line, float y) {
    match.above.kind = A11Y_ABOVE_CEILING;
    match.above.line = line;
    match.above.y = y;
    match.above.rise = std::fmax(0.0f, y - match.you.y - 15.0f);
    return match;
}

/* Standing in the middle of Battlefield's main floor, its top platform
 * 54.4 up. */
A11yMatchState under_the_top_platform() {
    return with_floor_above(match_at(0.0f, 0.0f, false), kTopPlatform, 54.4f, true);
}

/* Standing at player 1's start on Yoshi's Island, the blocks 34 up. */
A11yMatchState under_the_blocks() {
    return with_ceiling(match_at(-40.0f, 0.0f, false), kBlocks, 34.0f);
}

void a_platform_above_sounds_the_platform_above_cue() {
    const AboveMapping mapping;
    AboveCues cues;
    const AboveTargets targets = cues.tick(under_the_top_platform(), mapping);
    assert(targets.platform.has_value() && !targets.ceiling.has_value());
    assert(targets.platform->pan == 0.0f && targets.platform->pitch == 1.0f);
    assert(targets.platform->interval == mapping.platform.interval);
    const float expected = 0.2f + 0.8f * (1.0f - 54.4f / 60.0f);
    assert(near(targets.platform->gain, expected));
    assert(near(a11y::above_height(under_the_top_platform()), 54.4f));
}

void a_bare_floor_above_sounds_the_platform_above_cue() {
    /* Fourside's UFO: jumped up through and landed on, never dropped
     * through. */
    AboveCues cues;
    A11yMatchState ufo = with_floor_above(match_at(10.0f, 20.0f, false), kUfo, 50.0f, false);
    const AboveTargets targets = cues.tick(ufo, AboveMapping{});
    assert(targets.platform.has_value() && !targets.ceiling.has_value());
}

void a_ceiling_above_sounds_the_ceiling_cue() {
    const AboveMapping mapping;
    AboveCues cues;
    const AboveTargets targets = cues.tick(under_the_blocks(), mapping);
    assert(targets.ceiling.has_value() && !targets.platform.has_value());
    assert(targets.ceiling->pan == 0.0f && targets.ceiling->pitch == 1.0f);
    assert(targets.ceiling->interval == mapping.ceiling.interval);
    /* From your feet, 34, not from the box's top, which moves as you land. */
    assert(near(a11y::above_height(under_the_blocks()), 34.0f));
    assert(near(targets.ceiling->gain, 0.2f + 0.8f * (1.0f - 34.0f / 50.0f)));
    /* The box squatting on landing leaves the gain alone. */
    A11yMatchState landing = under_the_blocks();
    landing.above.rise = 26.0f;
    assert(near(cues.tick(landing, mapping).ceiling->gain, targets.ceiling->gain));
}

void the_nearer_alone_sounds() {
    /* The snapshot keeps only the nearest thing above. Kongo Jungle's lower
     * tier with the upper tier 31 above: the platform-above cue alone. */
    const AboveMapping mapping;
    AboveCues cues;
    A11yMatchState tier = with_floor_above(match_at(60.0f, 35.9f, false), 12, 66.9f, true);
    AboveTargets targets = cues.tick(tier, mapping);
    assert(targets.platform.has_value() && !targets.ceiling.has_value());
    /* Hyrule Temple's overhang nearer than a platform beyond it: the
     * ceiling cue alone, and the platform-above cue stops on that tick,
     * the hold ended by the other cue. */
    A11yMatchState overhang = with_ceiling(tier, 30, 66.0f);
    targets = cues.tick(overhang, mapping);
    assert(targets.ceiling.has_value() && !targets.platform.has_value());
    /* And back: the platform nearer, the ceiling stops at once. */
    targets = cues.tick(tier, mapping);
    assert(targets.platform.has_value() && !targets.ceiling.has_value());
}

void each_is_silent_out_of_its_range() {
    const AboveMapping mapping;
    AboveCues cues;
    /* A platform 61 up: past the platform-above cue's range. */
    A11yMatchState high = with_floor_above(match_at(0.0f, 0.0f, false), kTopPlatform, 61.0f, true);
    AboveTargets targets = cues.tick(high, mapping);
    assert(!targets.platform.has_value() && !targets.ceiling.has_value());
    /* A ceiling 55 up: inside the platform-above cue's range, past the
     * ceiling cue's, and the platform-above cue says nothing of it. */
    A11yMatchState ceiling = with_ceiling(match_at(0.0f, 0.0f, false), kBlocks, 55.0f);
    targets = cues.tick(ceiling, mapping);
    assert(!targets.platform.has_value() && !targets.ceiling.has_value());
    /* At the range itself, the level floor. */
    A11yMatchState at_range = with_ceiling(match_at(0.0f, 0.0f, false), kBlocks, 50.0f);
    targets = cues.tick(at_range, mapping);
    assert(targets.ceiling.has_value() && near(targets.ceiling->gain, 0.2f));
    /* Nothing above. */
    AboveCues fresh;
    targets = fresh.tick(match_at(0.0f, 0.0f, false), mapping);
    assert(!targets.platform.has_value() && !targets.ceiling.has_value());
    assert(a11y::above_height(match_at(0.0f, 0.0f, false)) == 0.0f);
}

void the_gain_runs_from_the_level_floor_to_full() {
    const AboveCueMapping mapping{40.0f, 0.3f, 0.5f};
    assert(near(a11y::above_gain(40.0f, mapping), 0.3f));
    assert(near(a11y::above_gain(20.0f, mapping), 0.65f));
    assert(near(a11y::above_gain(0.0f, mapping), 1.0f));
    /* A floor the feet have sunk past in the air, below them: full. */
    A11yMatchState sunk = with_floor_above(match_at(0.0f, 30.0f, true), kTopPlatform, 29.0f, true);
    assert(a11y::above_height(sunk) == 0.0f);
    /* A range of 0 sounds at full right at it. */
    assert(near(a11y::above_gain(0.0f, AboveCueMapping{0.0f, 0.3f, 0.5f}), 1.0f));
    /* Through the driver, each with its own mapping. */
    AboveMapping both;
    both.platform = AboveCueMapping{40.0f, 0.3f, 0.5f};
    both.ceiling = AboveCueMapping{20.0f, 0.5f, 0.4f};
    AboveCues cues;
    A11yMatchState floor = with_floor_above(match_at(0.0f, 0.0f, false), kTopPlatform, 20.0f, true);
    assert(near(cues.tick(floor, both).platform->gain, 0.65f));
    A11yMatchState ceiling = with_ceiling(match_at(0.0f, 0.0f, false), kBlocks, 10.0f);
    const AboveTargets targets = cues.tick(ceiling, both);
    assert(near(targets.ceiling->gain, 0.75f) && near(targets.ceiling->interval, 0.4f));
}

void the_hold_keeps_the_last_level() {
    AboveMapping mapping;
    mapping.hold_ticks = 2;
    AboveCues cues;
    const AboveTargets first = cues.tick(under_the_top_platform(), mapping);
    /* Walked out from under the platform's end: two ticks more at the last
     * level, then silence. */
    const A11yMatchState clear = match_at(80.0f, 0.0f, false);
    for (int tick = 0; tick < 2; tick++) {
        const AboveTargets held = cues.tick(clear, mapping);
        assert(held.platform.has_value() && !held.ceiling.has_value());
        assert(held.platform->gain == first.platform->gain);
    }
    assert(!cues.tick(clear, mapping).platform.has_value());
    assert(!cues.tick(clear, mapping).platform.has_value());
}

void a_find_within_the_hold_takes_over_at_once() {
    AboveMapping mapping;
    mapping.hold_ticks = 3;
    AboveCues cues;
    cues.tick(under_the_top_platform(), mapping);
    cues.tick(match_at(80.0f, 0.0f, false), mapping);
    /* Back under it, nearer by a jump: the new level at once, and the hold
     * full again. */
    A11yMatchState jumped = under_the_top_platform();
    jumped.you.airborne = true;
    jumped.you.y = 30.0f;
    jumped.above.rise = 24.4f;
    AboveTargets targets = cues.tick(jumped, mapping);
    assert(near(targets.platform->gain, 0.2f + 0.8f * (1.0f - 24.4f / 60.0f)));
    for (int tick = 0; tick < 3; tick++) {
        targets = cues.tick(match_at(80.0f, 0.0f, false), mapping);
        assert(targets.platform.has_value());
        assert(near(targets.platform->gain, 0.2f + 0.8f * (1.0f - 24.4f / 60.0f)));
    }
    assert(!cues.tick(match_at(80.0f, 0.0f, false), mapping).platform.has_value());
}

void the_other_cue_ends_the_hold() {
    AboveMapping mapping;
    mapping.hold_ticks = 5;
    AboveCues cues;
    cues.tick(under_the_top_platform(), mapping);
    /* Under the blocks the tick after: the ceiling cue alone. */
    AboveTargets targets = cues.tick(under_the_blocks(), mapping);
    assert(targets.ceiling.has_value() && !targets.platform.has_value());
    /* Nothing then: the ceiling cue's hold, the platform-above cue's
     * gone. */
    targets = cues.tick(match_at(80.0f, 0.0f, false), mapping);
    assert(targets.ceiling.has_value() && !targets.platform.has_value());
}

void both_sound_on_the_ground_and_in_the_air() {
    const AboveMapping mapping;
    AboveCues cues;
    /* Falling through Battlefield's left platform, dropped through: it is
     * above from the first tick of the fall, 3 units up. */
    A11yMatchState dropped =
        with_floor_above(match_at(-40.0f, 24.2f, true), kTopPlatform, 27.2f, true);
    AboveTargets targets = cues.tick(dropped, mapping);
    assert(targets.platform.has_value() && near(targets.platform->gain, 0.2f + 0.8f * 0.95f));
    /* Falling further, it fades. */
    dropped.you.y = 4.0f;
    dropped.above.rise = 23.2f;
    assert(cues.tick(dropped, mapping).platform->gain < targets.platform->gain);
    /* Recovering under a stage: its underside above, in the air. */
    A11yMatchState under = with_ceiling(match_at(60.0f, -30.0f, true), 10, -10.0f);
    targets = cues.tick(under, mapping);
    assert(targets.ceiling.has_value() && near(targets.ceiling->gain, 0.2f + 0.8f * 0.6f));
}

void silent_while_paused_before_go_out_and_outside_a_match() {
    AboveMapping mapping;
    mapping.hold_ticks = 5;
    A11yMatchState paused = under_the_top_platform();
    paused.paused = true;
    A11yMatchState before_go = under_the_top_platform();
    before_go.you.can_move = false;
    A11yMatchState out = under_the_top_platform();
    out.you.out = true;
    A11yMatchState none{};
    none.below.line = -1;
    none.above.line = -1;
    for (const A11yMatchState& silent : {paused, before_go, out, none}) {
        AboveCues cues;
        cues.tick(under_the_top_platform(), mapping);
        /* At once, whatever the hold, which is forgotten. */
        AboveTargets targets = cues.tick(silent, mapping);
        assert(!targets.platform.has_value() && !targets.ceiling.has_value());
        targets = cues.tick(match_at(80.0f, 0.0f, false), mapping);
        assert(!targets.platform.has_value() && !targets.ceiling.has_value());
    }
    /* Forgotten by hand, as the port menu's silence does. */
    AboveCues cues;
    cues.tick(under_the_blocks(), mapping);
    cues.forget();
    assert(!cues.tick(match_at(80.0f, 0.0f, false), mapping).ceiling.has_value());
    /* Slow motion's skipped ticks are no pause. */
    A11yMatchState held = under_the_blocks();
    held.fighters_held = true;
    assert(cues.tick(held, mapping).ceiling.has_value());
}

void the_preview_rises_from_the_level_floor_to_full() {
    const AboveCueMapping mapping{50.0f, 0.2f, 0.5f};
    const int pulses = a11y::preview_pulses(mapping.interval);
    assert(pulses >= 3);
    const double last = (pulses - 1) * static_cast<double>(mapping.interval);
    auto first = a11y::above_cue_preview(0.0, mapping);
    assert(first.has_value() && first->pan == 0.0f && first->pitch == 1.0f);
    assert(near(first->gain, 0.2f) && near(first->interval, 0.5f));
    /* Halfway through the pulses, halfway up; at the last pulse, full, and
     * held there to the end. */
    assert(near(a11y::above_cue_preview(last / 2.0, mapping)->gain, 0.6f));
    assert(near(a11y::above_cue_preview(last, mapping)->gain, 1.0f));
    const double end = a11y::pulses_seconds(mapping.interval, pulses);
    assert(near(a11y::above_cue_preview(end - 0.01, mapping)->gain, 1.0f));
    assert(!a11y::above_cue_preview(end, mapping).has_value());
    /* Both cues' defaults: a few pulses, ending by about two seconds. */
    const AboveMapping defaults;
    for (const AboveCueMapping& cue : {defaults.platform, defaults.ceiling}) {
        assert(a11y::preview_pulses(cue.interval) >= 3);
        assert(a11y::above_cue_preview(cue.interval, cue).has_value());
        assert(!a11y::above_cue_preview(a11y::kPreviewSeconds + 0.5, cue).has_value());
    }
}

}  // namespace

int main() {
    a_platform_above_sounds_the_platform_above_cue();
    a_bare_floor_above_sounds_the_platform_above_cue();
    a_ceiling_above_sounds_the_ceiling_cue();
    the_nearer_alone_sounds();
    each_is_silent_out_of_its_range();
    the_gain_runs_from_the_level_floor_to_full();
    the_hold_keeps_the_last_level();
    a_find_within_the_hold_takes_over_at_once();
    the_other_cue_ends_the_hold();
    both_sound_on_the_ground_and_in_the_air();
    silent_while_paused_before_go_out_and_outside_a_match();
    the_preview_rises_from_the_level_floor_to_full();
    std::cout << "above_cues: all tests passed\n";
    return 0;
}
