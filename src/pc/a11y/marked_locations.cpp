/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "marked_locations.hpp"
#include <algorithm>
#include <array>

namespace a11y {
namespace {

/* Battlefield: one main floor and three platforms, nothing moving. Line
 * ids as measured (primer, "Sizes measured", "Battlefield"). */
constexpr std::array kBattlefieldMain{0, 1, 5}; /* left end, middle, right end */
constexpr std::array kBattlefieldLeft{2};
constexpr std::array kBattlefieldRight{4};
constexpr std::array kBattlefieldTop{3};
constexpr std::array<MarkedLocation, 4> kBattlefield{{
    {"main", kBattlefieldMain},
    {"left", kBattlefieldLeft},
    {"right", kBattlefieldRight},
    {"top", kBattlefieldTop},
}};

/* Pokémon Stadium's neutral form: the main floor and two platforms. The
 * main floor's end pieces stay in every form, joined to the transformed
 * forms' floors, so the marks are silenced while it is transformed
 * (marks_stand). Line ids as measured (primer, "Sizes measured", "Pokémon
 * Stadium"). */
/* The left end pieces, the middle and the right end pieces. */
constexpr std::array kStadiumMain{51, 52, 34, 53, 54};
constexpr std::array kStadiumLeft{35};
constexpr std::array kStadiumRight{36};
constexpr std::array<MarkedLocation, 3> kStadium{{
    {"main", kStadiumMain},
    {"left", kStadiumLeft},
    {"right", kStadiumRight},
}};

/* Princess Peach's Castle: the castle's roof, its central tower in three
 * floors, and a lift over each side. The red switch's bridges (23 to 26)
 * continue the flat roofs outwards and are part of them; the other switch
 * blocks (the red brick blocks 21 and 22, the green block row 16 and 17,
 * the green platforms 19 and 20) stay unmarked, so a fighter on one keeps
 * their last location. Line ids as measured (primer, "Sizes measured",
 * "Princess Peach's Castle"). */
/* The ledge, the slope, the flat roof, and the red bridge's two lines. */
constexpr std::array kCastleLeft{3, 4, 5, 23, 24};
constexpr std::array kCastleLeftStep{6}; /* the tower's left shoulder */
constexpr std::array kCastleTower{7, 8, 9};
constexpr std::array kCastleRightStep{10};
constexpr std::array kCastleRight{11, 12, 13, 25, 26};
constexpr std::array kCastleLeftLift{14};
constexpr std::array kCastleRightLift{15};
constexpr std::array<MarkedLocation, 7> kCastle{{
    {"left", kCastleLeft},
    {"left step", kCastleLeftStep},
    {"tower", kCastleTower},
    {"right step", kCastleRightStep},
    {"right", kCastleRight},
    {"left lift", kCastleLeftLift},
    {"right lift", kCastleRightLift},
}};

/* Yoshi's Story: one main floor, three platforms, and Randall, the cloud
 * circling the stage, a platform line of its own that moves but keeps its
 * id. Line ids as measured (primer, "Sizes measured", "Yoshi's Story"). */
/* The left end sloping to its ledge, the flat middle, the right end. */
constexpr std::array kStoryMain{2, 3, 6};
constexpr std::array kStoryLeft{1};
constexpr std::array kStoryRight{5};
constexpr std::array kStoryTop{4};
constexpr std::array kStoryCloud{0};
constexpr std::array<MarkedLocation, 5> kStory{{
    {"main", kStoryMain},
    {"left", kStoryLeft},
    {"right", kStoryRight},
    {"top", kStoryTop},
    {"cloud", kStoryCloud},
}};

/* Fountain of Dreams: one main floor and three platforms. The side
 * platforms rise and sink on their own and now and then sink into the main
 * floor, where they stay switched on just under it, out of reach; their
 * lines keep their ids throughout. Line ids as measured (primer, "Sizes
 * measured", "Fountain of Dreams"). */
/* The left ledge piece, a short slope, the middle, a short slope, the right
 * ledge piece. */
constexpr std::array kFountainMain{3, 4, 5, 6, 7};
constexpr std::array kFountainLeft{0};
constexpr std::array kFountainRight{1};
constexpr std::array kFountainTop{2};
constexpr std::array<MarkedLocation, 4> kFountain{{
    {"main", kFountainMain},
    {"left", kFountainLeft},
    {"right", kFountainRight},
    {"top", kFountainTop},
}};

/* Jungle Japes: the hut's deck, a solid pier off each end of it across a
 * gap, and a platform on the hut's front. Each is one line, and nothing
 * moves. Line ids as measured (primer, "Sizes measured", "Jungle Japes"). */
constexpr std::array kJapesMain{0};
constexpr std::array kJapesLeft{1};
constexpr std::array kJapesRight{2};
constexpr std::array kJapesTop{3};
constexpr std::array<MarkedLocation, 4> kJapes{{
    {"main", kJapesMain},
    {"left", kJapesLeft},
    {"right", kJapesRight},
    {"top", kJapesTop},
}};

/* Hyrule Temple: every floor a fighter can stand on, fourteen in all, since
 * on a stage this large an unmarked floor would keep a name far away.
 * Nothing moves. Line ids as measured (primer, "Sizes measured", "Hyrule
 * Temple"). */
/* The island's ledge, flat, the raised floor under the gazebo, flat, and
 * the tower top beside it. */
constexpr std::array kTempleLeft{0, 1, 2, 3, 4, 5, 6};
constexpr std::array kTempleGazebo{26, 27, 28}; /* the gazebo's roof */
constexpr std::array kTempleBridge{41};
/* Stairs, landing, stairs, the long floor, a step, and the middle ledge. */
constexpr std::array kTempleMain{7, 8, 9, 10, 11, 12, 13};
constexpr std::array kTempleTop{25};
constexpr std::array kTempleValley{29, 30, 31};
constexpr std::array kTemplePillar{32};
/* The plank's foot, the plank, the ground past its drop, and the ledge. */
constexpr std::array kTempleRight{33, 34, 35, 36, 37};
constexpr std::array kTempleSlab{24};
constexpr std::array kTempleRightLower{23};
constexpr std::array kTempleRightUpper{22};
constexpr std::array kTempleShelf{21};
/* The terrace's ledge and floor, then the slope down to the right ledge. */
constexpr std::array kTempleCave{14, 15, 16, 17, 18, 19, 20};
constexpr std::array kTempleBottom{38, 39, 40};
constexpr std::array<MarkedLocation, 14> kTemple{{
    {"left", kTempleLeft},
    {"gazebo", kTempleGazebo},
    {"bridge", kTempleBridge},
    {"main", kTempleMain},
    {"top", kTempleTop},
    {"valley", kTempleValley},
    {"pillar", kTemplePillar},
    {"right", kTempleRight},
    {"slab", kTempleSlab},
    {"right lower", kTempleRightLower},
    {"right upper", kTempleRightUpper},
    {"shelf", kTempleShelf},
    {"cave", kTempleCave},
    {"bottom", kTempleBottom},
}};

/* In the order they were marked, as STAGES.md lists them. */
constexpr std::array kStages{
    MarkedStage{A11Y_Gr_Kind_Battle, A11Y_St_Kind_Battle, kBattlefield},
    MarkedStage{A11Y_Gr_Kind_PStadium, A11Y_St_Kind_PStadium, kStadium},
    MarkedStage{A11Y_Gr_Kind_Castle, A11Y_St_Kind_Castle, kCastle},
    MarkedStage{A11Y_Gr_Kind_Story, A11Y_St_Kind_Story, kStory},
    MarkedStage{A11Y_Gr_Kind_Izumi, A11Y_St_Kind_Izumi, kFountain},
    MarkedStage{A11Y_Gr_Kind_Garden, A11Y_St_Kind_Garden, kJapes},
    MarkedStage{A11Y_Gr_Kind_Shrine, A11Y_St_Kind_Shrine, kTemple},
};

/* Pokémon Stadium's form (A11yMatchHud.stadium_form) and phases
 * (stadium_phase), two different numberings (primer, "Stages that move"). */
constexpr int kFormNeutral = 5;
constexpr int kPhaseWaiting = 0;
constexpr int kPhaseSinking = 4; /* the old layout sinking */
constexpr int kPhaseRising = 5;  /* the new one rising */
constexpr int kPhaseTidying = 6;

}  // namespace

int MarkedStage::location_of(int line) const {
    if (line < 0) {
        return -1;
    }
    for (std::size_t i = 0; i < locations.size(); i++) {
        if (std::ranges::find(locations[i].lines, line) != locations[i].lines.end()) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

const MarkedStage* marked_stage(A11yGround ground) {
    const auto found = std::ranges::find(kStages, ground, &MarkedStage::ground);
    return found == kStages.end() || ground == A11Y_NO_GROUND ? nullptr : &*found;
}

const MarkedStage* marked_stage(A11yStage stage) {
    const auto found = std::ranges::find(kStages, stage, &MarkedStage::stage);
    return found == kStages.end() || stage == A11Y_NO_STAGE ? nullptr : &*found;
}

bool marks_stand(A11yGround ground, int stadium_form, int stadium_phase) {
    if (ground != A11Y_Gr_Kind_PStadium || stadium_form < 0) {
        return true;
    }
    /* Measured live: the neutral platforms start sinking as the phase
     * becomes 4, the main floor's middle in 5, and the return's neutral
     * layout is whole again at 6. Before 4, while the next form loads and
     * the big screen previews it, the old layout stands, which is neutral
     * when the coming form is not; from 6 on the new form stands. */
    switch (stadium_phase) {
    case kPhaseSinking:
    case kPhaseRising:
        return false;
    case kPhaseWaiting:
    case kPhaseTidying:
        return stadium_form == kFormNeutral;
    default:
        return stadium_form != kFormNeutral;
    }
}

std::span<const MarkedStage> marked_stages() {
    return kStages;
}

}  // namespace a11y
