/* SPDX-License-Identifier: GPL-3.0-or-later */
/* A Multi-Man Melee run's result and KO counter against hand-written
 * snapshots of the run, over a fake screen reader bridge. Links stadium_run_speech.cpp and
 * speech.cpp only, so this file supplies the pc_log_line that main.c
 * normally provides. */
#include "speech.hpp"
#include "stadium_run_speech.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace {

struct Output {
    std::string text;
    bool interrupt;

    bool operator==(const Output&) const = default;
};

using Outputs = std::vector<Output>;

class FakeBridge final : public a11y::ScreenReaderBridge {
public:
    explicit FakeBridge(Outputs& outputs) : m_outputs(outputs) {}

    std::string init() override { return "Fake"; }
    void shutdown() override {}
    std::string output(std::string_view utf8, bool interrupt) override {
        m_outputs.push_back(Output{std::string(utf8), interrupt});
        return "";
    }

private:
    Outputs& m_outputs;
};

using namespace std::chrono_literals;

/* One tick of the game, a 60th of a second. */
constexpr auto kTick = std::chrono::microseconds(16667);

struct Fixture {
    Outputs outputs;
    a11y::Speech speech{a11y::Config{true, false}, std::make_unique<FakeBridge>(outputs)};
    a11y::StadiumRunSpeech run{speech};
    /* A run's match as it starts: no KOs, the clock at its first frame. */
    A11yStadiumRun state{};
    /* The match announcements' values, the defaults unless a test sets
     * them. */
    a11y::MatchAnnouncementValues values{};
    a11y::Clock::time_point now{};

    explicit Fixture(A11yStadiumMode mode = A11Y_STADIUM_10_MAN) {
        speech.init();
        state.mode = mode;
        run.scene_entered();
    }

    /* Runs n ticks of the run as it stands, the clock counting in 10-Man
     * and 100-Man until the end, and returns what they said, clearing it. */
    Outputs ticks(int n = 1) {
        for (int i = 0; i < n; i++) {
            if (!state.ended &&
                (state.mode == A11Y_STADIUM_10_MAN || state.mode == A11Y_STADIUM_100_MAN))
            {
                state.clear_frames++;
            }
            run.tick(state, values, now);
            now += kTick;
        }
        Outputs said = std::move(outputs);
        outputs.clear();
        return said;
    }

    /* Runs ticks for the given time. */
    Outputs ticks_for(a11y::Clock::duration time) {
        return ticks(static_cast<int>(time / kTick) + 1);
    }

    /* The match ends with its end graphic and its freeze. */
    Outputs end() {
        state.ended = true;
        state.paused = true;
        return ticks();
    }
};

Outputs interrupt(const std::string& text) {
    return {{text, true}};
}

/* A 10-Man clear says the clear time, as the frozen timer shows it, once. */
void a_clear_says_its_time() {
    Fixture f;
    f.ticks(600);
    f.state.kos = 10;
    f.state.cleared = true;
    /* 12 seconds and 33 frames: 55 hundredths. */
    f.state.clear_frames = 12 * 60 + 33;
    assert((f.end() == interrupt("00:12.55.")));
    assert(f.ticks(180).empty());
}

/* 100-Man's clear over an hour is said with its hours, as the timer and the
 * record panel draw it. */
void a_long_clear_says_its_hours() {
    Fixture f(A11Y_STADIUM_100_MAN);
    f.state.kos = 100;
    f.state.cleared = true;
    f.state.clear_frames = ((1 * 60 + 2) * 60 + 3) * 60;
    assert((f.end() == interrupt("1:02:03.00.")));
}

/* A 10-Man run that fails says the KOs, the record panel's form whatever
 * the number. */
void a_failure_says_its_kos() {
    Fixture f;
    f.ticks(60);
    f.state.kos = 3;
    assert((f.end() == interrupt("3 KOs.")));
    assert(f.ticks(180).empty());

    Fixture g(A11Y_STADIUM_100_MAN);
    g.state.kos = 1;
    assert((g.end() == interrupt("1 KOs.")));

    Fixture h;
    assert((h.end() == interrupt("0 KOs.")));
}

/* Each of the four KO modes says the KOs, cleared or not: 3-Minute and
 * 15-Minute survived, or any of them knocked out. */
void each_ko_mode_says_its_kos() {
    for (A11yStadiumMode mode :
        {A11Y_STADIUM_3_MINUTE, A11Y_STADIUM_15_MINUTE, A11Y_STADIUM_ENDLESS, A11Y_STADIUM_CRUEL})
    {
        Fixture f(mode);
        f.ticks(60);
        f.state.kos = 12;
        assert((f.end() == interrupt("12 KOs.")));
        assert(f.ticks(60).empty());

        Fixture g(mode);
        g.state.kos = 27;
        g.state.cleared = true;
        assert((g.end() == interrupt("27 KOs.")));
    }
}

/* The result's words alone. */
void the_result_words() {
    A11yStadiumRun state{};
    state.mode = A11Y_STADIUM_10_MAN;
    state.kos = 7;
    assert(a11y::StadiumRunSpeech::result(state) == "7 KOs.");
    state.kos = 10;
    state.cleared = true;
    state.clear_frames = 41 * 60 + 14;
    assert(a11y::StadiumRunSpeech::result(state) == "00:41.23.");
    /* Cleared in a KO mode: still the KOs, which a time is not kept for. */
    state.mode = A11Y_STADIUM_3_MINUTE;
    assert(a11y::StadiumRunSpeech::result(state) == "10 KOs.");
}

/* No result before the end: paused, unpaused, KOs counting, only the
 * counter speaks. */
void nothing_before_the_end() {
    Fixture f;
    assert(f.ticks(120).empty());
    f.state.kos = 4;
    f.state.paused = true;
    assert(f.ticks(60).empty());
    f.state.paused = false;
    assert((f.ticks(60) == interrupt("6 left")));
}

/* A retry from the pause leaves the match with no end graphic and starts a
 * new scene: nothing is said for the run left, and the new run's end is said
 * as any other. */
void a_retry_says_nothing() {
    Fixture f;
    f.state.kos = 2;
    f.state.paused = true;
    assert(f.ticks(30).empty());
    f.run.scene_entered();
    f.state = A11yStadiumRun{};
    f.state.mode = A11Y_STADIUM_10_MAN;
    assert(f.ticks(300).empty());
    f.state.kos = 5;
    assert((f.end() == interrupt("5 KOs.")));
}

/* Said once a run, however long the end stays up; the next run, a scene of
 * its own, says its own. */
void said_once_a_run() {
    Fixture f(A11Y_STADIUM_ENDLESS);
    f.state.kos = 8;
    assert(f.end().size() == 1);
    assert(f.ticks(300).empty());
    /* The match's last ticks before character select: still ended. */
    f.state.kos = 9;
    assert(f.ticks(10).empty());
    f.run.scene_entered();
    f.state = A11yStadiumRun{};
    f.state.mode = A11Y_STADIUM_ENDLESS;
    f.ticks(60);
    f.state.kos = 1;
    assert((f.end() == interrupt("1 KOs.")));
}

/* Outside the six modes' matches the snapshot says none: nothing, though the
 * run's state may hold the last run's end. */
void nothing_outside_the_modes() {
    Fixture f(A11Y_STADIUM_NONE);
    f.state.kos = 10;
    f.state.cleared = true;
    f.state.clear_frames = 900;
    f.state.ended = true;
    assert(f.ticks(120).empty());
    assert(!f.run.result_last());
}

/* The result is the last thing said until anything else is, across the
 * scene change to character select: its opening then waits behind it. */
void the_result_stays_last_until_anything_else() {
    Fixture f;
    assert(!f.run.result_last());
    f.state.kos = 3;
    f.end();
    assert(f.run.result_last());
    f.ticks(180);
    f.run.scene_entered();
    assert(f.run.result_last());
    f.speech.announce("Something else.", a11y::Mode::interrupt);
    assert(!f.run.result_last());

    /* Something said after the result and before the scene change. */
    Fixture g;
    g.end();
    g.speech.announce("Something else.", a11y::Mode::queue);
    g.run.scene_entered();
    assert(!g.run.result_last());

    /* A retry: no result, so nothing to wait behind. */
    Fixture h;
    h.ticks(60);
    h.run.scene_entered();
    assert(!h.run.result_last());
}

/* 10-Man counts down: each KO, once it has held still for the settle time,
 * says the enemies left, interrupting. Nothing at the start. */
void the_counter_counts_down() {
    Fixture f;
    assert(f.ticks(120).empty());
    f.state.kos = 1;
    /* Still settling. */
    assert(f.ticks_for(f.values.settle / 2).empty());
    assert((f.ticks_for(f.values.settle) == interrupt("9 left")));
    assert(f.ticks(120).empty());
    f.state.kos = 2;
    assert((f.ticks_for(f.values.settle * 2) == interrupt("8 left")));

    Fixture g(A11Y_STADIUM_100_MAN);
    g.state.kos = 1;
    assert((g.ticks_for(g.values.settle * 2) == interrupt("99 left")));
    g.state.kos = 64;
    assert((g.ticks_for(g.values.settle * 2) == interrupt("36 left")));
}

/* The four other modes count up, in the record panel's form. */
void the_counter_counts_up() {
    for (A11yStadiumMode mode :
        {A11Y_STADIUM_3_MINUTE, A11Y_STADIUM_15_MINUTE, A11Y_STADIUM_ENDLESS, A11Y_STADIUM_CRUEL})
    {
        Fixture f(mode);
        f.state.kos = 1;
        assert((f.ticks_for(f.values.settle * 2) == interrupt("1 KOs")));
        f.state.kos = 12;
        assert((f.ticks_for(f.values.settle * 2) == interrupt("12 KOs")));
    }
}

/* The counter's words alone. */
void the_counter_words() {
    assert(a11y::StadiumRunSpeech::counter(A11Y_STADIUM_10_MAN, 0) == "10 left");
    assert(a11y::StadiumRunSpeech::counter(A11Y_STADIUM_10_MAN, 10) == "0 left");
    assert(a11y::StadiumRunSpeech::counter(A11Y_STADIUM_100_MAN, 3) == "97 left");
    assert(a11y::StadiumRunSpeech::counter(A11Y_STADIUM_ENDLESS, 0) == "0 KOs");
    assert(a11y::StadiumRunSpeech::counter(A11Y_STADIUM_CRUEL, 2) == "2 KOs");
}

/* A quick run of KOs, each before the last has settled, is said once, at
 * the count it settles on. */
void a_quick_run_is_said_settled() {
    Fixture f;
    for (int kos = 1; kos <= 4; kos++) {
        f.state.kos = kos;
        assert(f.ticks_for(f.values.settle / 2).empty());
    }
    assert((f.ticks_for(f.values.settle) == interrupt("6 left")));
    assert(f.ticks(120).empty());
}

/* Paused, a settled change waits; it is said once the match goes on. */
void silent_while_paused() {
    Fixture f;
    f.state.kos = 3;
    f.state.paused = true;
    assert(f.ticks_for(f.values.settle * 3).empty());
    f.state.paused = false;
    assert((f.ticks() == interrupt("7 left")));
    /* A pause with nothing owed says nothing on either side. */
    f.state.paused = true;
    assert(f.ticks(60).empty());
    f.state.paused = false;
    assert(f.ticks(60).empty());
}

/* The last KO ends the run: the count still settling is dropped, and the
 * result alone says it, then nothing more. Cleared is set on the last KO's
 * tick, before the end graphic may show. */
void the_end_drops_the_counter() {
    Fixture f;
    f.state.kos = 9;
    assert((f.ticks_for(f.values.settle * 2) == interrupt("1 left")));
    /* The KO and the end on the same tick. */
    f.state.kos = 10;
    f.state.cleared = true;
    f.state.clear_frames = 900;
    const Outputs said = f.end();
    assert(said.size() == 1 && said[0].text == "00:15.00.");
    assert(f.ticks_for(f.values.settle * 3).empty());

    /* The KO a few ticks before the end graphic: cleared already. */
    Fixture g;
    g.state.kos = 10;
    g.state.cleared = true;
    assert(g.ticks(5).empty());
    const Outputs ended = g.end();
    assert(ended.size() == 1 && ended[0].text.find("left") == std::string::npos);
    assert(g.ticks_for(g.values.settle * 3).empty());

    /* A knockout: the end comes with the last KOs still settling. */
    Fixture h(A11Y_STADIUM_ENDLESS);
    h.state.kos = 5;
    assert(h.ticks(3).empty());
    assert((h.end() == interrupt("5 KOs.")));
    assert(h.ticks_for(h.values.settle * 3).empty());
}

/* The KO counter switch off: nothing said, and each count taken as said,
 * so turned on again only a later change is said. */
void the_switch_off() {
    Fixture f;
    f.values.ko_counter = false;
    f.state.kos = 2;
    assert(f.ticks_for(f.values.settle * 2).empty());
    f.values.ko_counter = true;
    assert(f.ticks_for(f.values.settle * 2).empty());
    f.state.kos = 3;
    assert((f.ticks_for(f.values.settle * 2) == interrupt("7 left")));
    /* Off while a count settles: dropped. */
    f.state.kos = 4;
    f.ticks(2);
    f.values.ko_counter = false;
    assert(f.ticks_for(f.values.settle * 2).empty());
    /* The result is said whatever the switch. */
    assert((f.end() == interrupt("4 KOs.")));
}

/* The Match announcements master switch off silences the counter too. */
void the_master_switch_off() {
    Fixture f(A11Y_STADIUM_ENDLESS);
    f.values.on = false;
    f.state.kos = 2;
    assert(f.ticks_for(f.values.settle * 2).empty());
    f.values.on = true;
    assert(f.ticks_for(f.values.settle * 2).empty());
    f.state.kos = 3;
    assert((f.ticks_for(f.values.settle * 2) == interrupt("3 KOs")));
}

/* Each run starts afresh from no KOs: a retry says only its own changes, and
 * a stale count left from the last run, shown for a tick before the run's
 * proc writes it, says nothing. */
void each_run_starts_afresh() {
    Fixture f;
    f.state.kos = 6;
    assert((f.ticks_for(f.values.settle * 2) == interrupt("4 left")));
    f.run.scene_entered();
    f.state = A11yStadiumRun{};
    f.state.mode = A11Y_STADIUM_10_MAN;
    f.state.kos = 6;
    assert(f.ticks().empty());
    f.state.kos = 0;
    assert(f.ticks_for(f.values.settle * 2).empty());
    f.state.kos = 1;
    assert((f.ticks_for(f.values.settle * 2) == interrupt("9 left")));
}

}  // namespace

extern "C" void pc_log_line(const char* fmt, ...) {
    (void)fmt;
}

int main() {
    a_clear_says_its_time();
    a_long_clear_says_its_hours();
    a_failure_says_its_kos();
    each_ko_mode_says_its_kos();
    the_result_words();
    nothing_before_the_end();
    a_retry_says_nothing();
    said_once_a_run();
    nothing_outside_the_modes();
    the_result_stays_last_until_anything_else();
    the_counter_counts_down();
    the_counter_counts_up();
    the_counter_words();
    a_quick_run_is_said_settled();
    silent_while_paused();
    the_end_drops_the_counter();
    the_switch_off();
    the_master_switch_off();
    each_run_starts_afresh();
    std::cout << "stadium_run_speech: all tests passed\n";
    return 0;
}
