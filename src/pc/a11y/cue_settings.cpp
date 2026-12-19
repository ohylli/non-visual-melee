/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "cue_settings.hpp"
#include "ear_delay.hpp"
#include <algorithm>
#include <cctype>

namespace a11y {
namespace {

constexpr const char* kGroup = "cues";

/* "Gap warning" as it reads after a word: "gap warning". */
std::string lowered_first(std::string title) {
    if (!title.empty()) {
        title[0] = static_cast<char>(std::tolower(static_cast<unsigned char>(title[0])));
    }
    return title;
}

/* A cue's title as it reads inside a sentence: "the gap warning", but
 * "your position cue". */
std::string in_sentence(const std::string& title) {
    std::string name = lowered_first(title);
    return name.starts_with("your ") ? name : "the " + name;
}

bool touches(const std::vector<const NamedValue*>& changed, const NamedValue& named) {
    return std::find(changed.begin(), changed.end(), &named) != changed.end();
}

}  // namespace

CueLevel CueValues::level() const {
    return CueLevel{on.on(), volume.value() / 100.0f, boost.value()};
}

CueSettings::CueSettings(ValueModel& model)
    : m_model(model),
      m_on(model.group(kGroup, "All cues")
              .add_switch(SwitchSpec{"on", "Cues", "Turns every cue on or off.", true, true})),
      m_menu(model.group(kGroup, "All cues")
              .add_menu(MenuSpec{"settings", "Cue settings",
                  "Cue volume, and each cue's switch, volume, preview and other settings."})),
      m_volume(model.group(kGroup, "All cues")
              .in(&m_menu)
              .add_number(NumberSpec{"volume", "Cue volume",
                  "The loudness of all cues together, under the master volume; the game's "
                  "sound effect and music volumes leave cues alone.",
                  "%", 100.0f, 0.0f, 100.0f, 5.0f, true})),
      m_ear_delay(model.group(kGroup, "All cues")
              .add_number(NumberSpec{"ear_delay", "Ear delay",
                  "How much later the ear further from a sound to one side hears it, for the "
                  "cues and the game's own sounds alike: 100 is the game's own delay, about a "
                  "millisecond fully to one side, and 0 none. Heard best on headphones.",
                  "%", 100.0f, 0.0f, kMostEarDelayScale * 100.0f, 10.0f})) {}

ValueGroup CueSettings::add_shared(const std::string& id, const std::string& title) {
    return m_model.group(id, title).in(&m_menu);
}

CueGroup CueSettings::add_cue(const std::string& id, const std::string& title,
    const std::string& description, float default_boost) {
    ValueGroup group = m_model.group(id, title).in(&m_menu);
    const NamedMenu& own = group.add_menu(MenuSpec{"settings", title, description});
    return register_cue(group.in(&own), title, description, default_boost, true);
}

CueGroup CueSettings::add_cue(const std::string& id, const std::string& title,
    const std::string& description, float default_boost, const NamedMenu& shared) {
    return register_cue(
        m_model.group(id, title).in(&shared), title, description, default_boost, false);
}

ValueGroup CueSettings::add_cue_menu(
    const std::string& id, const std::string& title, const std::string& description) {
    ValueGroup group = m_model.group(id, title).in(&m_menu);
    return group.in(&group.add_menu(MenuSpec{"settings", title, description}));
}

/* In a submenu of its own the submenu's title names the cue, so the rows
 * after the switch go without it: "Volume", "Preview". */
CueGroup CueSettings::register_cue(ValueGroup group, const std::string& title,
    const std::string& description, float default_boost, bool own_menu) {
    std::string name = in_sentence(title);
    /* Its three rows in the menus: the switch, the volume and Preview. */
    Switch on = group.add_switch(SwitchSpec{"on", title, description, true, true});
    Number volume = group.add_number(NumberSpec{"volume", own_menu ? "Volume" : title + " volume",
        "The loudness of " + name + ", under the cue volume.", "%", 100.0f, 0.0f, 100.0f, 5.0f,
        true});
    group.add_action(ActionSpec{"preview", own_menu ? "Preview" : "Preview " + lowered_first(title),
        "Plays a short sample of " + name + ", as it sounds in a match."});
    /* Below 1 too: a sound that reads louder than the others at the same
     * volume is lowered, so its volume row still runs its whole range. */
    std::string lifts = "Lifts or lowers " + name +
                        " under its volume, so it sits level with the other "
                        "cues at the same volume.";
    Number boost = group.add_number(NumberSpec{"boost", title + " boost", lifts, "times",
        default_boost, kLeastBoost, CueEngine::kMostBoost, 0.1f});
    CueValues values{static_cast<int>(m_cues.size()), on, volume, boost};
    m_cues.push_back(values);
    return CueGroup{group, values};
}

CueLevel CueSettings::mix_level() const {
    return CueLevel{m_allowed && m_on.on(), m_volume.value() / 100.0f, 1.0f};
}

void CueSettings::apply(CueEngine& engine) const {
    set_ear_delay_scale(m_ear_delay.value() / 100.0f);
    engine.set_mix_level(mix_level());
    for (const CueValues& cue : m_cues) {
        engine.set_cue_level(cue.cue, cue.level());
    }
}

void CueSettings::apply(CueEngine& engine, const std::vector<const NamedValue*>& changed) const {
    if (touches(changed, m_ear_delay.named())) {
        set_ear_delay_scale(m_ear_delay.value() / 100.0f);
    }
    if (touches(changed, m_on.named()) || touches(changed, m_volume.named())) {
        engine.set_mix_level(mix_level());
    }
    for (const CueValues& cue : m_cues) {
        if (touches(changed, cue.on.named()) || touches(changed, cue.volume.named()) ||
            touches(changed, cue.boost.named()))
        {
            engine.set_cue_level(cue.cue, cue.level());
        }
    }
}

}  // namespace a11y
