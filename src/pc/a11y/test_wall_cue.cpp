/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The wall cue's driver against hand-written match snapshots, with Onett's
 * Drugstore wall as measured (.scratch/platform-wall-ceiling-cues/issues/
 * 01-above-and-beside-you.md): a wall on each side, both at once, the pan
 * and loudness at the range, halfway and at the wall, out of range, on the
 * ground and in the air, silent while hanging on a ledge, knocked out,
 * paused, before GO and outside a match; the mapping's values; a side
 * sounding kept out to the release margin as the collision box sways, for
 * its own face alone, and forgotten; a sounding side kept by the margin
 * casts beyond the box's top and bottom when they meet its face, which
 * never start one, the nearer of the box's wall and the margin casts'
 * deciding; and the preview's moments. */
#include "wall_cue.hpp"
#include "cue_preview.hpp"
#include "test_match_snapshot.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>

namespace {

using namespace match_test;
using a11y::WallCue;
using a11y::WallMapping;
using a11y::WallTargets;

bool near(float a, float b) {
    return std::fabs(a - b) < 1e-4f;
}

/* Onett's Drugstore's right face, a RightWall line, and a LeftWall line
 * for a wall on your right. */
constexpr int kDrugstore = 48;
constexpr int kRightSideWall = 30;

/* You on Onett's awning at player 1's start, the opponent far off, no
 * wall found until one is given. */
A11yMatchState on_the_awning(bool airborne = false) {
    A11yMatchState match{};
    match.running = true;
    match.you = fighter(0, -47.7f, 18.7f);
    match.you.airborne = airborne;
    match.below.found = true;
    match.below.line = 7;
    match.below.y = 18.7f;
    match.wall_left.line = -1;
    match.wall_right.line = -1;
    match.opponent_count = 1;
    match.opponents[0] = fighter(1, 40.0f, 0.0f);
    match.stage = final_destination();
    return match;
}

/* A wall the box's casts meet, its face named by its own line. */
A11yWall wall(int line, float distance, float x) {
    A11yWall found{};
    found.found = true;
    found.line = line;
    found.distance = distance;
    found.x = x;
    found.y = 20.0f;
    found.face = line;
    return found;
}

/* The margin cast above the box's top meeting a face this far out. */
void above_meets(A11yWall& wall, int face, float distance) {
    wall.margin[A11Y_WALL_MARGIN_ABOVE] = A11yWallCast{true, face, distance};
}

/* The margin cast below the box's bottom meeting a face this far out. */
void below_meets(A11yWall& wall, int face, float distance) {
    wall.margin[A11Y_WALL_MARGIN_BELOW] = A11yWallCast{true, face, distance};
}

/* The Drugstore's wall this far to your left. */
A11yMatchState wall_on_the_left(float distance, bool airborne = false) {
    A11yMatchState match = on_the_awning(airborne);
    match.wall_left = wall(kDrugstore, distance, -60.8f);
    return match;
}

A11yMatchState wall_on_the_right(float distance) {
    A11yMatchState match = on_the_awning();
    match.wall_right = wall(kRightSideWall, distance, -30.0f);
    return match;
}

/* One tick of a fresh driver, nothing sounding before it. */
WallTargets beside(const A11yMatchState& match, const WallMapping& mapping = WallMapping{}) {
    WallCue cue;
    return cue.tick(match, mapping);
}

void silent_with_no_wall() {
    WallTargets t = beside(on_the_awning());
    assert(!t.left.has_value() && !t.right.has_value());
}

void a_wall_on_each_side() {
    WallTargets left = beside(wall_on_the_left(11.0f));
    assert(left.left.has_value() && !left.right.has_value());
    assert(left.left->pan < 0.0f);
    assert(left.left->pitch == 1.0f);
    WallTargets right = beside(wall_on_the_right(11.0f));
    assert(right.right.has_value() && !right.left.has_value());
    assert(right.right->pan > 0.0f);
    /* The same distance, mirrored. */
    assert(near(right.right->pan, -left.left->pan));
    assert(near(right.right->gain, left.left->gain));
}

void both_at_once() {
    /* Between two walls, the left one nearer: both sound, the nearer
     * louder and more central. */
    A11yMatchState between = wall_on_the_left(5.0f);
    between.wall_right = wall(kRightSideWall, 20.0f, -20.0f);
    WallTargets both = beside(between);
    assert(both.left.has_value() && both.right.has_value());
    assert(both.left->pan < 0.0f && both.right->pan > 0.0f);
    assert(both.left->gain > both.right->gain);
    assert(-both.left->pan < both.right->pan);
}

void pan_and_loudness_from_the_range_to_the_wall() {
    const WallMapping defaults;
    /* At the range: fully to the side, at the level floor. */
    WallTargets far = beside(wall_on_the_left(defaults.range));
    assert(far.left.has_value());
    assert(near(far.left->pan, -1.0f) && near(far.left->gain, defaults.level_floor));
    /* Halfway: halfway in both. */
    WallTargets half = beside(wall_on_the_right(defaults.range / 2.0f));
    assert(half.right.has_value());
    assert(near(half.right->pan, (1.0f + defaults.pan_floor) / 2.0f));
    assert(near(half.right->gain, (1.0f + defaults.level_floor) / 2.0f));
    /* Touching it: the pan floor, full. */
    WallTargets touching = beside(wall_on_the_left(0.0f));
    assert(near(touching.left->pan, -defaults.pan_floor) && near(touching.left->gain, 1.0f));
    /* Nearer is louder and more central all the way. */
    float last_gain = 0.0f;
    float last_pan = 1.1f;
    for (float d = defaults.range; d >= 0.0f; d -= 1.0f) {
        auto t = beside(wall_on_the_right(d)).right;
        assert(t.has_value());
        assert(t->gain > last_gain && t->pan < last_pan);
        last_gain = t->gain;
        last_pan = t->pan;
    }
    /* The mapping's values move both ends. */
    const WallMapping wide{50.0f, 0.4f, 0.1f};
    auto at_range = beside(wall_on_the_right(50.0f), wide).right;
    assert(at_range.has_value() && near(at_range->pan, 1.0f) && near(at_range->gain, 0.1f));
    auto at_wall = beside(wall_on_the_right(0.0f), wide).right;
    assert(near(at_wall->pan, 0.4f) && near(at_wall->gain, 1.0f));
}

void out_of_range_is_silent() {
    const WallMapping defaults;
    /* The snapshot searches out to the release margin past the range, but
     * nothing sounding, a wall found there stays silent. */
    WallTargets t = beside(wall_on_the_left(defaults.range + 0.5f));
    assert(!t.left.has_value() && !t.right.has_value());
    t = beside(wall_on_the_left(11.0f), WallMapping{10.0f});
    assert(!t.left.has_value());
}

void a_sounding_side_is_kept_out_to_the_release_margin() {
    const WallMapping defaults;
    assert(defaults.release_margin > 0.0f);
    const float range = defaults.range;
    const float release = range + defaults.release_margin;
    WallCue cue;
    /* Starting just inside the range, then swaying out past it and back
     * while standing still: the hiss holds, at the range's pan and level. */
    auto at_edge = cue.tick(wall_on_the_left(range - 0.1f), defaults).left;
    assert(at_edge.has_value());
    for (float d : {range + 0.1f, release - 0.01f, range - 0.1f, release}) {
        auto swayed = cue.tick(wall_on_the_left(d), defaults).left;
        assert(swayed.has_value());
        if (d > range) {
            assert(near(swayed->pan, -1.0f) && near(swayed->gain, defaults.level_floor));
        }
    }
    /* Past the margin it stops, and coming back inside the margin alone
     * does not start it again: only the range does. */
    assert(!cue.tick(wall_on_the_left(release + 0.1f), defaults).left.has_value());
    assert(!cue.tick(wall_on_the_left(range + 0.1f), defaults).left.has_value());
    assert(cue.tick(wall_on_the_left(range), defaults).left.has_value());
    /* A wall lost from the search ends it at once. */
    A11yMatchState none = on_the_awning();
    assert(!cue.tick(none, defaults).left.has_value());
    assert(!cue.tick(wall_on_the_left(range + 0.1f), defaults).left.has_value());
    /* Each side keeps its own: the right starts in range while the left,
     * outside the range, stays silent. */
    A11yMatchState both = wall_on_the_left(range + 1.0f);
    both.wall_right = wall(kRightSideWall, range - 1.0f, -20.0f);
    WallTargets t = cue.tick(both, defaults);
    assert(!t.left.has_value() && t.right.has_value());
    both.wall_right.distance = range + 1.0f;
    t = cue.tick(both, defaults);
    assert(!t.left.has_value() && t.right.has_value());
    /* A margin of 0 is no hold at all. */
    WallMapping none_kept = defaults;
    none_kept.release_margin = 0.0f;
    WallCue strict;
    assert(strict.tick(wall_on_the_left(range), none_kept).left.has_value());
    assert(!strict.tick(wall_on_the_left(range + 0.1f), none_kept).left.has_value());
}

void the_margin_casts_keep_a_sounding_wall_but_never_start_one() {
    const WallMapping defaults;
    /* Hyrule Temple's leaning pillar over the slope below it: its bottom
     * end level with your head, met by the box on one tick and missed on
     * the next as the idle animation sways the box's top; the margin cast
     * above the head meets its face every tick, a little nearer, since it
     * leans out over you. */
    A11yMatchState met = wall_on_the_right(18.0f);
    above_meets(met.wall_right, kRightSideWall, 17.0f);
    A11yMatchState missed = on_the_awning();
    above_meets(missed.wall_right, kRightSideWall, 17.0f);
    WallCue cue;
    /* The nearer of the two decides, on both ticks alike: no wobble. */
    auto at_margin = beside(wall_on_the_right(17.0f)).right;
    auto first = cue.tick(met, defaults).right;
    assert(first.has_value() && near(first->gain, at_margin->gain) &&
           near(first->pan, at_margin->pan));
    for (int i = 0; i < 6; i++) {
        auto kept = cue.tick(missed, defaults).right;
        assert(kept.has_value() && near(kept->gain, at_margin->gain) &&
               near(kept->pan, at_margin->pan));
        auto again = cue.tick(met, defaults).right;
        assert(again.has_value() && near(again->gain, at_margin->gain));
    }
    /* Past the release margin, even the margin cast lets it go. */
    A11yMatchState far = on_the_awning();
    above_meets(far.wall_right, kRightSideWall, defaults.release() + 0.5f);
    assert(!cue.tick(far, defaults).right.has_value());
    /* The margin casts alone never start the hiss, however near. */
    WallCue fresh;
    A11yMatchState margin_only = on_the_awning();
    above_meets(margin_only.wall_right, kRightSideWall, 2.0f);
    assert(!fresh.tick(margin_only, defaults).right.has_value());
    assert(!fresh.tick(margin_only, defaults).right.has_value());
    /* Nor keep one after a pause forgot it. */
    assert(fresh.tick(met, defaults).right.has_value());
    A11yMatchState paused = met;
    paused.paused = true;
    assert(!fresh.tick(paused, defaults).right.has_value());
    assert(!fresh.tick(missed, defaults).right.has_value());
}

void the_margin_casts_keep_only_the_sounding_face() {
    const WallMapping defaults;
    constexpr int kAnotherFace = 61;
    /* The wall beside you ends, and the cast above your head meets another
     * face, an overhang's side: the hiss stops. */
    WallCue cue;
    assert(cue.tick(wall_on_the_right(10.0f), defaults).right.has_value());
    A11yMatchState overhang = on_the_awning();
    above_meets(overhang.wall_right, kAnotherFace, 5.0f);
    assert(!cue.tick(overhang, defaults).right.has_value());
    /* Below the feet, the far face of a pit: the same. */
    assert(cue.tick(wall_on_the_right(10.0f), defaults).right.has_value());
    A11yMatchState pit = on_the_awning();
    below_meets(pit.wall_right, kAnotherFace, 12.0f);
    assert(!cue.tick(pit, defaults).right.has_value());
    /* Another face nearer above, the sounding wall beside you still met:
     * the hiss stays the box's wall's. */
    assert(cue.tick(wall_on_the_right(20.0f), defaults).right.has_value());
    A11yMatchState both = wall_on_the_right(20.0f);
    above_meets(both.wall_right, kAnotherFace, 3.0f);
    auto beside_only = beside(wall_on_the_right(20.0f)).right;
    auto heard = cue.tick(both, defaults).right;
    assert(heard.has_value() && near(heard->gain, beside_only->gain));
    /* The box meeting a farther face past the range while the margin cast
     * still meets the sounding one: the sounding one, nearer, decides, and
     * stays the face sounded for. */
    WallCue held;
    A11yMatchState start = wall_on_the_right(15.0f);
    assert(held.tick(start, defaults).right.has_value());
    A11yMatchState farther = on_the_awning();
    farther.wall_right = wall(kAnotherFace, defaults.range + 1.0f, -10.0f);
    above_meets(farther.wall_right, kRightSideWall, 14.0f);
    auto kept = held.tick(farther, defaults).right;
    auto at_14 = beside(wall_on_the_right(14.0f)).right;
    assert(kept.has_value() && near(kept->gain, at_14->gain));
    A11yMatchState sounding_only = on_the_awning();
    above_meets(sounding_only.wall_right, kRightSideWall, 14.0f);
    assert(held.tick(sounding_only, defaults).right.has_value());
}

void the_box_keeps_only_the_sounding_face_past_the_range() {
    const WallMapping defaults;
    constexpr int kAnotherFace = 61;
    const float swayed = defaults.range + defaults.release_margin / 2.0f;
    /* The sounding wall ends, and the box meets another face past the
     * range, within the release margin: that wall never started the hiss,
     * so it does not keep it. */
    WallCue ended;
    assert(ended.tick(wall_on_the_right(defaults.range - 1.0f), defaults).right.has_value());
    A11yMatchState another = on_the_awning();
    another.wall_right = wall(kAnotherFace, swayed, -10.0f);
    assert(!ended.tick(another, defaults).right.has_value());
    /* Within the range, it starts the hiss as any wall does. */
    another.wall_right.distance = defaults.range - 1.0f;
    assert(ended.tick(another, defaults).right.has_value());
}

void silence_forgets_the_sounding_sides() {
    const WallMapping defaults;
    const float swayed = defaults.range + defaults.release_margin / 2.0f;
    /* A pause, hanging on a ledge or forget(): past the range the side
     * does not come back on its own. */
    WallCue cue;
    assert(cue.tick(wall_on_the_left(defaults.range), defaults).left.has_value());
    A11yMatchState paused = wall_on_the_left(swayed);
    paused.paused = true;
    assert(!cue.tick(paused, defaults).left.has_value());
    assert(!cue.tick(wall_on_the_left(swayed), defaults).left.has_value());
    assert(cue.tick(wall_on_the_left(defaults.range), defaults).left.has_value());
    A11yMatchState hanging = wall_on_the_left(swayed, true);
    hanging.you.on_ledge = true;
    assert(!cue.tick(hanging, defaults).left.has_value());
    assert(!cue.tick(wall_on_the_left(swayed), defaults).left.has_value());
    assert(cue.tick(wall_on_the_left(defaults.range), defaults).left.has_value());
    cue.forget();
    assert(!cue.tick(wall_on_the_left(swayed), defaults).left.has_value());
}

void in_the_air_as_on_the_ground() {
    /* Jumping beside the wall, or under the stage beside its underside's
     * wall. */
    WallTargets air = beside(wall_on_the_left(8.0f, true));
    WallTargets ground = beside(wall_on_the_left(8.0f));
    assert(air.left.has_value());
    assert(near(air.left->pan, ground.left->pan) && near(air.left->gain, ground.left->gain));
    /* Nothing below, the gap warning's place: the wall cue sounds on. */
    A11yMatchState under = wall_on_the_left(8.0f, true);
    under.below = A11yFloorBelow{};
    under.below.line = -1;
    assert(beside(under).left.has_value());
}

void silent_while_hanging_on_a_ledge() {
    /* Hanging from Battlefield's right ledge, the stage's side about 4
     * away on the left: a hanging fighter is in the air too. */
    A11yMatchState hanging = on_the_awning(true);
    hanging.you.x = 70.8f;
    hanging.you.y = -18.8f;
    hanging.you.on_ledge = true;
    hanging.below = A11yFloorBelow{};
    hanging.below.line = -1;
    hanging.wall_left = wall(16, 4.0f, 66.0f);
    WallTargets t = beside(hanging);
    assert(!t.left.has_value() && !t.right.has_value());
    /* Getting up, past the hang: it sounds again. */
    hanging.you.on_ledge = false;
    assert(beside(hanging).left.has_value());
}

void silent_while_out_paused_before_go_and_outside_a_match() {
    A11yMatchState out = wall_on_the_left(5.0f);
    out.you.out = true;
    WallTargets t = beside(out);
    assert(!t.left.has_value() && !t.right.has_value());
    A11yMatchState paused = wall_on_the_left(5.0f);
    paused.paused = true;
    t = beside(paused);
    assert(!t.left.has_value() && !t.right.has_value());
    A11yMatchState before_go = wall_on_the_left(5.0f);
    before_go.you.can_move = false;
    t = beside(before_go);
    assert(!t.left.has_value() && !t.right.has_value());
    A11yMatchState none{};
    none.wall_left.line = -1;
    none.wall_right.line = -1;
    t = beside(none);
    assert(!t.left.has_value() && !t.right.has_value());
    /* Slow motion's skipped ticks are no pause. */
    A11yMatchState held = wall_on_the_left(5.0f);
    held.fighters_held = true;
    assert(beside(held).left.has_value());
}

void the_preview_nears_a_wall_on_the_left_then_on_the_right() {
    const WallMapping mapping;
    const double side = a11y::kWallPreviewSide;
    /* On the left from the range at the start to the wall, held there to
     * the side's end. */
    auto first = a11y::wall_cue_preview(0.0, mapping);
    assert(first.has_value() && first->left.has_value() && !first->right.has_value());
    assert(near(first->left->pan, -1.0f) && near(first->left->gain, mapping.level_floor));
    auto touching = a11y::wall_cue_preview(a11y::kWallPreviewNearing, mapping);
    assert(near(touching->left->pan, -mapping.pan_floor) && near(touching->left->gain, 1.0f));
    auto last = a11y::wall_cue_preview(side - 0.001, mapping);
    assert(last.has_value() && last->left.has_value());
    assert(near(last->left->pan, -mapping.pan_floor) && near(last->left->gain, 1.0f));
    /* Nearing between: louder and more central every step. */
    float before = 0.0f;
    float pan_before = -1.1f;
    for (double seconds = 0.0; seconds < a11y::kWallPreviewNearing; seconds += 0.1) {
        auto at = a11y::wall_cue_preview(seconds, mapping);
        assert(at->left.has_value() && at->left->gain > before && at->left->pan > pan_before);
        before = at->left->gain;
        pan_before = at->left->pan;
    }
    /* The pause: neither side. */
    const double right_from = side + a11y::kWallPreviewPause;
    auto pause = a11y::wall_cue_preview(side + a11y::kWallPreviewPause / 2.0, mapping);
    assert(pause.has_value() && !pause->left.has_value() && !pause->right.has_value());
    /* Then the right, the same way. */
    auto right = a11y::wall_cue_preview(right_from, mapping);
    assert(right.has_value() && right->right.has_value() && !right->left.has_value());
    assert(near(right->right->pan, 1.0f) && near(right->right->gain, mapping.level_floor));
    auto right_last = a11y::wall_cue_preview(right_from + side - 0.001, mapping);
    assert(near(right_last->right->pan, mapping.pan_floor) && near(right_last->right->gain, 1.0f));
    /* Its end, about two seconds in. */
    const double end = right_from + side;
    assert(!a11y::wall_cue_preview(end, mapping).has_value());
    assert(end > 1.5 && end < 2.5);
}

}  // namespace

int main() {
    silent_with_no_wall();
    a_wall_on_each_side();
    both_at_once();
    pan_and_loudness_from_the_range_to_the_wall();
    out_of_range_is_silent();
    a_sounding_side_is_kept_out_to_the_release_margin();
    the_margin_casts_keep_a_sounding_wall_but_never_start_one();
    the_margin_casts_keep_only_the_sounding_face();
    the_box_keeps_only_the_sounding_face_past_the_range();
    silence_forgets_the_sounding_sides();
    in_the_air_as_on_the_ground();
    silent_while_hanging_on_a_ledge();
    silent_while_out_paused_before_go_and_outside_a_match();
    the_preview_nears_a_wall_on_the_left_then_on_the_right();
    std::cout << "wall_cue: all tests passed\n";
    return 0;
}
