/* SPDX-License-Identifier: GPL-3.0-or-later */
/* A Stadium run's match (.scratch/multi-man-melee/spec.md, "The run's
 * result" and "The KO counter"; primer docs/a11y/gameplay-state.md,
 * "Multi-Man Melee"), read once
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
 * Home-Run Contest's result.
 *
 * The KO counter says what the HUD's counter shows as the run goes on, on
 * the screen reader, each line interrupting the one before: the enemies
 * left in 10-Man and 100-Man ("9 left"), the KOs in the others ("12 KOs").
 * A count is said once it has held still for the match announcements'
 * settle time, whenever it differs from the last said, so a quick run of
 * KOs says only where it settles. Each run starts from no KOs, taken as
 * said. Paused, a settled count waits for the match to go on. Once the run
 * is decided (cleared, or the end graphic up) a count still settling is
 * dropped and nothing more is said: the result says the last count. Off
 * (the KO counter switch or Match announcements), every count is taken as
 * said, so turned on again only a later change is said. Game thread only. */
#pragma once
#include "game_access.h"
#include "match_announcer.hpp"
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

    /* The run after a tick, with the match announcements' values in force
     * and the time it was read. */
    void tick(
        const A11yStadiumRun& run, const MatchAnnouncementValues& values, Clock::time_point now);

    /* The run's result is still the last thing said: nothing has been
     * announced since, on this scene or the one before. Character select's
     * opening, coming back after the run, then waits behind it. */
    bool result_last() const;

    /* The result's words for a run that has ended. */
    static std::string result(const A11yStadiumRun& run);

    /* The KO counter's words for the mode at a count of KOs. */
    static std::string counter(A11yStadiumMode mode, int kos);

private:
    /* Says the KO counter once its count has settled, if it is to be. */
    void count(
        const A11yStadiumRun& run, const MatchAnnouncementValues& values, Clock::time_point now);

    Speech& m_speech;
    /* The result has been said: nothing more this run. */
    bool m_done = false;
    /* The KOs the snapshot showed last tick, and since when; the KOs last
     * said, or taken as said. */
    int m_shown = 0;
    Clock::time_point m_since{};
    int m_said = 0;
    /* Speech's count of announcements just after the last result, kept
     * across scenes; none before the first. */
    std::optional<std::uint64_t> m_result_at;
};

}  // namespace a11y
