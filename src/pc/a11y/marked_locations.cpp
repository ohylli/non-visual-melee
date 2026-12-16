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

/* In the order they were marked, as STAGES.md lists them. */
constexpr std::array kStages{
    MarkedStage{A11Y_Gr_Kind_Battle, A11Y_St_Kind_Battle, kBattlefield},
};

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

std::span<const MarkedStage> marked_stages() {
    return kStages;
}

}  // namespace a11y
