/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "event_match_reader.hpp"
#include "css_names.hpp"
#include "sentences.hpp"
#include "time_words.hpp"
#include <optional>
#include <string_view>

namespace a11y {
namespace {

constexpr std::string_view kKeys =
    "Up and down to move, X to skip nine down, Y nine up, A to start.";
/* The panel's words where the event lets you choose. */
constexpr std::string_view kChoose = "Select character";
/* HIGH SCORE and the label beside the record: TIME for a timed event, KOs
 * for the others, which count KOs. */
constexpr std::string_view kTimeLabel = "High score, time";
constexpr std::string_view kScoreLabel = "High score, KOs";
/* The dashes the screen draws for an event not yet cleared. */
constexpr std::string_view kNoRecord = "none";

std::string where(const A11yMenuState& state) {
    return "[a11y] menu " + std::to_string(state.menu) + " event " +
           std::to_string(state.event.position);
}

}  // namespace

std::string event_record_words(bool timed, std::uint32_t record) {
    if (!timed) {
        /* Drawn with "%d" (mnEvent_8024D5B0). */
        return std::to_string(static_cast<std::int32_t>(record));
    }
    /* Frames, 60 a second, in time_words.hpp's form, but with no hours:
     * mnEvent_8024D5B0 draws the minutes' last two digits (mn_8022EA78),
     * which wrap at 60. */
    return time_two_digits(record / 60 / 60 % 60) + ":" + time_two_digits(record / 60 % 60) + "." +
           time_two_digits(time_hundredths(record));
}

std::string EventMatchReader::opening(const A11yMenuState& state) {
    m_position = state.event.position;
    std::string out = std::to_string(state.event.events) + " events";
    add_sentence(out, event(state));
    if (!m_keys_said) {
        m_keys_said = true;
        add_sentence(out, kKeys);
    }
    add_sentence(out, description(state));
    return out;
}

std::string EventMatchReader::frame(const A11yMenuState& state) {
    if (state.event.position == m_position) {
        return "";
    }
    m_position = state.event.position;
    std::string out = event(state);
    add_sentence(out, description(state));
    return out;
}

std::string EventMatchReader::event(const A11yMenuState& state) {
    const A11yEventMatch& event = state.event;
    /* The row's "Lv. %d" (mnEvent_8024D15C). */
    std::string out = "Lv. " + std::to_string(event.position + 1);
    if (event.name == nullptr) {
        m_text.log_once(where(state) + ": no name");
    } else {
        add_part(out, m_text.description(event.name, state, where(state) + " name"));
    }
    if (event.cleared) {
        add_part(out, "cleared");
    }
    if (event.fighter == A11Y_NO_CHARACTER) {
        add_sentence(out, kChoose);
    } else if (std::optional<std::string_view> name = character_name(event.fighter)) {
        add_sentence(out, *name);
    } else {
        m_text.log_once(where(state) + ": fighter " + std::to_string(event.fighter) +
                        " not in the character names table");
    }
    std::string record =
        std::string(event.timed ? kTimeLabel : kScoreLabel) + ": " +
        (event.cleared ? event_record_words(event.timed, event.record) : std::string(kNoRecord));
    add_sentence(out, record);
    return out;
}

std::string EventMatchReader::description(const A11yMenuState& state) {
    return m_text.description(state.event.description, state, where(state));
}

}  // namespace a11y
