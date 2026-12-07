/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "stadium_run_speech.hpp"
#include "css_names.hpp"
#include "sentences.hpp"
#include "time_words.hpp"

namespace a11y {

void StadiumRunSpeech::scene_entered() {
    m_done = false;
}

void StadiumRunSpeech::tick(const A11yStadiumRun& run) {
    if (run.mode == A11Y_STADIUM_NONE || m_done || !run.ended) {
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

std::string StadiumRunSpeech::result(const A11yStadiumRun& run) {
    bool timed = run.mode == A11Y_STADIUM_10_MAN || run.mode == A11Y_STADIUM_100_MAN;
    /* The frozen timer of a clear is its clear time, which the record panel
     * shows from then on; a failed run's panel row, and the other modes'
     * counters, are the KOs. */
    std::string text =
        timed && run.cleared ? record_time_words(run.clear_frames) : kos_words(run.kos);
    end_sentence(text);
    return text;
}

}  // namespace a11y
