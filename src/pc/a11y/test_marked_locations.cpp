/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The marked locations' table: each marked stage found by its ground and by
 * its stage select tile, an unmarked one by neither, and each floor line's
 * location. */
#include "marked_locations.hpp"
#include <cassert>
#include <iostream>
#include <set>
#include <string_view>
#include <utility>

namespace {

/* The name of the location holding line on the stage, or empty for none. */
std::string_view name_at(const a11y::MarkedStage& stage, int line) {
    const int index = stage.location_of(line);
    return index < 0 ? std::string_view() : stage.locations[index].name;
}

/* Battlefield by its ground and by its tile, the same entry. */
void battlefield_by_ground_and_tile() {
    const a11y::MarkedStage* by_ground = a11y::marked_stage(A11Y_Gr_Kind_Battle);
    const a11y::MarkedStage* by_tile = a11y::marked_stage(A11Y_St_Kind_Battle);
    assert(by_ground != nullptr && by_ground == by_tile);
    assert(by_ground->ground == A11Y_Gr_Kind_Battle && by_ground->stage == A11Y_St_Kind_Battle);
}

/* Battlefield's four locations, the main floor three lines. */
void battlefield_lines() {
    const a11y::MarkedStage& stage = *a11y::marked_stage(A11Y_Gr_Kind_Battle);
    assert(stage.locations.size() == 4);
    assert(
        name_at(stage, 0) == "main" && name_at(stage, 1) == "main" && name_at(stage, 5) == "main");
    assert(name_at(stage, 2) == "left");
    assert(name_at(stage, 4) == "right");
    assert(name_at(stage, 3) == "top");
    /* The walls and the underside, and no line. */
    for (int line : {-1, 6, 7, 22, 23, 1000}) {
        assert(stage.location_of(line) == -1);
    }
}

/* Pokémon Stadium by its ground and by its tile, the same entry. */
void stadium_by_ground_and_tile() {
    const a11y::MarkedStage* by_ground = a11y::marked_stage(A11Y_Gr_Kind_PStadium);
    const a11y::MarkedStage* by_tile = a11y::marked_stage(A11Y_St_Kind_PStadium);
    assert(by_ground != nullptr && by_ground == by_tile);
    assert(by_ground->ground == A11Y_Gr_Kind_PStadium && by_ground->stage == A11Y_St_Kind_PStadium);
}

/* Pokémon Stadium's neutral form: the main floor five lines, the end pieces
 * the transformed forms keep included, and two platforms. */
void stadium_lines() {
    const a11y::MarkedStage& stage = *a11y::marked_stage(A11Y_Gr_Kind_PStadium);
    assert(stage.locations.size() == 3);
    for (int line : {51, 52, 34, 53, 54}) {
        assert(name_at(stage, line) == "main");
    }
    assert(name_at(stage, 35) == "left");
    assert(name_at(stage, 36) == "right");
    for (int line : {-1, 0, 33, 37, 50, 55, 135}) {
        assert(stage.location_of(line) == -1);
    }
}

/* Pokémon Stadium's marks stand while its neutral layout does: waiting
 * neutral, and through a transformation's loading and preview, until the
 * layout sinks; not while it sinks, the new form stands or the neutral
 * layout rises again; again once it has risen. Every other stage's
 * always stand. */
void stadium_marks_stand() {
    constexpr A11yGround kStadium = A11Y_Gr_Kind_PStadium;
    constexpr int kNeutral = 5;
    constexpr int kRock = 6;
    /* Neutral waiting, then a transformation to rock: loading, preview,
     * sinking, rising, tidying, rock waiting. */
    assert(a11y::marks_stand(kStadium, kNeutral, 0));
    assert(a11y::marks_stand(kStadium, kRock, 1));
    assert(a11y::marks_stand(kStadium, kRock, 2));
    assert(a11y::marks_stand(kStadium, kRock, 3));
    assert(!a11y::marks_stand(kStadium, kRock, 4));
    assert(!a11y::marks_stand(kStadium, kRock, 5));
    assert(!a11y::marks_stand(kStadium, kRock, 6));
    assert(!a11y::marks_stand(kStadium, kRock, 0));
    /* The return: preview, rock sinking, neutral rising, tidying. */
    assert(!a11y::marks_stand(kStadium, kNeutral, 2));
    assert(!a11y::marks_stand(kStadium, kNeutral, 3));
    assert(!a11y::marks_stand(kStadium, kNeutral, 4));
    assert(!a11y::marks_stand(kStadium, kNeutral, 5));
    assert(a11y::marks_stand(kStadium, kNeutral, 6));
    /* Other stages, and a stadium with no part 2 read. */
    assert(a11y::marks_stand(A11Y_Gr_Kind_Battle, kRock, 4));
    assert(a11y::marks_stand(A11Y_Gr_Kind_Battle, -1, -1));
    assert(a11y::marks_stand(kStadium, -1, -1));
}

/* Princess Peach's Castle by its ground and by its tile, the same entry. */
void castle_by_ground_and_tile() {
    const a11y::MarkedStage* by_ground = a11y::marked_stage(A11Y_Gr_Kind_Castle);
    const a11y::MarkedStage* by_tile = a11y::marked_stage(A11Y_St_Kind_Castle);
    assert(by_ground != nullptr && by_ground == by_tile);
    assert(by_ground->ground == A11Y_Gr_Kind_Castle && by_ground->stage == A11Y_St_Kind_Castle);
}

/* Princess Peach's Castle's seven locations, each roof with its red bridge,
 * the tower three lines; every other switch block and the lines never seen
 * unmarked. */
void castle_lines() {
    const a11y::MarkedStage& stage = *a11y::marked_stage(A11Y_Gr_Kind_Castle);
    assert(stage.locations.size() == 7);
    for (int line : {3, 4, 5, 23, 24}) {
        assert(name_at(stage, line) == "left");
    }
    assert(name_at(stage, 6) == "left step");
    for (int line : {7, 8, 9}) {
        assert(name_at(stage, line) == "tower");
    }
    assert(name_at(stage, 10) == "right step");
    for (int line : {11, 12, 13, 25, 26}) {
        assert(name_at(stage, line) == "right");
    }
    assert(name_at(stage, 14) == "left lift");
    assert(name_at(stage, 15) == "right lift");
    /* The lines never seen, the green blocks and platforms, the red brick
     * blocks, the walls and undersides, and no line. */
    for (int line : {-1, 0, 1, 2, 16, 17, 18, 19, 20, 21, 22, 27, 50}) {
        assert(stage.location_of(line) == -1);
    }
    /* Its switches and lifts move floors, but its marks always stand. */
    assert(a11y::marks_stand(A11Y_Gr_Kind_Castle, -1, -1));
}

/* Yoshi's Story by its ground and by its tile, the same entry. */
void story_by_ground_and_tile() {
    const a11y::MarkedStage* by_ground = a11y::marked_stage(A11Y_Gr_Kind_Story);
    const a11y::MarkedStage* by_tile = a11y::marked_stage(A11Y_St_Kind_Story);
    assert(by_ground != nullptr && by_ground == by_tile);
    assert(by_ground->ground == A11Y_Gr_Kind_Story && by_ground->stage == A11Y_St_Kind_Story);
}

/* Yoshi's Story's five locations, the main floor three lines, the cloud
 * one; the walls unmarked. */
void story_lines() {
    const a11y::MarkedStage& stage = *a11y::marked_stage(A11Y_Gr_Kind_Story);
    assert(stage.locations.size() == 5);
    for (int line : {2, 3, 6}) {
        assert(name_at(stage, line) == "main");
    }
    assert(name_at(stage, 1) == "left");
    assert(name_at(stage, 5) == "right");
    assert(name_at(stage, 4) == "top");
    assert(name_at(stage, 0) == "cloud");
    /* The walls down each side, and no line. */
    for (int line : {-1, 7, 17, 18, 28, 29}) {
        assert(stage.location_of(line) == -1);
    }
    /* The cloud moves, but the marks always stand. */
    assert(a11y::marks_stand(A11Y_Gr_Kind_Story, -1, -1));
}

/* Fountain of Dreams by its ground and by its tile, the same entry. */
void fountain_by_ground_and_tile() {
    const a11y::MarkedStage* by_ground = a11y::marked_stage(A11Y_Gr_Kind_Izumi);
    const a11y::MarkedStage* by_tile = a11y::marked_stage(A11Y_St_Kind_Izumi);
    assert(by_ground != nullptr && by_ground == by_tile);
    assert(by_ground->ground == A11Y_Gr_Kind_Izumi && by_ground->stage == A11Y_St_Kind_Izumi);
}

/* Fountain of Dreams' four locations, the main floor five lines; the
 * basin's underside and the stem unmarked. */
void fountain_lines() {
    const a11y::MarkedStage& stage = *a11y::marked_stage(A11Y_Gr_Kind_Izumi);
    assert(stage.locations.size() == 4);
    for (int line : {3, 4, 5, 6, 7}) {
        assert(name_at(stage, line) == "main");
    }
    assert(name_at(stage, 0) == "left");
    assert(name_at(stage, 1) == "right");
    assert(name_at(stage, 2) == "top");
    /* The underside's ceilings, the walls, and no line. */
    for (int line : {-1, 8, 11, 12, 22, 23, 33, 34}) {
        assert(stage.location_of(line) == -1);
    }
    /* The side platforms move and sink, but the marks always stand. */
    assert(a11y::marks_stand(A11Y_Gr_Kind_Izumi, -1, -1));
}

/* Jungle Japes by its ground and by its tile, the same entry. */
void japes_by_ground_and_tile() {
    const a11y::MarkedStage* by_ground = a11y::marked_stage(A11Y_Gr_Kind_Garden);
    const a11y::MarkedStage* by_tile = a11y::marked_stage(A11Y_St_Kind_Garden);
    assert(by_ground != nullptr && by_ground == by_tile);
    assert(by_ground->ground == A11Y_Gr_Kind_Garden && by_ground->stage == A11Y_St_Kind_Garden);
}

/* Jungle Japes' four locations, one line each; the undersides unmarked. */
void japes_lines() {
    const a11y::MarkedStage& stage = *a11y::marked_stage(A11Y_Gr_Kind_Garden);
    assert(stage.locations.size() == 4);
    assert(name_at(stage, 0) == "main");
    assert(name_at(stage, 1) == "left");
    assert(name_at(stage, 2) == "right");
    assert(name_at(stage, 3) == "top");
    /* The undersides' ceilings, the walls, and no line. */
    for (int line : {-1, 4, 9, 10, 11, 15, 16, 20, 21}) {
        assert(stage.location_of(line) == -1);
    }
    /* Nothing moves, so the marks always stand. */
    assert(a11y::marks_stand(A11Y_Gr_Kind_Garden, -1, -1));
}

/* Hyrule Temple by its ground and by its tile, the same entry. */
void temple_by_ground_and_tile() {
    const a11y::MarkedStage* by_ground = a11y::marked_stage(A11Y_Gr_Kind_Shrine);
    const a11y::MarkedStage* by_tile = a11y::marked_stage(A11Y_St_Kind_Shrine);
    assert(by_ground != nullptr && by_ground == by_tile);
    assert(by_ground->ground == A11Y_Gr_Kind_Shrine && by_ground->stage == A11Y_St_Kind_Shrine);
}

/* Hyrule Temple's fourteen locations, every floor line marked; the
 * ceilings and walls unmarked. */
void temple_lines() {
    const a11y::MarkedStage& stage = *a11y::marked_stage(A11Y_Gr_Kind_Shrine);
    assert(stage.locations.size() == 14);
    const std::pair<int, const char*> lines[] = {{0, "left"}, {6, "left"}, {27, "gazebo"},
        {41, "bridge"}, {7, "main"}, {13, "main"}, {25, "top"}, {29, "valley"}, {31, "valley"},
        {32, "pillar"}, {33, "right"}, {37, "right"}, {24, "slab"}, {23, "right lower"},
        {22, "right upper"}, {21, "shelf"}, {14, "cave"}, {20, "cave"}, {38, "bottom"},
        {40, "bottom"}};
    for (auto [line, name] : lines) {
        assert(name_at(stage, line) == name);
    }
    /* Every one of the 42 floor lines (0 to 41) is in a location. */
    for (int line = 0; line <= 41; line++) {
        assert(stage.location_of(line) != -1);
    }
    /* The ceilings, the walls, and no line. */
    for (int line : {-1, 42, 51, 52, 58, 61, 65, 70, 76, 77, 88, 90}) {
        assert(stage.location_of(line) == -1);
    }
    /* Nothing moves, so the marks always stand. */
    assert(a11y::marks_stand(A11Y_Gr_Kind_Shrine, -1, -1));
}

/* Unmarked stages, and none, by either key. */
void unmarked() {
    assert(a11y::marked_stage(A11Y_Gr_Kind_Last) == nullptr);
    assert(a11y::marked_stage(A11Y_NO_GROUND) == nullptr);
    assert(a11y::marked_stage(A11Y_St_Kind_Last) == nullptr);
    assert(a11y::marked_stage(A11Y_NO_STAGE) == nullptr);
}

/* Every marked stage: found by both keys, its names short, distinct and
 * non-empty, no line in two locations. */
void every_stage() {
    assert(!a11y::marked_stages().empty());
    for (const a11y::MarkedStage& stage : a11y::marked_stages()) {
        assert(a11y::marked_stage(stage.ground) == &stage);
        assert(a11y::marked_stage(stage.stage) == &stage);
        std::set<std::string_view> names;
        std::set<int> lines;
        for (const a11y::MarkedLocation& location : stage.locations) {
            assert(!location.name.empty() && location.name.size() <= 12);
            assert(names.insert(location.name).second);
            assert(!location.lines.empty());
            for (int line : location.lines) {
                assert(line >= 0 && lines.insert(line).second);
            }
        }
    }
}

}  // namespace

int main() {
    battlefield_by_ground_and_tile();
    battlefield_lines();
    stadium_by_ground_and_tile();
    stadium_lines();
    stadium_marks_stand();
    castle_by_ground_and_tile();
    castle_lines();
    story_by_ground_and_tile();
    story_lines();
    fountain_by_ground_and_tile();
    fountain_lines();
    japes_by_ground_and_tile();
    japes_lines();
    temple_by_ground_and_tile();
    temple_lines();
    unmarked();
    every_stage();
    std::cout << "marked_locations: all tests passed\n";
    return 0;
}
