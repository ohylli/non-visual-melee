/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The marked locations (.scratch/marked-locations/spec.md; primer
 * docs/a11y/gameplay-state.md, "Marked locations"): named parts of a stage,
 * each one or more whole floors, a fork-owned table of the stages marked so
 * far. A stage is found by the ground a match plays (A11yGround) or by its
 * tile on stage select (A11yStage); each entry holds both, so one table
 * serves the match announcer and stage select. The STAGES.md document at
 * the repo root describes each marked stage to players and keeps in step
 * with the table.
 *
 * To mark a stage: measure its floor lines (the primer's "Sizes measured"),
 * agree the names, add its locations and an entry to kStages in
 * marked_locations.cpp, a section to STAGES.md, and a line to
 * ACCESSIBILITY.md's list. */
#pragma once
#include "ground_kinds.h"
#include "stage_kinds.h"
#include <span>
#include <string_view>

namespace a11y {

/* A named part of a stage: its name as said ("top") and the ids of its
 * floor lines (A11yMatchHudPlayer.floor). */
struct MarkedLocation {
    std::string_view name;
    std::span<const int> lines;
};

/* A marked stage: its ground, its tile, and its locations in the order
 * STAGES.md lists them. */
struct MarkedStage {
    A11yGround ground;
    A11yStage stage;
    std::span<const MarkedLocation> locations;

    /* The index in locations of the one whose floors hold line, or -1 for
     * an unmarked floor (or none). */
    int location_of(int line) const;
};

/* The stage a match plays, or nullptr for an unmarked one. */
const MarkedStage* marked_stage(A11yGround ground);
/* The stage of a stage select tile, or nullptr for an unmarked one. */
const MarkedStage* marked_stage(A11yStage stage);

/* Whether the stage's marks name the floors standing now: false while
 * Pokémon Stadium is transformed, from the moment its neutral layout, the
 * one marked, starts to sink until it has fully risen again, by its form
 * and phase (A11yMatchHud.stadium_form and stadium_phase); true on every
 * other stage. */
bool marks_stand(A11yGround ground, int stadium_form, int stadium_phase);

/* Every marked stage, in the order they were marked. */
std::span<const MarkedStage> marked_stages();

}  // namespace a11y
