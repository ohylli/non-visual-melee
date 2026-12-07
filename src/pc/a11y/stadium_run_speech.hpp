/* SPDX-License-Identifier: GPL-3.0-or-later */
/* A Stadium run's match (.scratch/multi-man-melee/spec.md, "The run's
 * result"; primer docs/a11y/gameplay-state.md, "Multi-Man Melee"), read once
 * a tick from a snapshot (A11yStadiumRun) and touching no game state itself:
 * today the six Multi-Man modes; Target Test can join with a mode and a
 * result of its own.
 *
 * The run's result is said once per run, on the tick the match ends with
 * its end graphic, on the screen reader, interrupting: the number the frozen
 * HUD shows, in the record panel's form. A 10-Man or 100-Man clear says its
 * clear time ("00:41.23."), every other end the KOs ("3 KOs."). The end
 * graphic's word ("Complete!", "Failure", "Game!") and "New record" are left
 * to the announcer. A retry from the pause ends the match with no end
 * graphic and says nothing. Said whatever the switches say, like the
 * Home-Run Contest's result. Game thread only. */
#pragma once
#include "game_access.h"
#include "speech.hpp"
#include <cstdint>
#include <optional>
#include <string>

namespace a11y {

class StadiumRunSpeech {
public:
    /* speech must outlive this. */
    explicit StadiumRunSpeech(Speech& speech) : m_speech(speech) {}

    /* A scene was entered: each run is a scene of its own, a retry's
     * included, and starts afresh. */
    void scene_entered();

    /* The run after a tick. */
    void tick(const A11yStadiumRun& run);

    /* The run's result is still the last thing said: nothing has been
     * announced since, on this scene or the one before. Character select's
     * opening, coming back after the run, then waits behind it. */
    bool result_last() const;

    /* The result's words for a run that has ended. */
    static std::string result(const A11yStadiumRun& run);

private:
    Speech& m_speech;
    /* The result has been said: nothing more this run. */
    bool m_done = false;
    /* Speech's count of announcements just after the last result, kept
     * across scenes; none before the first. */
    std::optional<std::uint64_t> m_result_at;
};

}  // namespace a11y
