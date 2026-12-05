/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Positional sound effects against hand-written snapshots on Final
 * Destination's frame and a fake engine: the fighter tracks of every block,
 * slot and sub fighter, and the tracks of other sounds; the engine's pan at
 * the centre and both sides; the level within the near distance, at the far
 * distance and beyond, between them, and with a far level of zero; the pan
 * from you and across the stage. The driver: a fighter's sound placed as it
 * starts, your own centred at its own volume, other sounds and every sound
 * while off or outside a match left alone, a followed voice panned again as
 * its fighter moves and let go at the next tick once it has ended, with no
 * setter called, a long sound outliving many short ones past the cap, and
 * everything forgotten at a scene. A sound on no fighter's track placed when the fighter hook
 * names it just before, for that start alone and within the tick. A hit's sound placed
 * by the track its caller asked for, once and within the tick. The pan a
 * sound's own script sets, taken as an offset from a placed voice's place, and a
 * later layer's start after the fighter has moved, for a placed voice and
 * one never placed. A followed voice's volume following its fighter's
 * distance, the game's own fades on it kept and scaled, and the fork's own
 * volume calls passing the engine's hook unscaled. While you are out, every
 * sound placed across the stage at its own volume, relative to you or not,
 * and the followed voices moving there and back. Supplies its own
 * pc_log_line. */
#include "sfx_position.hpp"
#include "position_cue.hpp"
#include "sfx_script_pan.hpp"
#include "test_match_snapshot.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <iostream>
#include <map>

extern "C" void pc_log_line(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    std::vprintf(fmt, args);
    va_end(args);
    std::printf("\n");
}

namespace {

using a11y::SfxMapping;
using a11y::SfxPlace;
using a11y::SfxPositions;
using a11y::SfxSource;
using match_test::fighter;
using match_test::final_destination;

bool near(float a, float b, float tolerance = 1e-3f) {
    return std::fabs(a - b) <= tolerance;
}

void test_tracks() {
    using a11y::sfx_track_source;
    assert((sfx_track_source(0x1E) == SfxSource{0, 0}));
    assert((sfx_track_source(0x1F) == SfxSource{0, 1}));
    assert((sfx_track_source(0x20) == SfxSource{1, 0}));
    assert((sfx_track_source(0x29) == SfxSource{5, 1}));
    assert((sfx_track_source(0x2A) == SfxSource{0, 0}));
    assert((sfx_track_source(0x5A + 7) == SfxSource{3, 1}));
    assert((sfx_track_source(0x72) == SfxSource{0, 0}));
    assert((sfx_track_source(0x7D) == SfxSource{5, 1}));
    /* The stage's, the game's own and the gap in the blocks. */
    assert(!sfx_track_source(0).has_value());
    assert(!sfx_track_source(0x19).has_value());
    assert(!sfx_track_source(0x1A).has_value());
    assert(!sfx_track_source(0x1D).has_value());
    assert(!sfx_track_source(0x66).has_value());
    assert(!sfx_track_source(0x71).has_value());
    assert((sfx_track_source(0x7E) == SfxSource{0, 0}));
    assert((sfx_track_source(0x89) == SfxSource{5, 1}));
    assert(!sfx_track_source(0x8A).has_value());
}

void test_engine_pan() {
    using a11y::sfx_engine_pan;
    assert(sfx_engine_pan(0.0f) == 0x80);
    assert(sfx_engine_pan(-1.0f) == 0);
    assert(sfx_engine_pan(1.0f) == 0xFF);
    assert(sfx_engine_pan(-5.0f) == 0);
    assert(sfx_engine_pan(5.0f) == 0xFF);
    assert(sfx_engine_pan(-0.5f) == 64);
    assert(sfx_engine_pan(0.5f) > 0x80 && sfx_engine_pan(0.5f) < 0xFF);
}

void test_distance_gain() {
    using a11y::sfx_distance_gain;
    SfxMapping m;
    m.near_distance = 10.0f;
    m.far_distance = 110.0f;
    m.far_level = 0.25f;
    assert(near(sfx_distance_gain(0.0f, m), 1.0f));
    assert(near(sfx_distance_gain(10.0f, m), 1.0f));
    assert(near(sfx_distance_gain(110.0f, m), 0.25f));
    assert(near(sfx_distance_gain(500.0f, m), 0.25f));
    /* Midway in decibels: the square root of the far level. */
    assert(near(sfx_distance_gain(60.0f, m), 0.5f));
    m.far_level = 0.0f;
    assert(near(sfx_distance_gain(60.0f, m), 0.5f));
    assert(near(sfx_distance_gain(200.0f, m), 0.0f));
    m.far_level = 1.0f;
    assert(near(sfx_distance_gain(200.0f, m), 1.0f));
}

void test_place() {
    const A11yStageFrame stage = final_destination();
    SfxMapping m;
    /* Its side distance starts where the opponent's position cue's does. */
    assert(m.side_distance == a11y::RelativeMapping{}.side_distance);
    m.side_distance = 100.0f;
    /* From you: beside you centred, at the side distance fully over. */
    assert(a11y::sfx_place(stage, 20.0f, 0.0f, 20.0f, 0.0f, m).pan == 0x80);
    assert(a11y::sfx_place(stage, 20.0f, 0.0f, 120.0f, 0.0f, m).pan == 0xFF);
    assert(a11y::sfx_place(stage, 20.0f, 0.0f, -30.0f, 0.0f, m).pan == 64);
    assert(a11y::sfx_place(stage, 20.0f, 0.0f, -300.0f, 0.0f, m).pan == 0);
    /* Straight above is centred but further, so quieter. */
    const SfxPlace above = a11y::sfx_place(stage, 0.0f, 0.0f, 0.0f, 100.0f, m);
    assert(above.pan == 0x80 && above.gain < 1.0f);
    /* On the stage: the stage's centre is centred wherever you are. */
    m.relative = false;
    assert(a11y::sfx_place(stage, 120.0f, 0.0f, 0.0f, 0.0f, m).pan == 0x80);
    assert(a11y::sfx_place(stage, 0.0f, 0.0f, 170.0f, 0.0f, m).pan == 0xFF);
}

/* You in slot 0 at the centre, the opponent in slot 1 at x. */
struct Scene {
    A11yMatchState match{};
    A11ySfxSources sources{};

    explicit Scene(float opponent_x) {
        match.running = true;
        match.stage = final_destination();
        match.you = fighter(0, 0.0f, 0.0f);
        sources.fighters[0][0] = A11ySfxFighter{true, 0.0f, 0.0f};
        move(opponent_x);
    }
    void move(float x) { sources.fighters[1][0] = A11ySfxFighter{true, x, 0.0f}; }
};

/* A fake engine: each voice's pan and volume, the place remembered for
 * its script, the voices that have ended, and how many times a pan or a
 * volume was set. As the real one does (HSD_AudioSFXSetVolumeEx), a volume
 * set passes the fork's hook, SfxPositions::game_volume, once hooked. */
struct Engine {
    std::map<int, std::uint8_t> pans;
    std::map<int, std::uint8_t> volumes;
    std::map<int, std::uint8_t> remembered;
    std::map<int, bool> ended;
    SfxPositions* hooked = nullptr;
    int sets = 0;
    int volume_sets = 0;

    SfxPositions::Engine calls() {
        return SfxPositions::Engine{
            [this](int voice, std::uint8_t pan) {
                sets++;
                if (ended[voice]) {
                    return false;
                }
                pans[voice] = pan;
                return true;
            },
            [this](int voice, std::uint8_t volume) { return set_volume(voice, volume); },
            [this](int voice, std::uint8_t pan) { remembered[voice] = pan; },
            [this](int voice) { return !ended[voice]; },
        };
    }

    /* Whoever sets it, the game or the fork. */
    bool set_volume(int voice, std::uint8_t volume) {
        volume_sets++;
        if (ended[voice]) {
            return false;
        }
        volumes[voice] = static_cast<std::uint8_t>(
            hooked != nullptr ? hooked->game_volume(voice, volume) : volume);
        return true;
    }
};

void test_driver() {
    Engine engine;
    SfxPositions sfx(engine.calls());
    SfxMapping m;
    Scene scene(100.0f);

    /* Before any tick nothing is placed. */
    std::uint8_t volume = 200;
    std::uint8_t pan = 0x80;
    sfx.started(1, 0x20, &volume, &pan);
    assert(volume == 200 && pan == 0x80 && sfx.followed() == 0);

    sfx.tick(true, scene.match, scene.sources, m);
    /* The opponent's sound: to the right, quieter than at hand. */
    sfx.started(1, 0x20, &volume, &pan);
    assert(pan > 0xC0);
    assert(volume < 200 && volume > 0);
    assert(sfx.followed() == 1);
    /* Your own: centred at its own volume. */
    volume = 200;
    pan = 0x40;
    sfx.started(2, 0x2A, &volume, &pan);
    assert(volume == 200 && pan == 0x80);
    /* The stage's: left alone, not followed. */
    volume = 200;
    pan = 0x40;
    sfx.started(3, 0x19, &volume, &pan);
    assert(volume == 200 && pan == 0x40);
    assert(sfx.followed() == 2);
    /* No fighter in slot 4: left alone. */
    sfx.started(4, 0x1E + 8, &volume, &pan);
    assert(volume == 200 && pan == 0x40);

    /* Each placed voice's place is remembered for its script. */
    assert(engine.remembered[1] > 0xC0);
    assert(engine.remembered[2] == 0x80);
    assert(engine.remembered.count(3) == 0);

    /* The opponent crosses to your left: their voice follows, and its
     * remembered place with it. */
    scene.move(-100.0f);
    sfx.tick(true, scene.match, scene.sources, m);
    assert(engine.pans[1] < 0x40);
    assert(engine.remembered[1] < 0x40);
    /* Your own, unmoved from the middle, is not set again. */
    assert(engine.pans.count(2) == 0);

    /* The opponent's voice ends: let go at the next tick by the engine's
     * check, though their place has not moved and no pan is set. */
    engine.ended[1] = true;
    const int sets = engine.sets;
    sfx.tick(true, scene.match, scene.sources, m);
    assert(sfx.followed() == 1);
    assert(engine.sets == sets);

    /* One that ends as its fighter moves: let go before it is set. */
    volume = 200;
    sfx.started(8, 0x20, &volume, &pan);
    assert(sfx.followed() == 2);
    engine.ended[8] = true;
    scene.move(100.0f);
    sfx.tick(true, scene.match, scene.sources, m);
    assert(sfx.followed() == 1);
    assert(engine.sets == sets);

    /* Off: forgotten, and a start is the game's own. */
    sfx.tick(false, scene.match, scene.sources, m);
    assert(sfx.followed() == 0);
    volume = 200;
    pan = 0x80;
    sfx.started(5, 0x20, &volume, &pan);
    assert(volume == 200 && pan == 0x80);

    /* Outside a match likewise. */
    scene.match.running = false;
    sfx.tick(true, scene.match, scene.sources, m);
    sfx.started(6, 0x20, &volume, &pan);
    assert(volume == 200 && pan == 0x80);

    /* A scene forgets what the last tick placed. */
    scene.match.running = true;
    sfx.tick(true, scene.match, scene.sources, m);
    sfx.forget();
    sfx.started(7, 0x20, &volume, &pan);
    assert(volume == 200 && pan == 0x80);
}

/* Sounds on no fighter's track, named by the fighter hook just before
 * they start. */
void test_named_starts() {
    Engine engine;
    SfxPositions sfx(engine.calls());
    SfxMapping m;
    Scene scene(-100.0f);
    sfx.tick(true, scene.match, scene.sources, m);

    /* The opponent's sound on track 0, named first: every layer to the
     * left, quieter. */
    std::uint8_t volume = 200;
    std::uint8_t pan = 0x80;
    sfx.fighter_next(SfxSource{1, 0});
    sfx.started(10, 0, &volume, &pan);
    assert(pan == 0);
    assert(volume < 200 && volume > 0);
    assert(sfx.followed() == 1);

    /* The name is used up: the next start is no fighter's. */
    volume = 200;
    pan = 0x80;
    sfx.started(11, 0, &volume, &pan);
    assert(volume == 200 && pan == 0x80);

    /* Your own, named: centred, its volume untouched. */
    sfx.fighter_next(SfxSource{0, 0});
    sfx.started(12, 0, &volume, &pan);
    assert(volume == 200 && pan == 0x80);

    /* A fighter's own track wins over a name. */
    sfx.fighter_next(SfxSource{0, 0});
    sfx.started(13, 0x20, &volume, &pan);
    assert(pan == 0);

    /* A name the last tick left unused belongs to no start. */
    volume = 200;
    pan = 0x80;
    sfx.fighter_next(SfxSource{1, 0});
    sfx.tick(true, scene.match, scene.sources, m);
    sfx.started(14, 0, &volume, &pan);
    assert(volume == 200 && pan == 0x80);

    /* Off: never placed. */
    sfx.tick(false, scene.match, scene.sources, m);
    sfx.fighter_next(SfxSource{1, 0});
    sfx.started(15, 0, &volume, &pan);
    assert(volume == 200 && pan == 0x80);
}

/* A hit's sound: the track its caller asked for, dropped by the start. */
void test_track_hint() {
    Engine engine;
    SfxPositions sfx(engine.calls());
    SfxMapping m;
    Scene scene(100.0f);
    sfx.tick(true, scene.match, scene.sources, m);

    /* The opponent is hit: placed on the right as it starts. */
    std::uint8_t volume = 200;
    std::uint8_t pan = 0x80;
    sfx.track_hint(0x7E + 2);
    sfx.started(20, 0, &volume, &pan);
    assert(pan > 0xC0 && volume < 200);
    assert(sfx.followed() == 1);

    /* Used once: the next start is not placed by it. */
    volume = 200;
    pan = 0x80;
    sfx.started(21, 0, &volume, &pan);
    assert(volume == 200 && pan == 0x80);

    /* An item's hit asks for no track. */
    sfx.track_hint(-1);
    sfx.started(22, 0, &volume, &pan);
    assert(volume == 200 && pan == 0x80);

    /* A hint the tick left unused is dropped. */
    sfx.track_hint(0x7E + 2);
    sfx.tick(true, scene.match, scene.sources, m);
    sfx.started(23, 0, &volume, &pan);
    assert(volume == 200 && pan == 0x80);

    /* A hint whose start the engine refused gives way to the next name:
     * your own sound stays yours, centred. */
    sfx.tick(true, scene.match, scene.sources, m);
    sfx.track_hint(0x7E + 2);
    sfx.fighter_next(SfxSource{0, 0});
    sfx.started(24, 0, &volume, &pan);
    assert(volume == 200 && pan == 0x80);

    /* And a refused start's name gives way to the next hint, an item's. */
    sfx.fighter_next(SfxSource{1, 0});
    sfx.track_hint(-1);
    sfx.started(25, 0, &volume, &pan);
    assert(volume == 200 && pan == 0x80);
}

/* A sound's own script's absolute pan: an offset from the voice's place,
 * for a placed voice only, held at the ends, and never another voice's
 * place in the same engine slot. */
void test_script_pan() {
    a11y::sfx_forget_pans();
    /* Not placed: the script's own. */
    assert(a11y::sfx_script_pan(5, 122) == 122);
    /* Placed fully right: the script's nudge left of centre kept. */
    a11y::sfx_remember_pan(5, 0xFF);
    assert(a11y::sfx_script_pan(5, 122) == 0xF9);
    assert(a11y::sfx_script_pan(5, 0x80) == 0xFF);
    assert(a11y::sfx_script_pan(5, 0xC0) == 0xFF);
    /* Placed left. */
    a11y::sfx_remember_pan(6, 0x10);
    assert(a11y::sfx_script_pan(6, 0x40) == 0);
    assert(a11y::sfx_script_pan(6, 0x90) == 0x20);
    /* A later voice in slot 5 (the engine's id is slot | count << 7) is not
     * the placed one. */
    assert(a11y::sfx_script_pan(5 + 0x80, 122) == 122);
    a11y::sfx_remember_pan(5 + 0x80, 0x40);
    assert(a11y::sfx_script_pan(5, 122) == 122);
    assert(a11y::sfx_script_pan(5 + 0x80, 0x80) == 0x40);
    /* No voice. */
    assert(a11y::sfx_script_pan(-1, 0x90) == 0x90);
    a11y::sfx_forget_pans();
}

/* A sound's later layers, and its script's pan commands, after its fighter
 * has moved: the engine keeps the script's own pan (x1C in axdriver.c, the
 * centre at the start, moved by the script's commands, never handed to the
 * fork) and asks the table each time it applies it, at a later layer's
 * start or at a pan command. A placed voice's layer starts at its fighter's
 * place now, with the script's own offset; one never placed keeps the
 * script's own pan, as the game made it. */
void test_later_layers() {
    a11y::sfx_forget_pans();
    Engine engine;
    SfxPositions sfx(SfxPositions::Engine{
        [&engine](int voice, std::uint8_t pan) {
            engine.pans[voice] = pan;
            return true;
        },
        [](int, std::uint8_t) { return true; },
        [&engine](int voice, std::uint8_t pan) {
            engine.remembered[voice] = pan;
            a11y::sfx_remember_pan(voice, pan);
        },
        [](int) { return true; },
    });
    SfxMapping m;
    m.side_distance = 100.0f; /* 50 units to your left is halfway left */
    Scene scene(100.0f);
    sfx.tick(true, scene.match, scene.sources, m);

    /* The opponent's long sound starts on the right; a stage sound
     * centred. */
    constexpr int kLong = 40;
    constexpr int kStage = 41;
    std::uint8_t volume = 200;
    std::uint8_t pan = 0x80;
    sfx.started(kLong, 0x20, &volume, &pan);
    const std::uint8_t right = pan;
    assert(right == 0xFF);
    volume = 200;
    pan = 0x80;
    sfx.started(kStage, 0x19, &volume, &pan);
    /* A layer straight away: where the sound began. */
    int script = 0x80;
    assert(a11y::sfx_script_pan(kLong, script) == right);
    assert(a11y::sfx_script_pan(kStage, script) == 0x80);

    /* The opponent moves to your left and stops: the next layer starts
     * where they are now, not where the sound began. */
    scene.move(-50.0f);
    sfx.tick(true, scene.match, scene.sources, m);
    sfx.tick(true, scene.match, scene.sources, m);
    const std::uint8_t left = engine.pans[kLong];
    assert(left == 64);
    assert(a11y::sfx_script_pan(kLong, script) == left);

    /* The script's relative pan command moves its own pan, a nudge of six
     * to the left, which the next layer adds to the place. */
    script = std::clamp(script - 6, 0, 0xFF);
    assert(a11y::sfx_script_pan(kLong, script) == left - 6);
    /* The stage's sound, never placed, takes the script's own pan as
     * before, however the fighters move. */
    assert(a11y::sfx_script_pan(kStage, script) == 0x80 - 6);
    assert(engine.remembered.count(kStage) == 0);

    /* Off: a voice still playing takes its script's own pans again. */
    sfx.tick(false, scene.match, scene.sources, m);
    assert(a11y::sfx_script_pan(kLong, script) == 0x80 - 6);
    a11y::sfx_forget_pans();
}

/* A long sound's volume follows its fighter's distance, as its pan does:
 * the voice's own volume, the game's as it started and as the game later
 * sets it, scaled by the gain now. The game's own fade on it goes through
 * the engine's hook (game_volume) and is kept, scaled; the fork's own set
 * passes the hook as it is. */
void test_volume_follows() {
    Engine engine;
    SfxPositions sfx(engine.calls());
    engine.hooked = &sfx;
    SfxMapping m;
    m.near_distance = 10.0f;
    m.far_distance = 110.0f;
    m.far_level = 0.25f;
    /* Midway, 60 to your right: half the volume. */
    Scene scene(60.0f);
    sfx.tick(true, scene.match, scene.sources, m);

    constexpr int kLong = 50;
    std::uint8_t volume = 200;
    std::uint8_t pan = 0x80;
    sfx.started(kLong, 0x20, &volume, &pan);
    assert(volume == 100);
    /* Your own, which stays at its own volume. */
    constexpr int kYours = 51;
    std::uint8_t your_volume = 180;
    sfx.started(kYours, 0x1E, &your_volume, &pan);
    assert(your_volume == 180);

    /* The opponent comes near: the voice plays at its own volume. */
    scene.move(5.0f);
    sfx.tick(true, scene.match, scene.sources, m);
    assert(engine.volumes[kLong] == 200);
    /* And goes far: down to the far level. */
    scene.move(-300.0f);
    sfx.tick(true, scene.match, scene.sources, m);
    assert(engine.volumes[kLong] == 50);
    /* Your own voice is never set. */
    assert(engine.volumes.count(kYours) == 0);

    /* Still, or a step too small to hear: no call. */
    int sets = engine.volume_sets;
    sfx.tick(true, scene.match, scene.sources, m);
    scene.move(-301.0f);
    sfx.tick(true, scene.match, scene.sources, m);
    assert(engine.volume_sets == sets);

    /* The game fades the sound to 120: heard, scaled by the far level. */
    engine.set_volume(kLong, 120);
    assert(engine.volumes[kLong] == 30);
    /* The opponent comes back near: the fade's volume, not the start's. */
    scene.move(0.0f);
    sfx.tick(true, scene.match, scene.sources, m);
    assert(engine.volumes[kLong] == 120);
    /* Faded out: silent wherever the opponent goes. */
    engine.set_volume(kLong, 0);
    assert(engine.volumes[kLong] == 0);
    sets = engine.volume_sets;
    scene.move(60.0f);
    sfx.tick(true, scene.match, scene.sources, m);
    assert(engine.volumes[kLong] == 0);
    assert(engine.volume_sets == sets);

    /* The game's volume on your own voice and on a voice never followed (a
     * stage's) is the game's. */
    engine.set_volume(kYours, 90);
    assert(engine.volumes[kYours] == 90);
    constexpr int kStage = 52;
    volume = 200;
    sfx.started(kStage, 0x19, &volume, &pan);
    engine.set_volume(kStage, 77);
    assert(engine.volumes[kStage] == 77);

    /* The game sets it back to 200 midway: half of it. Then it ends, and
     * is let go with no call as the opponent moves. */
    engine.set_volume(kLong, 200);
    assert(engine.volumes[kLong] == 100);
    const std::size_t followed = sfx.followed();
    engine.ended[kLong] = true;
    sets = engine.volume_sets;
    scene.move(5.0f);
    sfx.tick(true, scene.match, scene.sources, m);
    assert(sfx.followed() == followed - 1);
    assert(engine.volume_sets == sets);

    /* Off: forgotten, and the game's volume passes as it is. */
    scene.move(60.0f);
    sfx.tick(true, scene.match, scene.sources, m);
    volume = 200;
    sfx.started(53, 0x20, &volume, &pan);
    assert(volume == 100);
    sfx.tick(false, scene.match, scene.sources, m);
    engine.set_volume(53, 200);
    assert(engine.volumes[53] == 200);
}

/* A long sound (a charge) outlives far more short ones than the engine
 * has voices, and still follows its fighter. */
void test_long_sound_outlives_the_cap() {
    Engine engine;
    SfxPositions sfx(engine.calls());
    SfxMapping m;
    Scene scene(100.0f);
    sfx.tick(true, scene.match, scene.sources, m);
    std::uint8_t volume = 200;
    std::uint8_t pan = 0x80;
    constexpr int kCharge = 1;
    sfx.started(kCharge, 0x20, &volume, &pan);
    for (int voice = 2; voice < 2 + 3 * 0x60; voice++) {
        volume = 200;
        sfx.started(voice, 0x20, &volume, &pan);
        sfx.tick(true, scene.match, scene.sources, m);
        engine.ended[voice] = true;
    }
    sfx.tick(true, scene.match, scene.sources, m);
    assert(sfx.followed() == 1);
    scene.move(-100.0f);
    sfx.tick(true, scene.match, scene.sources, m);
    assert(engine.pans[kCharge] < 0x40);

    /* The cap still holds as a backstop, past the engine's pool of live
     * voices. */
    for (int voice = 1000; voice < 1000 + 0x61; voice++) {
        sfx.started(voice, 0x20, &volume, &pan);
    }
    assert(sfx.followed() == 0x60);
}

void test_stage_mode_pans_your_own() {
    Engine engine;
    SfxPositions sfx(engine.calls());
    SfxMapping m;
    m.relative = false;
    Scene scene(0.0f);
    scene.match.you = fighter(0, 170.0f, 0.0f);
    scene.sources.fighters[0][0] = A11ySfxFighter{true, 170.0f, 0.0f};
    sfx.tick(true, scene.match, scene.sources, m);
    std::uint8_t volume = 200;
    std::uint8_t pan = 0x80;
    /* Your own, on the stage's right edge: to the right at its own
     * volume. */
    sfx.started(1, 0x1E, &volume, &pan);
    assert(pan == 0xFF && volume == 200);
}

/* While you are out (knocked out, or between death and respawn) there is
 * no you to place from: every fighter's sounds across the stage, at their
 * own volume, whatever relative to you says; back in play, from you again
 * at the next tick, the followed voices with it both ways. */
void test_while_you_are_out() {
    const A11yStageFrame stage = final_destination();
    const auto across = [&stage](float x, bool to_camera = true) {
        return a11y::sfx_engine_pan(a11y::stage_pan(stage, x, to_camera));
    };
    for (const bool relative : {true, false}) {
        for (const bool to_camera : {true, false}) {
            Engine engine;
            SfxPositions sfx(engine.calls());
            SfxMapping m;
            m.relative = relative;
            m.pan_to_camera = to_camera;
            /* You out past the left blast zone, the opponent far to your
             * right. */
            Scene scene(85.0f);
            scene.match.you = fighter(0, -260.0f, -150.0f);
            scene.match.you.out = true;
            scene.sources.fighters[0][0] = A11ySfxFighter{true, -260.0f, -150.0f};
            sfx.tick(true, scene.match, scene.sources, m);
            std::uint8_t volume = 200;
            std::uint8_t pan = 0x80;
            sfx.started(1, 0x20, &volume, &pan);
            assert(pan == across(85.0f, to_camera) && volume == 200);
            assert((sfx.place(SfxSource{1, 0}) == SfxPlace{across(85.0f, to_camera), 1.0f}));
            /* Your own, if it makes one, from where it is on the stage. */
            volume = 200;
            sfx.started(2, 0x1E, &volume, &pan);
            assert(pan == 0 && volume == 200);
        }
    }

    /* The followed voices follow the switch both ways. */
    Engine engine;
    SfxPositions sfx(engine.calls());
    engine.hooked = &sfx;
    SfxMapping m;
    m.near_distance = 10.0f;
    m.far_distance = 110.0f;
    m.far_level = 0.25f;
    /* In play, the opponent 60 to your right: right and half the volume. */
    Scene scene(60.0f);
    sfx.tick(true, scene.match, scene.sources, m);
    constexpr int kLong = 30;
    std::uint8_t volume = 200;
    std::uint8_t pan = 0x80;
    sfx.started(kLong, 0x20, &volume, &pan);
    const std::uint8_t from_you = pan;
    assert(volume == 100 && from_you > 0xC0);

    /* You are knocked out: at the next tick the long sound moves to where
     * the opponent is on the stage and rises to its own volume. */
    scene.match.you = fighter(0, 250.0f, 0.0f);
    scene.match.you.out = true;
    sfx.tick(true, scene.match, scene.sources, m);
    assert(engine.pans[kLong] == across(60.0f));
    assert(engine.volumes[kLong] == 200);
    /* The game's own volume on it is let through at its own level. */
    engine.set_volume(kLong, 120);
    assert(engine.volumes[kLong] == 120);

    /* Back in play, on the respawn platform above the centre: from you
     * again, the game's latest volume scaled by the distance. */
    scene.match.you = fighter(0, 60.0f, 60.0f);
    sfx.tick(true, scene.match, scene.sources, m);
    assert(engine.pans[kLong] == 0x80);
    assert(engine.volumes[kLong] == 60);
    engine.set_volume(kLong, 200);
    assert(engine.volumes[kLong] == 100);
}

}  // namespace

int main() {
    test_tracks();
    test_engine_pan();
    test_distance_gain();
    test_place();
    test_driver();
    test_named_starts();
    test_track_hint();
    test_script_pan();
    test_later_layers();
    test_volume_follows();
    test_long_sound_outlives_the_cap();
    test_stage_mode_pans_your_own();
    test_while_you_are_out();
    std::cout << "sfx_position: all tests passed\n";
    return 0;
}
