/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Event Match (mnevent.c): a list of events, nine rows at a time, each "Lv."
 * and the event's name, a mark on the cleared ones. Up and Down move, the
 * list scrolling at its top and bottom row and stopping silently at its
 * ends; X and Y move the shown rows nine further down or up, the cursor
 * keeping its row among them; A starts the event and B goes back. Under the
 * list the hovered event's record, by HIGH SCORE, and its description, and
 * beside them the fighter it gives you or "SELECT CHARACTER". The opening
 * says how many events the list holds, then the hovered event as a move
 * does, with the keys on the run's first opening before its description; a
 * move says the event reached: its row, the fighter, the record and the
 * description. */
#pragma once
#include "leaf_reader.hpp"
#include <cstdint>
#include <string>

namespace a11y {

/* A record as the screen draws it, a count of KOs as its number, or a time
 * "MM:SS hh" (minutes, seconds, hundredths) said "MM:SS.hh". */
std::string event_record_words(bool timed, std::uint32_t record);

class EventMatchReader final : public LeafReader {
public:
    /* text must outlive this. */
    explicit EventMatchReader(MenuText& text) : m_text(text) {}

    std::string opening(const A11yMenuState& state) override;
    std::string frame(const A11yMenuState& state) override;

private:
    /* The hovered event's row, fighter and record: "Lv. 4, Dino-wrangling,
     * cleared. Select character. High score, time: 01:23.45". */
    std::string event(const A11yMenuState& state);
    std::string description(const A11yMenuState& state);

    MenuText& m_text;
    int m_position = -1;
    bool m_keys_said = false;
};

}  // namespace a11y
