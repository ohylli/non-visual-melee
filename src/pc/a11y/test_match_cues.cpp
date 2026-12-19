/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The cues of a match against hand-written snapshots, their voices rendered
 * into a buffer with no device: both position cues register their values in
 * the file's order and their voices fit, the opponent's cue follows a
 * change of opponent without restarting, goes quiet while the opponent is
 * knocked out and comes back at respawn, and one switch frames both pans;
 * the gap warning registers after them, starts over a gap, holds and
 * stops, and its tone loops without a seam; the ledge warning registers
 * after it, with the snapshot's edge offset, starts on each side near a
 * deadly end and stops away from it or over a gap, and pulses 5 times a
 * second on its side; the platform cue registers after it, starts on a
 * platform, a steady loop, stops as you drop through and stays off on the
 * main floor; the platform-above cue and the ceiling cue register after it
 * with the hold they share, the search above you reaching the farther of
 * their ranges, each sounding for its own kind of thing above you, the one
 * giving way to the other at once, and their previews rising; the wall cue
 * registers after their hold, the search beside you reaching its range,
 * sounding on each side, two walls at once heard as two sounds, silent while
 * hanging on a ledge, and its preview nearing a wall on the left, then on
 * the right; a missing loop leaves its cue silent; the item appearance cue
 * registers after the wall cue, plays a one-shot where each new item comes
 * in, a burst on voices of its own, nothing for an item there at GO, held
 * through a pause, and silent with its switch off; the item's position cue
 * registers after it and the item cues' frame last, and the item's position
 * cue follows the nearest loose item, moving to a nearer one without
 * restarting, quickening within reach and stopping at a pickup, a pause
 * and the port menu;
 * silenced for the port menu, every voice stops and the next tick starts
 * the cues afresh. Each cue's preview sounds with every switch off and is
 * silent at a volume of 0, plays as its moment says, restarts, stops with
 * a ramp, and plays on through the port menu's silence, which still stops
 * the match's voices. This file supplies the pc_log_line that main.c
 * normally provides. */
#include "cue_engine.hpp"
#include "cue_preview.hpp"
#include "cue_settings.hpp"
#include "cue_sounds.hpp"
#include "match_cues.hpp"
#include "speech.hpp"
#include "switches.hpp"
#include "test_match_snapshot.hpp"
#include "value_model.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <numbers>
#include <string>
#include <vector>

namespace {

using namespace match_test;

std::vector<std::string> s_lines;

std::size_t count_logged_starting(const std::string& start) {
    return static_cast<std::size_t>(std::count_if(s_lines.begin(), s_lines.end(),
        [&](const std::string& line) { return line.rfind(start, 0) == 0; }));
}

/* A loose item lying about. */
A11yMatchItem item_at(int serial, float x, float y) {
    A11yMatchItem it{};
    it.serial = serial;
    it.kind = A11Y_It_Kind_Foods;
    it.x = x;
    it.y = y;
    it.loose = true;
    it.holder = -1;
    return it;
}

/* You at the centre, the opponent in slot `slot` at (x, 0). */
A11yMatchState match_with(int slot, float x) {
    A11yMatchState match{};
    match.running = true;
    match.you = fighter(0, 0.0f, 0.0f);
    match.opponent_count = 1;
    match.opponents[0] = fighter(slot, x, 0.0f);
    match.stage = final_destination();
    return match;
}

/* A stand-in for a prepared file: a tone after the engine's lead-in, its
 * end faded. */
a11y::Sound tone(double hz, float seconds) {
    a11y::Sound sound;
    sound.samples.resize(static_cast<std::size_t>(seconds * a11y::kCueRate));
    for (std::size_t i = 0; i < sound.samples.size(); ++i) {
        sound.samples[i] =
            0.9f * static_cast<float>(std::sin(2.0 * std::numbers::pi * hz * i / a11y::kCueRate));
    }
    a11y::fade_out(sound, 0.005f);
    a11y::lead_in(sound, a11y::kLeadInSeconds);
    return sound;
}

/* A stand-in for a prepared loop (load_loop): 0.1 s of noise, the same
 * each run, no lead-in and no fade, as a looped voice plays it. Noise and
 * no tone, so a loop started half its length in is another sound. */
a11y::Sound loop_noise(std::uint32_t seed) {
    a11y::Sound sound;
    sound.samples.resize(static_cast<std::size_t>(a11y::kCueRate / 10));
    for (float& sample : sound.samples) {
        seed = seed * 1664525u + 1013904223u;
        sample = 0.9f * (static_cast<float>(seed) / 2147483648.0f - 1.0f);
    }
    return sound;
}

/* The appearance cue's sound, 0.1 s of 1 kHz, the item's position cue's,
 * 0.04 s of 800 Hz, and the four looped cues' loops of noise. */
a11y::MatchCueSounds test_sounds() {
    a11y::MatchCueSounds sounds;
    sounds.item_appearance = tone(1000.0, 0.1f);
    sounds.item_position = tone(800.0, 0.04f);
    sounds.platform = loop_noise(1);
    sounds.platform_above = loop_noise(2);
    sounds.ceiling = loop_noise(3);
    sounds.wall = loop_noise(4);
    return sounds;
}

/* The engine with logging, the cue settings at their defaults and the
 * match cues. Each test starts with an empty log. */
struct Fixture {
    a11y::CueEngine engine{a11y::CueEngineOptions{true, "", ""}};
    a11y::ValueModel model;
    a11y::CueSettings cues{model};
    a11y::MatchCues match_cues{cues, engine, test_sounds()};

    Fixture() {
        cues.apply(engine);
        s_lines.clear();
    }

    /* Only the appearance cue heard, both position cues and the item's
     * turned off underneath. */
    void items_alone() {
        model.set(*model.find("your_position.on"), 0.0f);
        model.set(*model.find("opponent_position.on"), 0.0f);
        model.set(*model.find("item_position.on"), 0.0f);
        cues.apply(engine);
    }

    /* Only the item's position cue heard. */
    void item_position_alone() {
        model.set(*model.find("your_position.on"), 0.0f);
        model.set(*model.find("opponent_position.on"), 0.0f);
        model.set(*model.find("item_appearance.on"), 0.0f);
        cues.apply(engine);
    }

    /* Only the opponent's cue heard, yours turned off underneath. */
    void opponent_alone() {
        model.set(*model.find("your_position.on"), 0.0f);
        cues.apply(engine);
    }
};

/* Interleaved stereo, rendered in blocks the size of a WASAPI callback. */
std::vector<float> render(a11y::CueEngine& engine, float seconds) {
    const int frames = static_cast<int>(seconds * a11y::kCueRate);
    std::vector<float> out(static_cast<std::size_t>(frames) * 2);
    for (int done = 0; done < frames; done += 480) {
        engine.render(
            out.data() + static_cast<std::size_t>(done) * 2, std::min(480, frames - done));
    }
    return out;
}

/* Seconds into the buffer where sound starts after at least 30 ms of
 * silence. */
std::vector<double> onsets(const std::vector<float>& stereo) {
    constexpr float kThreshold = 0.01f;
    const std::size_t quiet_frames = a11y::kCueRate * 3 / 100;
    std::vector<double> found;
    std::size_t quiet = quiet_frames;
    for (std::size_t frame = 0; frame < stereo.size() / 2; ++frame) {
        float level = std::max(std::fabs(stereo[frame * 2]), std::fabs(stereo[frame * 2 + 1]));
        if (level < kThreshold) {
            ++quiet;
            continue;
        }
        if (quiet >= quiet_frames) {
            found.push_back(static_cast<double>(frame) / a11y::kCueRate);
        }
        quiet = 0;
    }
    return found;
}

/* Left and right energy from a second onwards. */
void energy(const std::vector<float>& stereo, double from, double& left, double& right) {
    left = 0.0;
    right = 0.0;
    for (std::size_t frame = static_cast<std::size_t>(from * a11y::kCueRate);
        frame < stereo.size() / 2; ++frame)
    {
        left += static_cast<double>(stereo[frame * 2]) * stereo[frame * 2];
        right += static_cast<double>(stereo[frame * 2 + 1]) * stereo[frame * 2 + 1];
    }
}

void both_cues_register_and_fit() {
    Fixture f;
    assert(f.match_cues.your_voice() >= 0 && f.match_cues.opponent_voice() >= 0);
    const auto& groups = f.model.groups();
    assert(groups.size() == 14);
    assert(groups[1].id == "your_position" && groups[2].id == "opponent_position");
    assert(groups[2].title == "Opponent's position cue");
    /* Last, after every cue, the value the position cues share, one switch
     * for every pan on the stage. */
    assert(groups[13].id == "position_cues" && groups[13].title == "Position cues");
    assert(groups[13].values.size() == 1);
    const a11y::NamedValue* pan_to_camera = f.model.find("position_cues.pan_to_camera");
    assert(pan_to_camera != nullptr && pan_to_camera->kind == a11y::ValueKind::toggle);
    assert(pan_to_camera->default_value == 1.0f);
    std::vector<std::string> keys;
    for (const a11y::NamedValue* named : groups[2].values) {
        keys.push_back(named->key);
    }
    assert((keys == std::vector<std::string>{"opponent_position.on", "opponent_position.volume",
                        "opponent_position.boost", "opponent_position.pitch_range",
                        "opponent_position.interval", "opponent_position.relative",
                        "opponent_position.side_distance", "opponent_position.pan_floor",
                        "opponent_position.crossing_margin", "opponent_position.height_distance"}));
    /* Relative to you is a setting, on by default, and so are the interval
     * and the side distance; the rest of its values are tuning values. */
    const a11y::NamedValue* relative = f.model.find("opponent_position.relative");
    assert(relative->kind == a11y::ValueKind::toggle && relative->shown);
    assert(relative->default_value == 1.0f);
    assert(f.model.find("opponent_position.interval")->shown);
    assert(f.model.find("opponent_position.side_distance")->shown);
    assert(!f.model.find("opponent_position.pitch_range")->shown);
    assert(!f.model.find("opponent_position.pan_floor")->shown);
    assert(f.model.find("opponent_position.pan_floor")->default_value == 0.1f);
    /* Your cue's pitch range default, a value of its own. */
    const a11y::NamedValue* yours = f.model.find("your_position.pitch_range");
    const a11y::NamedValue* theirs = f.model.find("opponent_position.pitch_range");
    assert(yours != nullptr && theirs != nullptr && yours != theirs);
    assert(yours->default_value == theirs->default_value);
    assert(yours->min == theirs->min && yours->max == theirs->max);
    const a11y::NamedValue* interval = f.model.find("opponent_position.interval");
    assert(interval->default_value == 0.4f && interval->unit == "s");
    assert(interval->min == a11y::MatchCues::kOpponentFastestInterval);
    assert(f.model.find("opponent_position.boost")->default_value == 3.0f);
    assert(f.model.find("opponent_position.on")->description.starts_with("A lower, rounder pulse"));
}

void the_gap_warning_registers_after_the_position_cues() {
    Fixture f;
    assert(f.match_cues.gap_voice() >= 0);
    const auto& groups = f.model.groups();
    assert(groups[3].id == "gap_warning" && groups[3].title == "Gap warning");
    std::vector<std::string> keys;
    for (const a11y::NamedValue* named : groups[3].values) {
        keys.push_back(named->key);
    }
    assert((keys == std::vector<std::string>{"gap_warning.on", "gap_warning.volume",
                        "gap_warning.boost", "gap_warning.hold", "gap_warning.rises",
                        "gap_warning.rise_height", "gap_warning.pitch_range"}));
    const a11y::NamedValue* hold = f.model.find("gap_warning.hold");
    assert(hold->default_value == 10.0f && hold->unit == "ticks");
    /* The rise is off by default: the hum keeps one pitch. */
    const a11y::NamedValue* rises = f.model.find("gap_warning.rises");
    assert(rises->kind == a11y::ValueKind::toggle && rises->default_value == 0.0f && rises->shown);
    const a11y::NamedValue* rise_height = f.model.find("gap_warning.rise_height");
    assert(rise_height->unit == "units" && rise_height->default_value == 200.0f);
    assert(rise_height->shown);
    assert(f.model.find("gap_warning.pitch_range")->default_value == 2.0f);
    assert(!f.model.find("gap_warning.pitch_range")->shown);
    assert(f.model.find("gap_warning.boost")->default_value == 1.0f);
    assert(f.model.find("gap_warning.on")->description.starts_with("A low, steady hum"));
}

/* A screen reader that hears nothing, for the switches' speech. */
class NoBridge final : public a11y::ScreenReaderBridge {
public:
    std::string init() override { return ""; }
    void shutdown() override {}
    std::string output(std::string_view, bool) override { return ""; }
};

/* The menus' rows, registered as the game registers them: the switches
 * first, then the cues, in Cue settings, each cue's rows in a submenu of its
 * own and the item cues' in the one they share
 * (.scratch/accessibility-submenus/spec.md, "The layout"). Each row is
 * written with the label of the submenu it is in. */
void the_menus_rows_are_the_specs_rows() {
    a11y::Speech speech{a11y::Config{false, false}, std::make_unique<NoBridge>()};
    a11y::CueEngine engine{a11y::CueEngineOptions{false, "", ""}};
    a11y::ValueModel model;
    a11y::Switches switches{model, speech, false};
    a11y::CueSettings cues{model};
    a11y::MatchCues match_cues{cues, engine, test_sounds()};
    std::vector<std::string> rows;
    for (const a11y::ShownRow& row : model.shown()) {
        const std::string in = row.menu == nullptr ? "top: " : row.menu->label + ": ";
        if (row.opens != nullptr) {
            /* Cue settings on the top level, every other submenu in it. */
            assert(row.opens->parent == row.menu);
            assert(row.opens == &cues.menu() ? row.menu == nullptr : row.menu == &cues.menu());
            rows.push_back(in + "opens " + row.opens->key + " " + row.opens->label);
            continue;
        }
        rows.push_back(
            in + (row.value != nullptr ? row.value->key + " " + row.value->label :
                                         "preview " + row.action->group + " " + row.action->label));
    }
    assert((rows == std::vector<std::string>{
                        "top: accessibility.on Accessibility",
                        "top: speech.on Speech",
                        "top: steering.on Steering",
                        "top: cues.on Cues",
                        "top: opens cues.settings Cue settings",
                        "Cue settings: cues.volume Cue volume",
                        "Cue settings: opens your_position.settings Your position cue",
                        "Your position cue: your_position.on Your position cue",
                        "Your position cue: your_position.volume Volume",
                        "Your position cue: preview your_position Preview",
                        "Cue settings: opens opponent_position.settings Opponent's position cue",
                        "Opponent's position cue: opponent_position.on Opponent's position cue",
                        "Opponent's position cue: opponent_position.volume Volume",
                        "Opponent's position cue: preview opponent_position Preview",
                        "Opponent's position cue: opponent_position.interval Interval",
                        "Opponent's position cue: opponent_position.relative Relative to you",
                        "Opponent's position cue: opponent_position.side_distance Side distance",
                        "Cue settings: opens gap_warning.settings Gap warning",
                        "Gap warning: gap_warning.on Gap warning",
                        "Gap warning: gap_warning.volume Volume",
                        "Gap warning: preview gap_warning Preview",
                        "Gap warning: gap_warning.rises Rises near the bottom",
                        "Gap warning: gap_warning.rise_height Rise height",
                        "Cue settings: opens ledge_warning.settings Ledge warning",
                        "Ledge warning: ledge_warning.on Ledge warning",
                        "Ledge warning: ledge_warning.volume Volume",
                        "Ledge warning: preview ledge_warning Preview",
                        "Ledge warning: ledge_warning.distance Distance",
                        "Cue settings: opens platform_cue.settings Platform cue",
                        "Platform cue: platform_cue.on Platform cue",
                        "Platform cue: platform_cue.volume Volume",
                        "Platform cue: preview platform_cue Preview",
                        "Cue settings: opens platform_above_cue.settings Platform-above cue",
                        "Platform-above cue: platform_above_cue.on Platform-above cue",
                        "Platform-above cue: platform_above_cue.volume Volume",
                        "Platform-above cue: preview platform_above_cue Preview",
                        "Cue settings: opens ceiling_cue.settings Ceiling cue",
                        "Ceiling cue: ceiling_cue.on Ceiling cue",
                        "Ceiling cue: ceiling_cue.volume Volume",
                        "Ceiling cue: preview ceiling_cue Preview",
                        "Cue settings: opens wall_cue.settings Wall cue",
                        "Wall cue: wall_cue.on Wall cue",
                        "Wall cue: wall_cue.volume Volume",
                        "Wall cue: preview wall_cue Preview",
                        "Cue settings: opens item_cues.settings Item cues",
                        "Item cues: item_appearance.on Item appearance cue",
                        "Item cues: item_appearance.volume Item appearance cue volume",
                        "Item cues: preview item_appearance Preview item appearance cue",
                        "Item cues: item_position.on Item's position cue",
                        "Item cues: item_position.volume Item's position cue volume",
                        "Item cues: preview item_position Preview item's position cue",
                        "Item cues: item_cues.relative Items relative to you",
                        "Item cues: item_cues.side_distance Items side distance",
                        "Cue settings: position_cues.pan_to_camera Position cues follow the camera",
                    }));
    /* Each cue's submenu is described as its switch is. */
    for (const a11y::ShownRow& row : model.shown()) {
        if (row.opens != nullptr && row.opens->key.ends_with(".settings") &&
            row.opens != &cues.menu() && row.opens->key != "item_cues.settings")
        {
            const std::string id = row.opens->key.substr(0, row.opens->key.find('.'));
            assert(row.opens->description == model.find(id + ".on")->description);
        }
    }
}

/* You falling past Final Destination's left edge, nothing below. */
A11yMatchState over_the_gap() {
    A11yMatchState match = match_with(1, 60.0f);
    match.you = fighter(0, -100.0f, -20.0f);
    match.you.airborne = true;
    match.below.line = -1;
    return match;
}

void the_gap_warning_starts_holds_and_stops() {
    Fixture f;
    const int voice = f.match_cues.gap_voice();
    f.model.set(*f.model.find("gap_warning.hold"), 2.0f);
    f.match_cues.tick(over_the_gap());
    assert(f.engine.playing(voice));
    assert(count_logged_starting("[a11y] cue gap start pan 0.00 pitch 1.00 gain 1.00") == 1);
    /* Landed back on the floor: two ticks of hold, then the stop. */
    A11yMatchState landed = match_with(1, 60.0f);
    landed.below = A11yFloorBelow{true, 1, 0.0f};
    f.match_cues.tick(landed);
    f.match_cues.tick(landed);
    assert(f.engine.playing(voice));
    f.match_cues.tick(landed);
    assert(!f.engine.playing(voice));
    assert(count_logged_starting("[a11y] cue gap stop") == 1);
}

void the_gap_tone_loops_without_a_seam() {
    Fixture f;
    f.model.set(*f.model.find("your_position.on"), 0.0f);
    f.model.set(*f.model.find("opponent_position.on"), 0.0f);
    f.cues.apply(f.engine);
    f.match_cues.tick(over_the_gap());
    /* Past the start ramp, across many loops of the buffer: centred, with
     * no step bigger than the tone's own steepest. */
    std::vector<float> out = render(f.engine, 0.6f);
    double left = 0.0;
    double right = 0.0;
    energy(out, 0.1, left, right);
    assert(left > 0.0 && std::fabs(left - right) < left * 1e-3);
    float steepest = 0.0f;
    float loudest = 0.0f;
    for (std::size_t frame = static_cast<std::size_t>(0.1 * a11y::kCueRate) + 1;
        frame < out.size() / 2; ++frame)
    {
        steepest = std::max(steepest, std::fabs(out[frame * 2] - out[(frame - 1) * 2]));
        loudest = std::max(loudest, std::fabs(out[frame * 2]));
    }
    /* At its steepest the tone moves about 0.15 of its peak in a sample; a
     * seam would jump by far more. */
    assert(loudest > 0.05f);
    assert(steepest < loudest * 0.2f);
}

void the_ledge_warning_registers_after_the_gap_warning() {
    Fixture f;
    assert(f.match_cues.ledge_left_voice() >= 0 && f.match_cues.ledge_right_voice() >= 0);
    const auto& groups = f.model.groups();
    assert(groups[4].id == "ledge_warning" && groups[4].title == "Ledge warning");
    std::vector<std::string> keys;
    for (const a11y::NamedValue* named : groups[4].values) {
        keys.push_back(named->key);
    }
    assert((keys == std::vector<std::string>{"ledge_warning.on", "ledge_warning.volume",
                        "ledge_warning.boost", "ledge_warning.distance", "ledge_warning.pan_floor",
                        "ledge_warning.level_floor", "ledge_warning.edge_offset"}));
    const a11y::NamedValue* distance = f.model.find("ledge_warning.distance");
    assert(distance->default_value == 40.0f && distance->unit == "units");
    assert(f.model.find("ledge_warning.pan_floor")->default_value == 0.1f);
    const a11y::NamedValue* level = f.model.find("ledge_warning.level_floor");
    assert(level->default_value == 50.0f && level->unit == "%");
    /* The snapshot's deadly test reads the offset from the settings. */
    const a11y::NamedValue* offset = f.model.find("ledge_warning.edge_offset");
    assert(offset->default_value == 5.0f && offset->unit == "units");
    assert(f.match_cues.search().edge_offset == 5.0f);
    f.model.set(*offset, 8.0f);
    assert(f.match_cues.search().edge_offset == 8.0f);
    /* The search above reaches the farther of the above cues' ranges,
     * following both settings. */
    const a11y::NamedValue* platform = f.model.find("platform_above_cue.range");
    const a11y::NamedValue* ceiling = f.model.find("ceiling_cue.range");
    assert(f.match_cues.search().above_height ==
           std::max(platform->default_value, ceiling->default_value));
    f.model.set(*platform, 30.0f);
    f.model.set(*ceiling, 70.0f);
    assert(f.match_cues.search().above_height == 70.0f);
    f.model.set(*ceiling, 20.0f);
    assert(f.match_cues.search().above_height == 30.0f);
    /* Beside you, the wall cue's range and its release margin past it, and
     * the margin beyond the box's top and bottom, following both. */
    const a11y::NamedValue* wall = f.model.find("wall_cue.range");
    const a11y::NamedValue* margin = f.model.find("wall_cue.release_margin");
    assert(margin != nullptr);
    assert(f.match_cues.search().wall_range == wall->default_value + margin->default_value);
    assert(f.match_cues.search().wall_margin == margin->default_value);
    f.model.set(*wall, 45.0f);
    f.model.set(*margin, 2.0f);
    assert(f.match_cues.search().wall_range == 47.0f);
    assert(f.match_cues.search().wall_margin == 2.0f);
}

/* You on Final Destination's main floor at x, both its ends deadly, the
 * opponent far off on the right. */
A11yMatchState near_the_edges(float x, bool airborne) {
    A11yMatchState match = match_with(1, 60.0f);
    match.you = fighter(0, x, 0.0f);
    match.you.airborne = airborne;
    match.below = A11yFloorBelow{true, 1, 0.0f, {-85.6f, 0.0f, true}, {85.6f, 0.0f, true}};
    return match;
}

void the_ledge_warning_starts_on_each_side_and_stops() {
    Fixture f;
    const int left = f.match_cues.ledge_left_voice();
    const int right = f.match_cues.ledge_right_voice();
    /* 20 units from the left end: halfway in. */
    f.match_cues.tick(near_the_edges(-65.6f, false));
    assert(f.engine.playing(left) && !f.engine.playing(right));
    assert(count_logged_starting(
               "[a11y] cue ledge left start pan -0.55 pitch 1.00 gain 0.75 interval 0.200") == 1);
    /* At the edge: only its targets change. */
    f.match_cues.tick(near_the_edges(-85.6f, false));
    assert(count_logged_starting("[a11y] cue ledge left start") == 1);
    /* Off the edge with nothing below: the gap warning takes over on the
     * same tick, the ledge warning stopping where it stood. */
    f.match_cues.tick(over_the_gap());
    assert(!f.engine.playing(left) && f.engine.playing(f.match_cues.gap_voice()));
    assert(count_logged_starting(
               "[a11y] cue ledge left stop pan -0.10 pitch 1.00 gain 1.00 interval 0.200") == 1);
    /* Near the right end, in the air. */
    f.match_cues.tick(near_the_edges(80.0f, true));
    assert(f.engine.playing(right) && !f.engine.playing(left));
    assert(count_logged_starting(
               "[a11y] cue ledge right start pan 0.23 pitch 1.00 gain 0.93 interval 0.200") == 1);
    /* Back in the middle: silent. */
    f.match_cues.tick(near_the_edges(0.0f, false));
    assert(!f.engine.playing(right));
    assert(count_logged_starting("[a11y] cue ledge right stop") == 1);
    /* Both ends of a small floor at once. */
    A11yMatchState small = near_the_edges(0.0f, false);
    small.below.left.x = -20.0f;
    small.below.right.x = 20.0f;
    f.match_cues.tick(small);
    assert(f.engine.playing(left) && f.engine.playing(right));
}

void the_ledge_pulse_sounds_on_its_side_five_times_a_second() {
    Fixture f;
    f.model.set(*f.model.find("your_position.on"), 0.0f);
    f.model.set(*f.model.find("opponent_position.on"), 0.0f);
    f.cues.apply(f.engine);
    f.match_cues.tick(near_the_edges(-85.6f, false));
    std::vector<float> out = render(f.engine, 1.0f);
    std::vector<double> at = onsets(out);
    assert(at.size() == 5);
    for (std::size_t i = 1; i < at.size(); ++i) {
        assert(std::fabs(at[i] - at[i - 1] - a11y::kLedgeInterval) < 0.002);
    }
    /* On its side by the constant-power pan at the pan floor. */
    double left = 0.0;
    double right = 0.0;
    energy(out, 0.0, left, right);
    const double pan = -f.model.find("ledge_warning.pan_floor")->default_value;
    const double angle = (pan + 1.0) * std::numbers::pi / 4.0;
    const double expected = std::pow(std::cos(angle) / std::sin(angle), 2.0);
    assert(left > right && std::fabs(left / right / expected - 1.0) < 0.01);
}

void a_change_of_opponent_moves_the_voice_without_restarting_it() {
    Fixture f;
    f.opponent_alone();
    f.match_cues.tick(match_with(1, -60.0f));
    std::vector<float> first = render(f.engine, 0.15f);
    /* Another fighter comes nearer, on the other side. */
    f.match_cues.tick(match_with(2, 60.0f));
    assert(f.engine.playing(f.match_cues.opponent_voice()));
    std::vector<float> second = render(f.engine, 0.6f);
    assert(count_logged_starting("[a11y] cue opponent position start") == 1);
    assert(count_logged_starting("[a11y] cue opponent position stop") == 0);
    std::vector<float> all = first;
    all.insert(all.end(), second.begin(), second.end());
    /* One pulse at the start and the next a steady interval later, none at
     * the change. */
    std::vector<double> at = onsets(all);
    assert(at.size() == 2);
    assert(at[0] < 0.02);
    assert(std::fabs(at[1] - at[0] - 0.4) < 0.002);
    double left = 0.0;
    double right = 0.0;
    energy(first, 0.0, left, right);
    assert(left > right * 2.0);
    energy(all, 0.4, left, right);
    assert(right > left * 2.0);
}

void one_switch_frames_both_pans() {
    for (const bool to_camera : {true, false}) {
        Fixture f;
        f.model.set(*f.model.find("opponent_position.relative"), 0.0f);
        f.model.set(*f.model.find("position_cues.pan_to_camera"), to_camera ? 1.0f : 0.0f);
        A11yMatchState match = match_with(1, 85.0f);
        match.you.x = -85.0f;
        f.match_cues.tick(match);
        /* Final Destination's camera box sides are at ±170, its blast
         * zones at ±246. */
        if (to_camera) {
            assert(count_logged_starting("[a11y] cue your position start pan -0.50") == 1);
            assert(count_logged_starting("[a11y] cue opponent position start pan 0.50") == 1);
        } else {
            assert(count_logged_starting("[a11y] cue your position start pan -0.35") == 1);
            assert(count_logged_starting("[a11y] cue opponent position start pan 0.35") == 1);
        }
    }
}

/* Relative to you, from the values the settings hold: you far left, the
 * opponent at the centre, on your right and above you; the camera switch
 * moves only your cue. */
void the_opponent_cue_follows_you_when_relative() {
    for (const bool to_camera : {true, false}) {
        Fixture f;
        f.model.set(*f.model.find("opponent_position.relative"), 1.0f);
        f.model.set(*f.model.find("opponent_position.side_distance"), 100.0f);
        f.model.set(*f.model.find("opponent_position.pan_floor"), 0.2f);
        f.model.set(*f.model.find("opponent_position.height_distance"), 40.0f);
        f.model.set(*f.model.find("position_cues.pan_to_camera"), to_camera ? 1.0f : 0.0f);
        A11yMatchState match = match_with(1, 0.0f);
        match.you.x = -85.0f;
        match.opponents[0].y = 20.0f;
        f.match_cues.tick(match);
        /* 0.2 + 0.8 * 85 / 100, and half an octave up. */
        assert(
            count_logged_starting("[a11y] cue opponent position start pan 0.88 pitch 1.41") == 1);
        assert(count_logged_starting(to_camera ? "[a11y] cue your position start pan -0.50" :
                                                 "[a11y] cue your position start pan -0.35") == 1);
    }
}

void the_opponent_cue_stops_while_knocked_out_and_comes_back() {
    Fixture f;
    const int voice = f.match_cues.opponent_voice();
    A11yMatchState match = match_with(1, 30.0f);
    f.match_cues.tick(match);
    assert(f.engine.playing(voice));
    /* Knocked out: the snapshot keeps it, or drops it when nobody else is
     * in play. */
    A11yMatchState out = match;
    out.opponents[0].out = true;
    f.match_cues.tick(out);
    assert(!f.engine.playing(voice));
    A11yMatchState nobody = match;
    nobody.opponent_count = 0;
    f.match_cues.tick(nobody);
    assert(!f.engine.playing(voice));
    /* Your cue goes on meanwhile. */
    assert(f.engine.playing(f.match_cues.your_voice()));
    /* Back on the respawn platform, high above the middle. */
    A11yMatchState respawned = match;
    respawned.opponents[0].x = 0.0f;
    respawned.opponents[0].y = 60.0f;
    f.match_cues.tick(respawned);
    assert(f.engine.playing(voice));
    assert(count_logged_starting("[a11y] cue opponent position start") == 2);
    assert(count_logged_starting("[a11y] cue opponent position stop") == 1);
    assert(count_logged_starting("[a11y] cue your position start") == 1);
}

/* The port menu opened mid-match (CueSystem::silence_for_port_menu, which
 * the tests cannot reach: it opens a device): every voice stops with its ramp
 * and the mix falls silent; the next tick starts the cues again from its snapshot
 * alone, so a gap warning holding on when the menu opened stays off. */
void silence_stops_every_voice_and_the_next_tick_starts_afresh() {
    Fixture f;
    f.match_cues.tick(over_the_gap());
    A11yMatchState landed = match_with(1, 60.0f);
    landed.below = A11yFloorBelow{true, 1, 0.0f};
    f.match_cues.tick(landed);
    const int gap = f.match_cues.gap_voice();
    assert(f.engine.playing(gap));
    render(f.engine, 0.1f);
    s_lines.clear();
    f.match_cues.silence();
    assert(!f.engine.playing(f.match_cues.your_voice()));
    assert(!f.engine.playing(f.match_cues.opponent_voice()));
    assert(!f.engine.playing(gap));
    assert(count_logged_starting("[a11y] cue your position stop") == 1);
    assert(count_logged_starting("[a11y] cue opponent position stop") == 1);
    assert(count_logged_starting("[a11y] cue gap stop") == 1);
    /* Past the stop ramp, nothing sounds. */
    std::vector<float> quiet = render(f.engine, 0.5f);
    const std::size_t past_ramp = static_cast<std::size_t>(0.01 * a11y::kCueRate) * 2;
    assert(std::all_of(quiet.begin() + static_cast<std::ptrdiff_t>(past_ramp), quiet.end(),
        [](float sample) { return sample == 0.0f; }));
    /* Silenced again, as each frame the menu stays open: nothing more. */
    f.match_cues.silence();
    assert(s_lines.size() == 3);
    /* The first tick after: both position cues start at once, pulsing
     * straight away, and the gap warning's hold is gone. */
    f.match_cues.tick(landed);
    assert(f.engine.playing(f.match_cues.your_voice()));
    assert(f.engine.playing(f.match_cues.opponent_voice()));
    assert(!f.engine.playing(gap));
    assert(count_logged_starting("[a11y] cue your position start") == 1);
    assert(count_logged_starting("[a11y] cue opponent position start") == 1);
    assert(count_logged_starting("[a11y] cue gap start") == 0);
    std::vector<double> at = onsets(render(f.engine, 0.1f));
    assert(!at.empty() && at[0] < 0.02);
}

/* The preview's frames, 10 ms apart, each followed by its audio, from
 * `now`, which moves on; with menu_open, the port menu's silence comes
 * first on each frame, as pc_a11y_port_menu_frame calls them. */
std::vector<float> preview_frames(
    Fixture& f, a11y::Clock::time_point& now, double seconds, bool menu_open = false) {
    constexpr int kFrames = a11y::kCueRate / 100;
    std::vector<float> out;
    for (double done = 0.0; done < seconds - 1e-9; done += 0.01) {
        if (menu_open) {
            f.match_cues.silence();
        }
        f.match_cues.preview_frame(now);
        std::vector<float> block(static_cast<std::size_t>(kFrames) * 2);
        f.engine.render(block.data(), kFrames);
        out.insert(out.end(), block.begin(), block.end());
        now += std::chrono::milliseconds(10);
    }
    return out;
}

/* Every switch off: Accessibility (through set_allowed), Cues and each
 * cue's own. */
void every_switch_off(Fixture& f) {
    for (const char* key : {"cues.on", "your_position.on", "opponent_position.on", "gap_warning.on",
             "ledge_warning.on", "platform_cue.on", "platform_above_cue.on", "ceiling_cue.on",
             "wall_cue.on", "item_appearance.on", "item_position.on"})
    {
        f.model.set(*f.model.find(key), 0.0f);
    }
    f.cues.set_allowed(false);
    f.cues.apply(f.engine);
}

bool onsets_near(const std::vector<double>& found, const std::vector<double>& expected) {
    if (found.size() != expected.size()) {
        return false;
    }
    for (std::size_t i = 0; i < found.size(); ++i) {
        if (std::fabs(found[i] - expected[i]) > 0.02) {
            return false;
        }
    }
    return true;
}

double peak_of(const std::vector<float>& stereo, double from, double to) {
    double largest = 0.0;
    const std::size_t end =
        std::min(stereo.size() / 2, static_cast<std::size_t>(to * a11y::kCueRate));
    for (std::size_t frame = static_cast<std::size_t>(from * a11y::kCueRate); frame < end; ++frame)
    {
        largest = std::max(largest, static_cast<double>(std::fabs(stereo[frame * 2])));
        largest = std::max(largest, static_cast<double>(std::fabs(stereo[frame * 2 + 1])));
    }
    return largest;
}

void a_preview_sounds_with_every_switch_off() {
    Fixture f;
    const a11y::MatchCues::PreviewVoices& v = f.match_cues.preview_voices();
    assert(v.your >= 0 && v.opponent >= 0 && v.gap >= 0 && v.ledge_left >= 0 && v.ledge_right >= 0);
    every_switch_off(f);
    a11y::Clock::time_point now{};
    /* The tick for your cue's ramp: its 12 ms of lead-in. */
    constexpr double kLead = 0.012;

    /* Your position cue: centred, at its slow interval, three pulses. */
    assert(f.match_cues.preview("your_position", now));
    assert(count_logged_starting("[a11y] cue your position preview start pan 0.00 pitch 1.00 "
                                 "gain 1.00 interval 0.800") == 1);
    std::vector<float> out = preview_frames(f, now, 3.0);
    assert(onsets_near(onsets(out), {kLead, 0.8 + kLead, 1.6 + kLead}));
    double left = 0.0;
    double right = 0.0;
    energy(out, 0.0, left, right);
    assert(left > 0.0 && std::fabs(left - right) < left * 1e-3);
    assert(!f.match_cues.previewing() && !f.engine.playing(v.your));
    assert(count_logged_starting("[a11y] cue your position preview stop") == 1);
    /* No match voice was touched. */
    assert(count_logged_starting("[a11y] cue your position start") == 0);

    /* The opponent's: five pulses at its own interval. */
    now += std::chrono::seconds(1);
    assert(f.match_cues.preview("opponent_position", now));
    out = preview_frames(f, now, 2.5);
    assert(onsets_near(onsets(out), {kLead, 0.4 + kLead, 0.8 + kLead, 1.2 + kLead, 1.6 + kLead}));
    assert(!f.match_cues.previewing());

    /* The gap warning: the hum rising, held, falling away by two seconds. */
    now += std::chrono::seconds(1);
    assert(f.match_cues.preview("gap_warning", now));
    out = preview_frames(f, now, 2.5);
    const double held = peak_of(out, 0.5, 1.5);
    assert(held > 0.05);
    assert(peak_of(out, 0.0, 0.05) < held * 0.3);
    assert(peak_of(out, 1.95, 2.0) < held * 0.3);
    assert(peak_of(out, 2.05, 2.5) == 0.0);
    assert(!f.match_cues.previewing());

    /* The ledge warning: four pulses on the left, then four on the right. */
    now += std::chrono::seconds(1);
    assert(f.match_cues.preview("ledge_warning", now));
    out = preview_frames(f, now, 2.5);
    std::vector<double> at = onsets(out);
    assert(at.size() == 8);
    assert(
        onsets_near({at.begin(), at.begin() + 4}, {kLead, 0.2 + kLead, 0.4 + kLead, 0.6 + kLead}));
    assert(onsets_near(
        {at.begin() + 4, at.end()}, {1.0 + kLead, 1.2 + kLead, 1.4 + kLead, 1.6 + kLead}));
    const std::vector<float> first(out.begin(), out.begin() + a11y::kCueRate * 2 * 9 / 10);
    energy(first, 0.0, left, right);
    assert(left > right * 2.0);
    energy(out, 0.95, left, right);
    assert(right > left * 2.0);
    assert(!f.match_cues.previewing());

    /* An id with no preview. */
    assert(!f.match_cues.preview("no_such_cue", now));
}

void a_preview_is_silent_at_a_volume_of_0() {
    for (const char* key : {"cues.volume", "gap_warning.volume", ""}) {
        Fixture f;
        if (key[0] != '\0') {
            f.model.set(*f.model.find(key), 0.0f);
            f.cues.apply(f.engine);
        } else {
            /* The master volume, as mute leaves it. */
            f.engine.set_master_volume(0.0f);
        }
        a11y::Clock::time_point now{};
        assert(f.match_cues.preview("gap_warning", now));
        std::vector<float> out = preview_frames(f, now, 1.0);
        assert(f.engine.playing(f.match_cues.preview_voices().gap));
        assert(peak_of(out, 0.0, 1.0) == 0.0);
    }
}

void a_second_preview_restarts_it() {
    Fixture f;
    a11y::Clock::time_point now{};
    constexpr double kLead = 0.012;
    assert(f.match_cues.preview("your_position", now));
    std::vector<float> out = preview_frames(f, now, 1.0);
    /* Pressed again a second in, between its second pulse and its third:
     * it stops, waits out the restart, and starts from its beginning. */
    assert(f.match_cues.preview("your_position", now));
    assert(f.match_cues.previewing());
    assert(count_logged_starting("[a11y] cue your position preview stop") == 1);
    std::vector<float> more = preview_frames(f, now, 3.0);
    out.insert(out.end(), more.begin(), more.end());
    assert(count_logged_starting("[a11y] cue your position preview start") == 2);
    const double restart = 1.0 + 0.1;
    assert(onsets_near(onsets(out),
        {kLead, 0.8 + kLead, restart + kLead, restart + 0.8 + kLead, restart + 1.6 + kLead}));
    assert(!f.match_cues.previewing());

    /* Another cue's preview stops the one playing. */
    assert(f.match_cues.preview("gap_warning", now));
    preview_frames(f, now, 0.5);
    assert(f.match_cues.preview("ledge_warning", now));
    assert(!f.engine.playing(f.match_cues.preview_voices().gap));
    preview_frames(f, now, 0.2);
    assert(f.engine.playing(f.match_cues.preview_voices().ledge_left));
}

void a_stopped_preview_ramps_out() {
    Fixture f;
    a11y::Clock::time_point now{};
    assert(f.match_cues.preview("gap_warning", now));
    std::vector<float> out = preview_frames(f, now, 1.0);
    const float before = out[out.size() - 2];
    const double loudest = peak_of(out, 0.5, 1.0);
    f.match_cues.stop_preview(now);
    assert(!f.match_cues.previewing());
    assert(!f.engine.playing(f.match_cues.preview_voices().gap));
    assert(count_logged_starting("[a11y] cue gap preview stop") == 1);
    std::vector<float> after = preview_frames(f, now, 0.1);
    /* No step past the tone's own at the stop, and silence past the ramp.
     * The hum moves about 0.15 of its peak in a sample at its steepest. */
    float steepest = std::fabs(after[0] - before);
    for (std::size_t frame = 1; frame < after.size() / 2; ++frame) {
        steepest = std::max(steepest, std::fabs(after[frame * 2] - after[(frame - 1) * 2]));
    }
    assert(steepest < loudest * 0.2);
    assert(peak_of(after, 0.01, 0.1) == 0.0);
    /* Stopping again, with nothing playing, does nothing. */
    s_lines.clear();
    f.match_cues.stop_preview(now);
    assert(s_lines.empty());
}

void a_preview_plays_on_through_the_port_menus_silence() {
    Fixture f;
    /* The gap warning sounding in a match as the port menu opens. */
    f.match_cues.tick(over_the_gap());
    assert(f.engine.playing(f.match_cues.gap_voice()));
    render(f.engine, 0.1f);
    a11y::Clock::time_point now{};
    assert(f.match_cues.preview("ledge_warning", now));
    std::vector<float> out = preview_frames(f, now, 2.0, true);
    /* The match's voices are silenced, the preview's play on to the end. */
    assert(!f.engine.playing(f.match_cues.gap_voice()));
    assert(!f.engine.playing(f.match_cues.your_voice()));
    assert(count_logged_starting("[a11y] cue gap stop") == 1);
    /* Past the match's last sound, the pulses after the preview's first:
     * three more on the left, four on the right. */
    std::vector<double> at = onsets(out);
    assert(std::count_if(at.begin(), at.end(), [](double s) { return s > 0.1; }) == 7);
    assert(!f.match_cues.previewing());
    assert(count_logged_starting("[a11y] cue ledge left preview stop") == 1);
    assert(count_logged_starting("[a11y] cue ledge right preview stop") == 1);
    /* A scene's entry silences the match alone too (CueSystem::scene_entered
     * calls silence): a preview started there plays. */
    assert(f.match_cues.preview("gap_warning", now));
    f.match_cues.silence();
    preview_frames(f, now, 0.2);
    assert(f.engine.playing(f.match_cues.preview_voices().gap));
}

void the_item_cues_register_in_their_places() {
    Fixture f;
    const auto& groups = f.model.groups();
    /* The frame both item cues share, after both: its switch shown, its
     * distances tuning values starting at the opponent's. */
    assert(groups[10].id == "item_cues" && groups[10].title == "Item cues");
    std::vector<std::string> keys;
    for (const a11y::NamedValue* named : groups[10].values) {
        keys.push_back(named->key);
    }
    assert((keys == std::vector<std::string>{"item_cues.relative", "item_cues.pitch_range",
                        "item_cues.side_distance", "item_cues.pan_floor",
                        "item_cues.height_distance", "item_cues.crossing_margin"}));
    const a11y::NamedValue* relative = f.model.find("item_cues.relative");
    assert(relative->kind == a11y::ValueKind::toggle && relative->shown);
    assert(relative->default_value == 1.0f && relative->label == "Items relative to you");
    for (const char* name :
        {"pitch_range", "side_distance", "pan_floor", "height_distance", "crossing_margin"})
    {
        const a11y::NamedValue* ours = f.model.find(std::string("item_cues.") + name);
        const a11y::NamedValue* theirs = f.model.find(std::string("opponent_position.") + name);
        /* The side distance alone is a setting, Items side distance. */
        assert(ours != nullptr && ours != theirs);
        assert(ours->shown == (std::string(name) == "side_distance"));
        assert(ours->default_value == theirs->default_value);
    }
    /* The item appearance cue after the wall cue, its pool and its
     * preview's twins. */
    assert(groups[11].id == "item_appearance" && groups[11].title == "Item appearance cue");
    keys.clear();
    for (const a11y::NamedValue* named : groups[11].values) {
        keys.push_back(named->key);
    }
    assert((keys == std::vector<std::string>{
                        "item_appearance.on", "item_appearance.volume", "item_appearance.boost"}));
    assert(f.model.find("item_appearance.boost")->default_value == 2.0f);
    assert(f.match_cues.appearance_voices().size() == a11y::OneShotPool::kSize);
    assert(f.match_cues.appearance_preview_voices().size() == a11y::OneShotPool::kSize);
    /* With no sound, no voices, and the rest of the cues as before. */
    a11y::CueEngine engine{a11y::CueEngineOptions{true, "", ""}};
    a11y::ValueModel model;
    a11y::CueSettings cues{model};
    s_lines.clear();
    a11y::MatchCues silent{cues, engine};
    assert(silent.appearance_voices().empty() && silent.appearance_preview_voices().empty());
    assert(count_logged_starting("[a11y] cue item appearance 1 refused: no sound") == 1);
    assert(silent.item_position_voices()[0] == -1 && silent.preview_voices().item_position == -1);
    assert(count_logged_starting("[a11y] cue item position refused: no sound") == 1);
    assert(count_logged_starting("[a11y] cue item position preview refused: no sound") == 1);
    assert(silent.gap_voice() >= 0);
    A11yMatchState match = match_with(1, 60.0f);
    silent.tick(match);
    match.item_count = 1;
    match.items[0] = item_at(0, -40.0f, 0.0f);
    silent.tick(match);
}

/* You at the centre, the opponent far off on the right, and these items
 * lying about. */
A11yMatchState match_with_items(std::vector<A11yMatchItem> items) {
    A11yMatchState match = match_with(1, 200.0f);
    match.item_count = static_cast<int>(items.size());
    match.items_in_match = match.item_count;
    std::copy(items.begin(), items.end(), match.items);
    return match;
}

void a_new_item_plays_where_it_came_in() {
    Fixture f;
    f.items_alone();
    /* GO, with an item already there: taken as seen, nothing played. */
    f.match_cues.tick(match_with_items({item_at(0, 30.0f, 0.0f)}));
    assert(count_logged_starting("[a11y] cue item appearance") == 0);
    assert(f.match_cues.items_appeared().empty());
    /* One new item on your left: one play, panned left at its place. */
    f.match_cues.tick(match_with_items({item_at(0, 30.0f, 0.0f), item_at(1, -40.0f, 0.0f)}));
    assert(
        f.match_cues.items_appeared().size() == 1 && f.match_cues.items_appeared()[0].serial == 1);
    assert(count_logged_starting(
               "[a11y] cue item appearance 1 play pan -0.46 pitch 1.00 gain 1.00") == 1);
    std::vector<float> out = render(f.engine, 0.3f);
    double left = 0.0;
    double right = 0.0;
    energy(out, 0.0, left, right);
    assert(left > right * 2.0);
    /* Played once: the next ticks list it and play nothing. */
    f.match_cues.tick(match_with_items({item_at(0, 30.0f, 0.0f), item_at(1, -38.0f, 0.0f)}));
    f.match_cues.tick(match_with_items({item_at(1, -38.0f, 0.0f)}));
    assert(f.match_cues.items_appeared().empty());
    assert(count_logged_starting("[a11y] cue item appearance") == 1);
    /* It sounds once and falls silent by itself. */
    out = render(f.engine, 0.3f);
    assert(peak_of(out, 0.0, 0.3) == 0.0);
    assert(!f.engine.playing(f.match_cues.appearance_voices()[0]));
}

void a_burst_plays_on_voices_of_its_own() {
    Fixture f;
    f.items_alone();
    f.match_cues.tick(match_with_items({}));
    /* A Party Ball's three: three plays at once, each on a voice of its
     * own, each at its place. */
    f.match_cues.tick(match_with_items(
        {item_at(3, -40.0f, 0.0f), item_at(4, 40.0f, 0.0f), item_at(5, 0.0f, 60.0f)}));
    assert(f.match_cues.items_appeared().size() == 3);
    assert(count_logged_starting("[a11y] cue item appearance 1 play pan -0.46 pitch 1.00") == 1);
    assert(count_logged_starting("[a11y] cue item appearance 2 play pan 0.46 pitch 1.00") == 1);
    assert(count_logged_starting("[a11y] cue item appearance 3 play pan 0.00 pitch 2.00") == 1);
    std::vector<double> at = onsets(render(f.engine, 0.3f));
    assert(at.size() == 1);
}

void the_appearance_cue_waits_out_a_pause() {
    Fixture f;
    f.items_alone();
    f.match_cues.tick(match_with_items({}));
    /* A one-shot sounding as the pause comes: stopped with the match's
     * other voices. */
    f.match_cues.tick(match_with_items({item_at(0, -40.0f, 0.0f)}));
    render(f.engine, 0.05f);
    A11yMatchState paused = match_with_items({item_at(0, -40.0f, 0.0f), item_at(1, 20.0f, 0.0f)});
    paused.paused = true;
    /* Training's item menu makes an item while it holds the match: found
     * on that tick, unplayed. */
    f.match_cues.tick(paused);
    assert(f.match_cues.items_appeared().size() == 1);
    assert(count_logged_starting("[a11y] cue item appearance") == 1);
    std::vector<float> out = render(f.engine, 0.2f);
    assert(peak_of(out, 0.01, 0.2) == 0.0);
    f.match_cues.tick(paused);
    /* The menu closes: played where it is then. */
    f.match_cues.tick(match_with_items({item_at(0, -40.0f, 0.0f), item_at(1, 40.0f, 0.0f)}));
    assert(count_logged_starting("[a11y] cue item appearance") == 2);
    assert(count_logged_starting("[a11y] cue item appearance 1 play pan 0.46") == 1);
}

void the_appearance_cue_is_silent_with_its_switch_off() {
    Fixture f;
    f.items_alone();
    f.model.set(*f.model.find("item_appearance.on"), 0.0f);
    f.cues.apply(f.engine);
    f.match_cues.tick(match_with_items({}));
    f.match_cues.tick(match_with_items({item_at(0, -40.0f, 0.0f)}));
    /* Played, as every voice plays with its cue turned down, and unheard;
     * the item is still new, for the announcement. */
    assert(f.match_cues.items_appeared().size() == 1);
    assert(peak_of(render(f.engine, 0.3f), 0.0, 0.3) == 0.0);
    /* Relative to you while you are out: nothing played at all. */
    A11yMatchState out = match_with_items({item_at(0, -40.0f, 0.0f), item_at(1, 10.0f, 0.0f)});
    out.you.out = true;
    s_lines.clear();
    f.match_cues.tick(out);
    assert(f.match_cues.items_appeared().size() == 1);
    assert(count_logged_starting("[a11y] cue item appearance") == 0);
}

void a_scene_forgets_the_items_seen() {
    Fixture f;
    f.items_alone();
    f.match_cues.tick(match_with_items({}));
    f.match_cues.tick(match_with_items({item_at(0, -40.0f, 0.0f)}));
    assert(f.engine.playing(f.match_cues.appearance_voices()[0]));
    /* The port menu's silence stops the one-shot and forgets nothing. */
    f.match_cues.silence();
    render(f.engine, 0.02f);
    assert(!f.engine.playing(f.match_cues.appearance_voices()[0]));
    f.match_cues.tick(match_with_items({item_at(0, -40.0f, 0.0f)}));
    assert(f.match_cues.items_appeared().empty());
    /* The next match counts its serials from 0 again, from its GO. */
    f.match_cues.scene_entered();
    f.match_cues.tick(match_with_items({}));
    f.match_cues.tick(match_with_items({item_at(0, 40.0f, 0.0f)}));
    assert(f.match_cues.items_appeared().size() == 1);
    assert(count_logged_starting("[a11y] cue item appearance") == 2);
}

void the_appearance_preview_plays_left_right_and_above() {
    Fixture f;
    every_switch_off(f);
    a11y::Clock::time_point now{};
    assert(f.match_cues.preview("item_appearance", now));
    std::vector<float> out = preview_frames(f, now, 2.0);
    /* Three plays 0.6 s apart, each after the lead-in. */
    constexpr double kLead = 0.012;
    assert(onsets_near(onsets(out), {kLead, 0.6 + kLead, 1.2 + kLead}));
    /* Each on the first voice, free again by the next. */
    assert(count_logged_starting("[a11y] cue item appearance preview 1 play pan -0.64") == 1);
    assert(count_logged_starting("[a11y] cue item appearance preview 1 play pan 0.64") == 1);
    assert(count_logged_starting("[a11y] cue item appearance preview 1 play pan 0.00") == 1);
    const std::vector<float> first(out.begin(), out.begin() + a11y::kCueRate * 2 / 2);
    double left = 0.0;
    double right = 0.0;
    energy(first, 0.0, left, right);
    assert(left > right * 2.0);
    /* It ends once the last has sounded, never touching a match voice. */
    assert(!f.match_cues.previewing());
    assert(count_logged_starting("[a11y] cue item appearance 1") == 0);
    /* Relative to you off: the stage's pans, left then right. */
    f.model.set(*f.model.find("item_cues.relative"), 0.0f);
    now += std::chrono::seconds(1);
    s_lines.clear();
    assert(f.match_cues.preview("item_appearance", now));
    preview_frames(f, now, 2.0);
    assert(count_logged_starting("[a11y] cue item appearance preview 1 play pan -0.35") == 1);
}

void the_item_position_cue_registers_after_the_appearance_cue() {
    Fixture f;
    const auto& groups = f.model.groups();
    assert(groups[12].id == "item_position" && groups[12].title == "Item's position cue");
    std::vector<std::string> keys;
    for (const a11y::NamedValue* named : groups[12].values) {
        keys.push_back(named->key);
    }
    assert((keys == std::vector<std::string>{"item_position.on", "item_position.volume",
                        "item_position.boost", "item_position.pitch_range",
                        "item_position.steady_interval", "item_position.reach_interval"}));
    /* Its pace and pitch range are tuning values. */
    for (const char* name : {"boost", "pitch_range", "steady_interval", "reach_interval"}) {
        assert(!f.model.find(std::string("item_position.") + name)->shown);
    }
    const a11y::ItemPositionMapping defaults;
    assert(f.model.find("item_position.pitch_range")->default_value ==
           f.model.find("item_cues.pitch_range")->default_value);
    const a11y::NamedValue* steady = f.model.find("item_position.steady_interval");
    const a11y::NamedValue* reach = f.model.find("item_position.reach_interval");
    assert(steady->default_value == defaults.steady_interval && steady->unit == "s");
    assert(reach->default_value == defaults.reach_interval && reach->unit == "s");
    assert(reach->min == a11y::MatchCues::kItemFastestInterval);
    assert(f.model.find("item_position.boost")->default_value == 1.0f);
    assert(f.match_cues.item_position_voices().size() == a11y::kTrackedItems);
    assert(f.match_cues.item_position_voices()[0] >= 0);
    assert(f.match_cues.preview_voices().item_position >= 0);
}

void the_item_position_cue_follows_the_nearest_loose_item() {
    Fixture f;
    f.item_position_alone();
    /* GO with a Food on your left: it starts at once, at the steady
     * pace. */
    f.match_cues.tick(match_with_items({item_at(0, -40.0f, 0.0f)}));
    const int voice = f.match_cues.item_position_voices()[0];
    assert(f.engine.playing(voice));
    assert(count_logged_starting("[a11y] cue item position start pan -0.46 pitch 1.00 gain 1.00 "
                                 "interval 0.500") == 1);
    std::vector<float> first = render(f.engine, 0.15f);
    /* Another comes in nearer, on your right: the voice moves there. */
    f.match_cues.tick(match_with_items({item_at(1, 20.0f, 0.0f), item_at(0, -40.0f, 0.0f)}));
    std::vector<float> second = render(f.engine, 0.7f);
    assert(count_logged_starting("[a11y] cue item position start") == 1);
    assert(count_logged_starting("[a11y] cue item position stop") == 0);
    std::vector<float> all = first;
    all.insert(all.end(), second.begin(), second.end());
    /* One pulse at the start and the next a steady interval later, none at
     * the change. */
    constexpr double kLead = 0.012;
    assert(onsets_near(onsets(all), {kLead, 0.5 + kLead}));
    double left = 0.0;
    double right = 0.0;
    energy(first, 0.0, left, right);
    assert(left > right * 2.0);
    energy(all, 0.4, left, right);
    assert(right > left * 2.0);
}

void within_reach_the_pulse_quickens() {
    Fixture f;
    f.item_position_alone();
    A11yMatchItem food = item_at(0, 10.0f, 0.0f);
    f.match_cues.tick(match_with_items({food}));
    render(f.engine, 0.35f);
    /* You turn to face it: within reach, logged, and pulsing at once and
     * then at the fast pace. */
    food.within_reach = true;
    f.match_cues.tick(match_with_items({food}));
    f.match_cues.tick(match_with_items({food}));
    assert(count_logged_starting("[a11y] cue item position within reach") == 1);
    std::vector<double> at = onsets(render(f.engine, 0.5f));
    assert(at.size() >= 3);
    assert(at[0] < 0.03);
    assert(std::fabs(at[1] - at[0] - 0.15) < 0.002 && std::fabs(at[2] - at[1] - 0.15) < 0.002);
    /* Turned away again. */
    food.within_reach = false;
    f.match_cues.tick(match_with_items({food}));
    assert(count_logged_starting("[a11y] cue item position out of reach") == 1);
    /* Picked up: no loose item left, the cue stops. */
    A11yMatchItem taken = food;
    taken.loose = false;
    taken.holder = 0;
    f.match_cues.tick(match_with_items({taken}));
    assert(!f.engine.playing(f.match_cues.item_position_voices()[0]));
    assert(count_logged_starting("[a11y] cue item position stop") == 1);
    /* The stop is no change of reach. */
    assert(count_logged_starting("[a11y] cue item position out of reach") == 1);
}

void the_item_position_cue_stops_for_a_pause_and_the_port_menu() {
    Fixture f;
    f.item_position_alone();
    const int voice = f.match_cues.item_position_voices()[0];
    f.match_cues.tick(match_with_items({item_at(0, 10.0f, 0.0f)}));
    assert(f.engine.playing(voice));
    A11yMatchState paused = match_with_items({item_at(0, 10.0f, 0.0f)});
    paused.paused = true;
    f.match_cues.tick(paused);
    assert(!f.engine.playing(voice));
    f.match_cues.tick(match_with_items({item_at(0, 10.0f, 0.0f)}));
    assert(f.engine.playing(voice));
    f.match_cues.silence();
    assert(!f.engine.playing(voice));
    assert(count_logged_starting("[a11y] cue item position stop") == 2);
    /* The scene's entry: the next match before its GO. */
    f.match_cues.scene_entered();
    A11yMatchState before = match_with_items({item_at(0, 10.0f, 0.0f)});
    before.you.can_move = false;
    f.match_cues.tick(before);
    assert(!f.engine.playing(voice));
}

void the_item_position_preview_quickens() {
    Fixture f;
    every_switch_off(f);
    a11y::Clock::time_point now{};
    assert(f.match_cues.preview("item_position", now));
    assert(count_logged_starting("[a11y] cue item position preview start pan 0.28 pitch 1.00 "
                                 "gain 1.00 interval 0.500") == 1);
    std::vector<float> out = preview_frames(f, now, 2.5);
    /* Three at the steady pace, then four within reach, a little to your
     * right. */
    constexpr double kLead = 0.012;
    assert(onsets_near(onsets(out),
        {kLead, 0.5 + kLead, 1.0 + kLead, 1.4 + kLead, 1.55 + kLead, 1.7 + kLead, 1.85 + kLead}));
    double left = 0.0;
    double right = 0.0;
    energy(out, 0.0, left, right);
    assert(right > left * 1.5);
    assert(!f.match_cues.previewing());
    assert(count_logged_starting("[a11y] cue item position preview stop") == 1);
    assert(count_logged_starting("[a11y] cue item position start") == 0);
    /* Relative to you off: where it is on the stage, right of centre. */
    f.model.set(*f.model.find("item_cues.relative"), 0.0f);
    now += std::chrono::seconds(1);
    s_lines.clear();
    assert(f.match_cues.preview("item_position", now));
    assert(count_logged_starting("[a11y] cue item position preview start pan 0.12 ") == 1);
}

}  // namespace

extern "C" void pc_log_line(const char* fmt, ...) {
    char line[1024];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(line, sizeof(line), fmt, ap);
    va_end(ap);
    s_lines.emplace_back(line);
}

/* No 50 ms of the stereo between from and to without sound: a looped
 * voice plays on with no gap, its loop's turns included. */
bool sounds_throughout(const std::vector<float>& stereo, double from, double to) {
    for (double at = from; at + 0.05 <= to + 1e-9; at += 0.05) {
        if (peak_of(stereo, at, at + 0.05) < 0.01) {
            return false;
        }
    }
    return true;
}

void the_platform_cue_registers_after_the_ledge_warning() {
    Fixture f;
    assert(f.match_cues.platform_voice() >= 0 && f.match_cues.preview_voices().platform >= 0);
    const auto& groups = f.model.groups();
    assert(groups[5].id == "platform_cue" && groups[5].title == "Platform cue");
    std::vector<std::string> keys;
    for (const a11y::NamedValue* named : groups[5].values) {
        keys.push_back(named->key);
    }
    assert((keys == std::vector<std::string>{"platform_cue.on", "platform_cue.volume",
                        "platform_cue.boost", "platform_cue.level"}));
    /* On by default; its level a tuning value. */
    assert(f.model.find("platform_cue.on")->default_value == 1.0f);
    assert(f.model.find("platform_cue.on")->description.starts_with("A quiet, hollow tone"));
    const a11y::PlatformMapping defaults;
    const a11y::NamedValue* level = f.model.find("platform_cue.level");
    assert(!level->shown && level->unit == "%");
    assert(level->default_value == std::round(defaults.level * 100.0f));
    assert(!f.model.find("platform_cue.boost")->shown);
}

/* You standing on Battlefield's left platform, a floor with the platform
 * flag (line 2 as measured), or on the main floor below it (line 1). */
A11yMatchState standing_on(bool platform) {
    A11yMatchState match = match_with(1, 60.0f);
    match.you = fighter(0, -40.0f, platform ? 27.2f : 0.0f);
    match.below.found = true;
    match.below.line = platform ? 2 : 1;
    match.below.y = match.you.y;
    match.below.platform = platform;
    return match;
}

void the_platform_cue_sounds_on_a_platform_and_stops_as_you_drop() {
    Fixture f;
    f.model.set(*f.model.find("your_position.on"), 0.0f);
    f.model.set(*f.model.find("opponent_position.on"), 0.0f);
    f.cues.apply(f.engine);
    const int voice = f.match_cues.platform_voice();
    f.match_cues.tick(standing_on(false));
    assert(!f.engine.playing(voice));
    f.match_cues.tick(standing_on(true));
    assert(f.engine.playing(voice));
    assert(count_logged_starting("[a11y] cue platform start pan 0.00 pitch 1.00 gain 0.50") == 1);
    /* Standing on: one steady sound, centred, across many turns of its
     * loop. */
    f.match_cues.tick(standing_on(true));
    assert(count_logged_starting("[a11y] cue platform start") == 1);
    std::vector<float> out = render(f.engine, 0.6f);
    assert(sounds_throughout(out, 0.05, 0.6));
    double left = 0.0;
    double right = 0.0;
    energy(out, 0.05, left, right);
    assert(left > 0.0 && std::fabs(left - right) < left * 1e-3);
    /* A down press drops through: in the air, silent on that tick. */
    A11yMatchState dropping = standing_on(true);
    dropping.you.airborne = true;
    dropping.you.y = 25.0f;
    dropping.below.line = 1;
    dropping.below.y = 0.0f;
    dropping.below.platform = false;
    f.match_cues.tick(dropping);
    assert(!f.engine.playing(voice));
    assert(count_logged_starting("[a11y] cue platform stop") == 1);
    /* Landed on the main floor: still silent. */
    f.match_cues.tick(standing_on(false));
    assert(!f.engine.playing(voice));
    assert(count_logged_starting("[a11y] cue platform start") == 1);
    /* Its level follows its tuning value. */
    f.model.set(*f.model.find("platform_cue.level"), 30.0f);
    f.match_cues.tick(standing_on(true));
    assert(count_logged_starting("[a11y] cue platform start pan 0.00 pitch 1.00 gain 0.30") == 1);
    /* The port menu's silence stops it; the next tick starts it again. */
    f.match_cues.silence();
    assert(!f.engine.playing(voice));
    f.match_cues.tick(standing_on(true));
    assert(f.engine.playing(voice));
}

void the_platform_preview_plays_steadily() {
    Fixture f;
    every_switch_off(f);
    a11y::Clock::time_point now{};
    assert(f.match_cues.preview("platform_cue", now));
    assert(count_logged_starting(
               "[a11y] cue platform preview start pan 0.00 pitch 1.00 gain 0.50") == 1);
    std::vector<float> out = preview_frames(f, now, 2.5);
    /* Sound from the start to about two seconds, then silence. */
    assert(sounds_throughout(out, 0.05, a11y::kPreviewSeconds - 0.05));
    assert(peak_of(out, a11y::kPreviewSeconds + 0.1, 2.5) < 1e-4);
    double left = 0.0;
    double right = 0.0;
    energy(out, 0.0, left, right);
    assert(left > 0.0 && std::fabs(left - right) < left * 1e-3);
    assert(!f.match_cues.previewing() && !f.engine.playing(f.match_cues.preview_voices().platform));
    assert(count_logged_starting("[a11y] cue platform preview stop") == 1);
    assert(count_logged_starting("[a11y] cue platform start") == 0);
}

void the_above_cues_register_after_the_platform_cue() {
    Fixture f;
    assert(f.match_cues.platform_above_voice() >= 0 && f.match_cues.ceiling_voice() >= 0);
    assert(f.match_cues.preview_voices().platform_above >= 0);
    assert(f.match_cues.preview_voices().ceiling >= 0);
    const auto& groups = f.model.groups();
    const a11y::AboveMapping defaults;
    struct Expected {
        std::size_t group;
        const char* id;
        const char* title;
        const char* starts;
        a11y::AboveCueMapping mapping;
        float boost;
    };
    for (const Expected& cue : {Expected{6, "platform_above_cue", "Platform-above cue",
                                    "The platform cue's tone, higher", defaults.platform, 1.0f},
             Expected{7, "ceiling_cue", "Ceiling cue", "A deep rumble", defaults.ceiling, 2.3f}})
    {
        assert(groups[cue.group].id == cue.id && groups[cue.group].title == cue.title);
        const std::string id = cue.id;
        std::vector<std::string> keys;
        for (const a11y::NamedValue* named : groups[cue.group].values) {
            keys.push_back(named->key);
        }
        assert((keys == std::vector<std::string>{id + ".on", id + ".volume", id + ".boost",
                            id + ".range", id + ".level_floor"}));
        /* On by default; its range and level floor tuning values. */
        assert(f.model.find(id + ".on")->default_value == 1.0f);
        assert(f.model.find(id + ".on")->description.starts_with(cue.starts));
        assert(f.model.find(id + ".boost")->default_value == cue.boost);
        const a11y::NamedValue* range = f.model.find(id + ".range");
        assert(!range->shown && range->unit == "units");
        assert(range->default_value == cue.mapping.range);
        const a11y::NamedValue* floor = f.model.find(id + ".level_floor");
        assert(!floor->shown && floor->unit == "%");
        assert(floor->default_value == std::round(cue.mapping.level_floor * 100.0f));
        assert(!f.model.find(id + ".boost")->shown);
    }
    /* The hold both share, a tuning value of its own group after them. */
    assert(groups[8].id == "above_cues" && groups[8].values.size() == 1);
    const a11y::NamedValue* hold = f.model.find("above_cues.hold");
    assert(!hold->shown && hold->unit == "ticks");
    assert(hold->default_value == static_cast<float>(defaults.hold_ticks));
}

/* You on Battlefield's main floor under its top platform, 54.4 up, or on
 * Yoshi's Island under its blocks, 34 up. */
A11yMatchState with_above(A11yAboveKind kind, float y) {
    A11yMatchState match = match_with(1, 60.0f);
    match.below = A11yFloorBelow{true, 1, 0.0f};
    match.above.kind = kind;
    match.above.line = kind == A11Y_ABOVE_FLOOR ? 3 : 23;
    match.above.platform = kind == A11Y_ABOVE_FLOOR;
    match.above.y = y;
    match.above.rise = kind == A11Y_ABOVE_FLOOR ? y : y - 15.0f;
    return match;
}

void the_above_cues_sound_for_their_own_kind_and_give_way() {
    Fixture f;
    const int platform = f.match_cues.platform_above_voice();
    const int ceiling = f.match_cues.ceiling_voice();
    f.model.set(*f.model.find("above_cues.hold"), 1.0f);
    f.match_cues.tick(with_above(A11Y_ABOVE_FLOOR, 54.4f));
    assert(f.engine.playing(platform) && !f.engine.playing(ceiling));
    assert(count_logged_starting("[a11y] cue platform above start pan 0.00 pitch 1.00 gain 0.27") ==
           1);
    /* A ceiling the next tick: the platform-above cue stops at once, and
     * the ceiling cue starts. */
    f.match_cues.tick(with_above(A11Y_ABOVE_CEILING, 34.0f));
    assert(!f.engine.playing(platform) && f.engine.playing(ceiling));
    assert(count_logged_starting("[a11y] cue platform above stop") == 1);
    assert(count_logged_starting("[a11y] cue ceiling start pan 0.00 pitch 1.00 gain 0.55") == 1);
    /* Gone: the hold keeps it a tick, then it stops. */
    A11yMatchState clear = match_with(1, 60.0f);
    clear.below = A11yFloorBelow{true, 1, 0.0f};
    f.match_cues.tick(clear);
    assert(f.engine.playing(ceiling));
    f.match_cues.tick(clear);
    assert(!f.engine.playing(ceiling));
    assert(count_logged_starting("[a11y] cue ceiling stop") == 1);
    /* Out of its range: silent. */
    f.model.set(*f.model.find("ceiling_cue.range"), 30.0f);
    f.match_cues.tick(with_above(A11Y_ABOVE_CEILING, 34.0f));
    assert(!f.engine.playing(ceiling));
    /* The port menu's silence stops it and forgets the hold. */
    f.match_cues.tick(with_above(A11Y_ABOVE_FLOOR, 54.4f));
    assert(f.engine.playing(platform));
    f.match_cues.silence();
    assert(!f.engine.playing(platform));
    f.match_cues.tick(clear);
    assert(!f.engine.playing(platform));
}

void the_above_previews_rise_to_full() {
    for (const char* id : {"platform_above_cue", "ceiling_cue"}) {
        const std::string voice = std::string(id) == "ceiling_cue" ? "ceiling" : "platform above";
        Fixture f;
        every_switch_off(f);
        a11y::Clock::time_point now{};
        assert(f.match_cues.preview(id, now));
        assert(count_logged_starting(
                   "[a11y] cue " + voice + " preview start pan 0.00 pitch 1.00 gain 0.20") == 1);
        std::vector<float> out = preview_frames(f, now, 2.6);
        /* One sound to about two seconds, louder as it goes, then silence. */
        assert(sounds_throughout(out, 0.05, a11y::kPreviewSeconds - 0.05));
        double before = 0.0;
        for (double at : {0.1, 0.7, 1.3, 1.85}) {
            double left = 0.0;
            double right = 0.0;
            std::vector<float> window(
                out.begin() + static_cast<std::ptrdiff_t>(at * a11y::kCueRate) * 2,
                out.begin() + static_cast<std::ptrdiff_t>((at + 0.1) * a11y::kCueRate) * 2);
            energy(window, 0.0, left, right);
            assert(left > before);
            before = left;
        }
        assert(peak_of(out, a11y::kPreviewSeconds + 0.1, 2.6) < 1e-4);
        double left = 0.0;
        double right = 0.0;
        energy(out, 0.0, left, right);
        assert(left > 0.0 && std::fabs(left - right) < left * 1e-3);
        assert(!f.match_cues.previewing());
        assert(count_logged_starting("[a11y] cue " + voice + " preview stop") == 1);
        assert(count_logged_starting("[a11y] cue " + voice + " start") == 0);
    }
}

void the_wall_cue_registers_after_the_above_cues_hold() {
    Fixture f;
    assert(f.match_cues.wall_left_voice() >= 0 && f.match_cues.wall_right_voice() >= 0);
    assert(f.match_cues.preview_voices().wall_left >= 0);
    assert(f.match_cues.preview_voices().wall_right >= 0);
    const auto& groups = f.model.groups();
    assert(groups[9].id == "wall_cue" && groups[9].title == "Wall cue");
    std::vector<std::string> keys;
    for (const a11y::NamedValue* named : groups[9].values) {
        keys.push_back(named->key);
    }
    assert((keys == std::vector<std::string>{"wall_cue.on", "wall_cue.volume", "wall_cue.boost",
                        "wall_cue.range", "wall_cue.pan_floor", "wall_cue.level_floor",
                        "wall_cue.release_margin"}));
    /* On by default; its range, pan floor and level floor tuning values. */
    assert(f.model.find("wall_cue.on")->default_value == 1.0f);
    assert(f.model.find("wall_cue.on")->description.starts_with("A steady hiss"));
    /* The hiss reads louder than the other cues, so its boost lowers it,
     * which the boost's range allows. */
    const a11y::NamedValue* boost = f.model.find("wall_cue.boost");
    assert(boost->default_value < 1.0f && boost->default_value >= a11y::kLeastBoost);
    const a11y::WallMapping defaults;
    const a11y::NamedValue* range = f.model.find("wall_cue.range");
    assert(range->unit == "units" && range->default_value == defaults.range);
    assert(f.model.find("wall_cue.pan_floor")->default_value == defaults.pan_floor);
    const a11y::NamedValue* floor = f.model.find("wall_cue.level_floor");
    assert(floor->unit == "%" && floor->default_value == std::round(defaults.level_floor * 100.0f));
    for (const char* name : {"boost", "range", "pan_floor", "level_floor"}) {
        assert(!f.model.find(std::string("wall_cue.") + name)->shown);
    }
    /* Every voice found room in the engine, the wall's and their twins the
     * last of it. */
    a11y::CueEngine engine{a11y::CueEngineOptions{true, "", ""}};
    a11y::ValueModel model;
    a11y::CueSettings cues{model};
    s_lines.clear();
    a11y::MatchCues all{cues, engine, test_sounds()};
    assert(count_logged_starting("[a11y] cue ") == 0);
}

/* The four looped cues' files missing: each voice refused for its empty
 * sound, so those cues stay silent and the rest play on. */
void a_missing_loop_leaves_its_cue_silent() {
    a11y::CueEngine engine{a11y::CueEngineOptions{true, "", ""}};
    a11y::ValueModel model;
    a11y::CueSettings cues{model};
    a11y::MatchCueSounds sounds = test_sounds();
    sounds.platform = {};
    sounds.platform_above = {};
    sounds.ceiling = {};
    sounds.wall = {};
    s_lines.clear();
    a11y::MatchCues match_cues{cues, engine, std::move(sounds)};
    cues.apply(engine);
    assert(match_cues.platform_voice() < 0 && match_cues.platform_above_voice() < 0);
    assert(match_cues.ceiling_voice() < 0 && match_cues.wall_left_voice() < 0);
    assert(match_cues.wall_right_voice() < 0);
    assert(count_logged_starting("[a11y] cue platform refused: no sound") == 1);
    assert(count_logged_starting("[a11y] cue wall right refused: no sound") == 1);
    match_cues.tick(standing_on(true));
    assert(engine.playing(match_cues.your_voice()));
}

/* You on the main floor with a wall this far to your left and, unless
 * negative, one this far to your right. */
A11yMatchState between_walls(float left, float right) {
    A11yMatchState match = match_with(1, 60.0f);
    match.below = A11yFloorBelow{true, 1, 0.0f};
    match.wall_left = A11yWall{true, 48, left, -left - 5.0f, 5.0f};
    match.wall_right.line = -1;
    if (right >= 0.0f) {
        match.wall_right = A11yWall{true, 30, right, right + 5.0f, 5.0f};
    }
    return match;
}

/* How alike the two channels are from a second onwards: 1 for the same
 * signal, near 0 for unrelated ones. */
double channel_likeness(const std::vector<float>& stereo, double from) {
    double both = 0.0;
    double left = 0.0;
    double right = 0.0;
    energy(stereo, from, left, right);
    for (std::size_t frame = static_cast<std::size_t>(from * a11y::kCueRate);
        frame < stereo.size() / 2; ++frame)
    {
        both += static_cast<double>(stereo[frame * 2]) * stereo[frame * 2 + 1];
    }
    return std::fabs(both) / std::sqrt(left * right);
}

void the_wall_cue_sounds_on_each_side_as_two_sounds() {
    Fixture f;
    f.model.set(*f.model.find("your_position.on"), 0.0f);
    f.model.set(*f.model.find("opponent_position.on"), 0.0f);
    f.cues.apply(f.engine);
    const int left = f.match_cues.wall_left_voice();
    const int right = f.match_cues.wall_right_voice();
    /* The distances follow the settings' defaults, so tuning them by ear
     * leaves the test standing. */
    const float range = f.model.find("wall_cue.range")->default_value;
    const float margin = f.model.find("wall_cue.release_margin")->default_value;
    /* Halfway into the range on the left. */
    f.match_cues.tick(between_walls(range / 2.0f, -1.0f));
    assert(f.engine.playing(left) && !f.engine.playing(right));
    assert(count_logged_starting("[a11y] cue wall left start pan -0.55 pitch 1.00 gain 0.65") == 1);
    /* Nearer: only its targets change. */
    f.match_cues.tick(between_walls(5.0f, -1.0f));
    assert(count_logged_starting("[a11y] cue wall left start") == 1);
    std::vector<float> out = render(f.engine, 0.4f);
    assert(sounds_throughout(out, 0.05, 0.4));
    double l = 0.0;
    double r = 0.0;
    energy(out, 0.05, l, r);
    assert(l > r * 1.2);
    /* Past the range and its release margin: it stops. */
    f.match_cues.tick(between_walls(range + margin + 10.0f, -1.0f));
    assert(!f.engine.playing(left));
    assert(count_logged_starting("[a11y] cue wall left stop") == 1);
    render(f.engine, 0.1f);
    /* Between two walls at the range, both started on one tick, each fully
     * to its side: both sound at once, the right half its loop in, so the
     * two sides are two sounds rather than one in the middle. */
    f.match_cues.tick(between_walls(range, range));
    assert(f.engine.playing(left) && f.engine.playing(right));
    out = render(f.engine, 0.5f);
    energy(out, 0.05, l, r);
    assert(l > 0.0 && std::fabs(l - r) < l * 0.2);
    assert(channel_likeness(out, 0.05) < 0.2);
    /* Grabbing a ledge stops both. */
    A11yMatchState hanging = between_walls(4.0f, -1.0f);
    hanging.you.airborne = true;
    hanging.you.on_ledge = true;
    f.match_cues.tick(hanging);
    assert(!f.engine.playing(left) && !f.engine.playing(right));
    /* The port menu's silence stops them too; the next tick starts again. */
    f.match_cues.tick(between_walls(4.0f, -1.0f));
    assert(f.engine.playing(left));
    f.match_cues.silence();
    assert(!f.engine.playing(left));
    f.match_cues.tick(between_walls(4.0f, -1.0f));
    assert(f.engine.playing(left));
}

void the_wall_preview_nears_on_the_left_then_the_right() {
    Fixture f;
    every_switch_off(f);
    a11y::Clock::time_point now{};
    assert(f.match_cues.preview("wall_cue", now));
    assert(count_logged_starting("[a11y] cue wall left preview start pan -1.00 pitch 1.00 "
                                 "gain 0.30") == 1);
    std::vector<float> out = preview_frames(f, now, 2.5);
    /* The left side, a pause, then the right, each side louder as it
     * goes, then silence. */
    const double side = a11y::kWallPreviewSide;
    const double right_from = side + a11y::kWallPreviewPause;
    assert(sounds_throughout(out, 0.05, side - 0.05));
    assert(peak_of(out, side + 0.05, right_from - 0.02) < 1e-4);
    assert(sounds_throughout(out, right_from + 0.05, right_from + side - 0.05));
    assert(peak_of(out, right_from + side + 0.1, 2.5) < 1e-4);
    assert(peak_of(out, side - 0.15, side - 0.05) > peak_of(out, 0.05, 0.15));
    double left = 0.0;
    double right = 0.0;
    const std::vector<float> first(
        out.begin(), out.begin() + static_cast<std::ptrdiff_t>(side * a11y::kCueRate) * 2);
    energy(first, 0.0, left, right);
    assert(left > right * 1.2);
    energy(out, right_from, left, right);
    assert(right > left * 1.2);
    assert(!f.match_cues.previewing());
    assert(count_logged_starting("[a11y] cue wall left preview stop") == 1);
    assert(count_logged_starting("[a11y] cue wall right preview stop") == 1);
    assert(count_logged_starting("[a11y] cue wall left start") == 0);
}

int main() {
    both_cues_register_and_fit();
    the_gap_warning_registers_after_the_position_cues();
    the_menus_rows_are_the_specs_rows();
    the_gap_warning_starts_holds_and_stops();
    the_gap_tone_loops_without_a_seam();
    the_ledge_warning_registers_after_the_gap_warning();
    the_platform_cue_registers_after_the_ledge_warning();
    the_platform_cue_sounds_on_a_platform_and_stops_as_you_drop();
    the_platform_preview_plays_steadily();
    the_above_cues_register_after_the_platform_cue();
    the_above_cues_sound_for_their_own_kind_and_give_way();
    the_above_previews_rise_to_full();
    the_wall_cue_registers_after_the_above_cues_hold();
    a_missing_loop_leaves_its_cue_silent();
    the_wall_cue_sounds_on_each_side_as_two_sounds();
    the_wall_preview_nears_on_the_left_then_the_right();
    the_item_cues_register_in_their_places();
    a_new_item_plays_where_it_came_in();
    a_burst_plays_on_voices_of_its_own();
    the_appearance_cue_waits_out_a_pause();
    the_appearance_cue_is_silent_with_its_switch_off();
    a_scene_forgets_the_items_seen();
    the_appearance_preview_plays_left_right_and_above();
    the_item_position_cue_registers_after_the_appearance_cue();
    the_item_position_cue_follows_the_nearest_loose_item();
    within_reach_the_pulse_quickens();
    the_item_position_cue_stops_for_a_pause_and_the_port_menu();
    the_item_position_preview_quickens();
    the_ledge_warning_starts_on_each_side_and_stops();
    the_ledge_pulse_sounds_on_its_side_five_times_a_second();
    a_change_of_opponent_moves_the_voice_without_restarting_it();
    the_opponent_cue_stops_while_knocked_out_and_comes_back();
    one_switch_frames_both_pans();
    the_opponent_cue_follows_you_when_relative();
    silence_stops_every_voice_and_the_next_tick_starts_afresh();
    a_preview_sounds_with_every_switch_off();
    a_preview_is_silent_at_a_volume_of_0();
    a_second_preview_restarts_it();
    a_stopped_preview_ramps_out();
    a_preview_plays_on_through_the_port_menus_silence();
    std::cout << "match_cues: all tests passed\n";
    return 0;
}
