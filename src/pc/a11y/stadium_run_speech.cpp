/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "stadium_run_speech.hpp"
#include "css_names.hpp"
#include "sentences.hpp"
#include "time_words.hpp"
#include <algorithm>
#include <optional>
#include <string_view>

namespace a11y {
namespace {

/* After the enemies left, which the HUD's counter shows with no word. */
constexpr std::string_view kLeft = "left";

/* The wireframes a mode sets you against, in the two modes that count them
 * down; none in the others, which count KOs up. */
std::optional<int> enemy_count(A11yStadiumMode mode) {
    switch (mode) {
    case A11Y_STADIUM_10_MAN:
        return 10;
    case A11Y_STADIUM_100_MAN:
        return 100;
    default:
        return std::nullopt;
    }
}

}  // namespace

void StadiumRunSpeech::scene_entered() {
    m_done = false;
    /* Every run starts at no KOs, a retry's too: a count left from the last
     * run, shown before the run's proc first writes it, is never said. */
    m_shown = 0;
    m_since = Clock::time_point{};
    m_said = 0;
}

void StadiumRunSpeech::tick(
    const A11yStadiumRun& run, const MatchAnnouncementValues& values, Clock::time_point now) {
    if (run.mode == A11Y_STADIUM_NONE || m_done) {
        return;
    }
    if (!run.ended) {
        count(run, values, now);
        return;
    }
    /* The end graphic comes up: its word is the announcer's, the number the
     * HUD froze on is ours. */
    m_done = true;
    m_speech.announce(result(run), Mode::interrupt);
    m_result_at = m_speech.announcements();
}

bool StadiumRunSpeech::result_last() const {
    return m_result_at.has_value() && *m_result_at == m_speech.announcements();
}

void StadiumRunSpeech::count(
    const A11yStadiumRun& run, const MatchAnnouncementValues& values, Clock::time_point now) {
    if (run.kos != m_shown) {
        m_shown = run.kos;
        m_since = now;
    }
    if (!values.on || !values.ko_counter) {
        /* Nothing owed: turned on again, only what changes after is said. */
        m_said = m_shown;
        return;
    }
    if (run.cleared) {
        /* The last KO of 10-Man or 100-Man, or 3-Minute's or 15-Minute's
         * time-up: the run is decided, perhaps a tick or two before its end
         * graphic, and the result will say the count. */
        return;
    }
    if (run.paused || m_shown == m_said || now - m_since < values.settle) {
        return;
    }
    m_said = m_shown;
    m_speech.announce(counter(run.mode, m_shown), Mode::interrupt);
}

std::string StadiumRunSpeech::counter(A11yStadiumMode mode, int kos) {
    /* As the HUD's counter (fn_80181E18): what is left in the two modes with
     * a set number of enemies, the KOs in the others. */
    if (std::optional<int> enemies = enemy_count(mode)) {
        return std::to_string(std::max(*enemies - kos, 0)) + " " + std::string(kLeft);
    }
    return kos_words(kos);
}

std::string StadiumRunSpeech::result(const A11yStadiumRun& run) {
    /* The frozen timer of a 10-Man or 100-Man clear is its clear time, which
     * the record panel shows from then on; a failed run's panel row, and the
     * other modes' counters, are the KOs. */
    bool clear_time = enemy_count(run.mode).has_value() && run.cleared;
    std::string text = clear_time ? record_time_words(run.clear_frames) : kos_words(run.kos);
    end_sentence(text);
    return text;
}

}  // namespace a11y
