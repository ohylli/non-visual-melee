/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The marked locations' table: each marked stage found by its ground and by
 * its stage select tile, an unmarked one by neither, and each floor line's
 * location. */
#include "marked_locations.hpp"
#include <cassert>
#include <iostream>
#include <set>
#include <string_view>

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
    unmarked();
    every_stage();
    std::cout << "marked_locations: all tests passed\n";
    return 0;
}
