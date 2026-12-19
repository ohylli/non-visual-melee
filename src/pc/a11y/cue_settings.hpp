/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The cues' part of the accessibility settings (primer docs/a11y/cues.md,
 * "The cues' values"): the values every cue shares, those each cue has (its
 * switch, volume and boost), and how they reach the cue engine's volume
 * chain. A cue registers its own group through add_cue, adds its mapping
 * values to that group as tuning values, and reads them all through typed
 * handles. Game thread only. */
#pragma once
#include "cue_engine.hpp"
#include "value_model.hpp"
#include <string>
#include <vector>

namespace a11y {

/* The smallest boost a cue setting offers: a cue can be lowered, never
 * silenced, which is its switch's and volume's. */
inline constexpr float kLeastBoost = 0.1f;

/* The values every cue has, which make its level in the volume chain. */
struct CueValues {
    int cue; /* the cue's number in the engine, for its VoiceSpec */
    Switch on;
    Number volume; /* 0 to 100% */
    Number boost;  /* a factor, kLeastBoost to CueEngine::kMostBoost */

    CueLevel level() const;
};

/* A registered cue: its own group, for its mapping values, and its shared
 * values. */
struct CueGroup {
    ValueGroup group;
    CueValues values;
};

class CueSettings {
public:
    /* Registers the values for all cues, both shown: the switch, on the
     * top level, then the row opening Cue settings, the submenu that holds
     * the cue volume and a submenu for each cue. */
    explicit CueSettings(ValueModel& model);

    /* Registers a cue's group, titled as the file heads it and the menus
     * name it ("Your position cue"), with its switch, described by what the
     * cue does, its volume and the boost it starts with, and gives it the
     * next cue number. The group has a submenu of its own in Cue settings,
     * named by the title and described as the switch is, so a value the cue
     * shows lands there too. In it the switch keeps the cue's title, then
     * Volume and an action, Preview, whose group is the cue's id; the boost
     * is a tuning value. */
    CueGroup add_cue(const std::string& id, const std::string& title,
        const std::string& description, float default_boost);
    /* The same, in a submenu several cues share (add_cue_menu): its rows
     * keep the cue's name ("Item appearance cue volume"), since the submenu
     * holds more than one cue. */
    CueGroup add_cue(const std::string& id, const std::string& title,
        const std::string& description, float default_boost, const NamedMenu& shared);
    /* Registers a group for values several cues share, with a submenu in
     * Cue settings for those cues: its rows go into it, and so do the cues
     * given its menu(). */
    ValueGroup add_cue_menu(
        const std::string& id, const std::string& title, const std::string& description);
    /* Registers a group for values several cues share, with no cue of its
     * own: no switch, volume or cue number. Its rows go into Cue settings
     * itself, after the submenus registered before it. */
    ValueGroup add_shared(const std::string& id, const std::string& title);

    /* Every level into the engine: once the settings are first read. */
    void apply(CueEngine& engine) const;
    /* Only the levels that these changed values make up. */
    void apply(CueEngine& engine, const std::vector<const NamedValue*>& changed) const;

    /* Whether Accessibility lets the cues sound (Switches::cues_allowed):
     * off mutes the mix whatever the Cues switch says, which keeps its
     * value. Call apply afterwards. */
    void set_allowed(bool allowed) { m_allowed = allowed; }

    CueLevel mix_level() const;
    const std::vector<CueValues>& cues() const { return m_cues; }
    /* Cue settings. */
    const NamedMenu& menu() const { return m_menu; }

private:
    CueGroup register_cue(ValueGroup group, const std::string& title,
        const std::string& description, float default_boost, bool own_menu);

    ValueModel& m_model;
    Switch m_on;
    const NamedMenu& m_menu;
    Number m_volume;
    /* The Ear delay, a tuning value: a share of the game's own delay, which
     * the game's sounds and the cues both take (ear_delay.hpp). */
    Number m_ear_delay;
    bool m_allowed = true;
    std::vector<CueValues> m_cues;
};

}  // namespace a11y
