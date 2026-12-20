#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
r"""Run the drive scripts of a verify level side by side and report each.

Windows only. Runs drive.py and drive_net.py runs at the same time, each
with its own transcript, shader cache slot (drive.py --cache-slot) and UDP
ports, and prints one line per run as it ends, the whole set's time, and
the failure lines of each run that failed. Exits 1 if any run failed.

  python tools/a11y/run_level.py menus
  python tools/a11y/run_level.py online [--base-b ../melee-pc-base/build]
  python tools/a11y/run_level.py css_steps sss_hover

Arguments are groups or script names, run in that order, a group's runs
side by side, the longest first by their last passing times, kept in
times.json beside the transcripts:

  menus   the menu drive scripts (MENUS), the launcher's six (two on
          canned release lists) and the port menu's three among them; the
          match announcements' scripts run by name. memcard_corrupted runs memcard_create.drive first
          and takes the save it makes, corrupted; challenger runs
          make_save.py first for a save that brings Jigglypuff,
          rumble_names for a save with ten names,
          event_match_records for a save with events cleared, and
          css_multi_man_records for a save with 10-Man and 100-Man
          cleared
  online  css_net.drive at delay 0, delay 10 and over a 100 ms slow link,
          results_net.drive, match_net.drive and match_items_net.drive
          (--muted), lan_lobby.drive
          (--lan), direct_call.drive, and direct_back.drive and
          direct_lost.drive (--direct), the last two one after the other
          since both use the ports the router forwards (with --base-b,
          drive_net.py sets the maintainer's recent opponents aside
          around each, and direct_call, the fork's game alone, is left
          out)
  NAME    an online run by its name (css_net-delay0, css_net-delay10,
          css_net-slow, results_net, match_net, match_items_net, lan_lobby,
          direct_back, direct_lost), else tools/a11y/NAME.drive through drive.py; the
          names given in a row run side by side

  python tools/a11y/run_level.py lan_lobby --base-b ../melee-pc-base/build

--jobs caps how many games run at once (default 8); a drive_net.py run
counts two. The environment passes through, so MELEE_A11Y_CUES=1 in front
runs every script with cues on.

Transcripts go to build/drive/level: NAME.log for drive.py, a directory
NAME for drive_net.py.
"""
import argparse
import glob
import json
import math
import os
import re
import subprocess
import sys
import threading
import time

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))

MENUS = ["rules_switches", "tree_walk", "css_rules", "css_setup", "rules_screens", "sss_steps",
         "sss_skipped", "sss_glide_pick", "leaf_screens", "sss_hover", "css_classic", "css_training",
         "css_coins", "css_slots", "css_portraits", "css_steps", "results", "results_no_contest", "results_cpu4",
         "results_teams", "training_menu", "launcher_home",
         "launcher_settings", "launcher_a11y", "launcher_voices", "launcher_update",
         "launcher_up_to_date", "port_menu", "port_menu_a11y",
         "port_menu_voices", "direct_hub", "memcard_no", "memcard_no_card", "memcard_corrupted",
         "unlock_notices", "challenger", "language", "erase_data", "rumble",
         "rumble_names", "css_home_run", "home_run_result", "home_run_no_distance",
         "home_run_pause", "event_match", "event_match_records", "css_multi_man",
         "css_multi_man_records", "ten_man_clear"]
# drive.py options a script needs: the launcher's scripts open the launcher,
# with accessibility on but muted, since its line reading needs the switch on,
# as the port menu's does.
ARGS = {"launcher_home": ["--launcher", "--muted"], "launcher_settings": ["--launcher", "--muted"],
        "launcher_a11y": ["--launcher", "--muted"], "launcher_voices": ["--launcher", "--muted"],
        # The update check reads a canned release list, never GitHub's.
        "launcher_update": ["--launcher", "--muted", "--update-list", "tools/a11y/update_lists/newer.json"],
        "launcher_up_to_date": ["--launcher", "--muted", "--update-list",
                                "tools/a11y/update_lists/base_only.json"],
        "port_menu": ["--muted"], "port_menu_a11y": ["--muted"],
        "port_menu_voices": ["--muted"], "match_port_menu": ["--muted"], "direct_call": ["--muted"],
        "match_damage": ["--muted"], "match_thresholds": ["--muted"], "match_stocks": ["--muted"],
        "match_stock_steal": ["--muted"], "match_time": ["--muted"], "match_items_vs": ["--muted"],
        "match_locations_battlefield": ["--muted"], "match_locations_cpu4": ["--muted"],
        "match_locations_stadium": ["--muted"], "match_locations_stadium_frozen": ["--muted"],
        "match_locations_castle": ["--muted"], "match_locations_castle_cpu4": ["--muted"],
        "match_locations_story": ["--muted"], "match_locations_story_cpu4": ["--muted"],
        "match_locations_fountain": ["--muted"], "match_locations_fountain_cpu4": ["--muted"],
        "match_locations_japes": ["--muted"], "match_locations_japes_cpu4": ["--muted"],
        "match_locations_temple": ["--muted"], "match_locations_temple_cpu4": ["--muted"],
        # Positional sound effects follow Accessibility, which --muted keeps on.
        "match_sfx": ["--muted"],
        "match_stage_sounds": ["--muted"],
        # The memory card prompts: the run's own card, empty ("--card=", since
        # the script follows and --card alone would take it as a save), or none.
        "memcard_create": ["--card="], "memcard_no": ["--card="], "memcard_no_card": ["--scene", ""],
        # High scores are saved: a fresh card's, all 0.
        "css_home_run": ["--card="], "home_run_result": ["--card="],
        "home_run_no_distance": ["--card="], "home_run_pause": ["--card="],
        # Multi-Man records are saved too: the first clear is the first record.
        "ten_man_clear": ["--card="], "css_multi_man": ["--card="], "ten_man_ko_counter": ["--card="]}
# A run that takes the save another script's run makes, corrupted as it is
# copied in (drive.py --corrupt): that script runs first, in the same cache
# slot, with a transcript of its own (<run>.<script>.log, so a set that also
# runs the script by name keeps the two apart), checked as the script's. The
# save stays out of git: its first block holds the game's banner and icons.
CORRUPTED_SAVE_FROM = {"memcard_corrupted": "memcard_create"}
# A run that takes a save make_save.py edits, made first in the same cache
# slot (which also makes the fresh save it edits, the first time) and
# written beside the transcript (<run>.gci).
SAVE_EDIT = {"challenger": ["challenger", "jigglypuff"], "rumble_names": ["names"],
             "event_match_records": ["events"], "css_multi_man_records": ["multiman"]}
US_SAVE = os.path.join("USA", "Card A", "01-GALE-SuperSmashBros0110290334.gci")
# Settings a script needs from the environment. The Accessibility
# category's scripts leave Steering and Cues to the run's a11y.ini, so their
# rows show no "(environment)" whatever the caller exports.
A11Y_ROWS = {"MELEE_A11Y_STEER": "", "MELEE_A11Y_CUES": ""}


def debug_vs(stage=None):
    """The debug VS match, Link against an idle Mario with two stocks, on
    Final Destination or the stage given by its MELEE_DEBUG_VS_STAGE
    number."""
    env = {"MELEE_DEBUG_VS": "1", "MELEE_DEBUG_VS_STOCKS": "2"}
    if stage is not None:
        env["MELEE_DEBUG_VS_STAGE"] = stage
    return env


ENV = {"launcher_a11y": A11Y_ROWS, "launcher_voices": A11Y_ROWS, "port_menu_a11y": A11Y_ROWS,
       "port_menu_voices": A11Y_ROWS,
       "results": {"MELEE_DEBUG_VS": "cpu", "MELEE_DEBUG_VS_STOCKS": "1", "MELEE_DEBUG_VS_STAGE": "31"},
       "results_no_contest": {"MELEE_DEBUG_VS": "cpu", "MELEE_DEBUG_VS_STAGE": "31"},
       # Poke Floats, where three of the four CPUs fall out within half a minute.
       "results_cpu4": {"MELEE_DEBUG_VS": "cpu4", "MELEE_DEBUG_VS_STOCKS": "1", "MELEE_DEBUG_VS_STAGE": "23"},
       "match_damage": {"MELEE_DEBUG_VS": "cpu", "MELEE_DEBUG_VS_STOCKS": "2"},
       "match_thresholds": {"MELEE_DEBUG_VS": "cpu", "MELEE_DEBUG_VS_STOCKS": "2"},
       "match_stocks": {"MELEE_DEBUG_VS": "1", "MELEE_DEBUG_VS_STOCKS": "3"},
       "match_locations_battlefield": debug_vs("31"),
       "match_locations_cpu4": {"MELEE_DEBUG_VS": "cpu4", "MELEE_DEBUG_VS_STAGE": "31"},
       # Pokémon Stadium, transforming and held neutral.
       "match_locations_stadium": {"MELEE_DEBUG_VS": "cpu4", "MELEE_DEBUG_VS_STAGE": "3",
                                   "MELEE_FROZEN_STADIUM": "0"},
       "match_locations_stadium_frozen": {**debug_vs("3"), "MELEE_FROZEN_STADIUM": "1"},
       # Princess Peach's Castle.
       "match_locations_castle": debug_vs("4"),
       "match_locations_castle_cpu4": {"MELEE_DEBUG_VS": "cpu4", "MELEE_DEBUG_VS_STAGE": "4"},
       # Yoshi's Story.
       "match_locations_story": debug_vs("8"),
       "match_locations_story_cpu4": {"MELEE_DEBUG_VS": "cpu4", "MELEE_DEBUG_VS_STAGE": "8"},
       # Fountain of Dreams.
       "match_locations_fountain": debug_vs("2"),
       "match_locations_fountain_cpu4": {"MELEE_DEBUG_VS": "cpu4", "MELEE_DEBUG_VS_STAGE": "2"},
       # Jungle Japes.
       "match_locations_japes": debug_vs("12"),
       "match_locations_japes_cpu4": {"MELEE_DEBUG_VS": "cpu4", "MELEE_DEBUG_VS_STAGE": "12"},
       # Hyrule Temple.
       "match_locations_temple": debug_vs("14"),
       "match_locations_temple_cpu4": {"MELEE_DEBUG_VS": "cpu4", "MELEE_DEBUG_VS_STAGE": "14"},
       "match_opponent": debug_vs(),
       "match_gap": debug_vs(),
       "match_gap_battlefield": debug_vs("31"),
       "match_ledge": debug_vs(),
       "match_ledge_battlefield": debug_vs("31"),
       "match_platform_battlefield": debug_vs("31"),
       "match_above_battlefield": debug_vs("31"),
       "match_ceiling_yoshis_island": debug_vs("16"),
       "match_above_kongo_jungle": debug_vs("5"),
       "match_wall_onett": debug_vs("9"),
       "match_wall_peachs_castle": debug_vs("4"),
       "match_wall_ledge_hang": debug_vs("31"),
       "match_port_menu": {"MELEE_DEBUG_VS": "1", "MELEE_DEBUG_VS_STOCKS": "2", "MELEE_A11Y_CUES": "1"},
       "match_items": {"MELEE_A11Y_CUES": "1"}}
# The port menu's status line says "Saved." after every change,
# "Settings save automatically." as the menu first opens, and each focus's
# description, which the focus announcement has said (a category's only
# repeats its name); none of them is ever spoken.
PORT_MENU_STATUS = re.compile(r'"(Saved|Settings save automatically|\w+ settings\.")')
NO_LOBBY_SPEECH = re.compile(r'"Online lobby\. No speech yet\.')
# Results' ready lines: with one human, or none, readying ends results and
# says nothing.
READY = r'"(Ready, waiting|Not ready\.|P\d (not )?ready\.)'
ONE_FRAME_PROMPTS = re.compile(r'\[a11y\] speak .*"(Creating new Game Data|Erasing the corrupted)')
# Lines a passing run must not log; drive.py cannot fail on an absent line.
ABSENT = {"sss_skipped": re.compile(r'"Stage select\.'),
          # The Training menu's hidden row, or a value the reader cannot name.
          "training_menu": re.compile(r"\[a11y\] training menu row "),
          "port_menu": PORT_MENU_STATUS, "port_menu_a11y": PORT_MENU_STATUS,
          "port_menu_voices": PORT_MENU_STATUS,
          # No fork release is newer, so no banner, status line or row
          # offers one; the port menu's status line as above.
          "launcher_up_to_date": re.compile(r'"Update available|' + PORT_MENU_STATUS.pattern),
          # The scene's placeholder, which DIRECT CONNECT's own opening replaces.
          "direct_hub": NO_LOBBY_SPEECH, "direct_call": NO_LOBBY_SPEECH,
          "results": re.compile(READY), "results_teams": re.compile(READY),
          # A count of 0 is the game's announcer's to call.
          "match_stock_steal": re.compile(r'\[a11y\] voice \w+( \(off\))?: "([^"]*, )?0 stocks"'),
          # An item kind the fork has no name for, said or taken.
          "match_items_vs": re.compile(r"\[a11y\] (item appearance|match announcement): no name for item kind"),
          # A cancelled match has no places and no Bonuses page; the VS pause
          # that cancels it is silent (.scratch/home-run-contest, issue 06).
          "results_no_contest": re.compile(r'\[a11y\] speak .*("Bonuses\.|"Paused\b|\b[1-4](st|nd|rd|th)\b)|'
                                           + READY),
          # Four CPUs: nobody is "you", in speech or in your voice.
          "results_cpu4": re.compile(r'\[a11y\] speak .*, you\b|\[a11y\] voice yours\b|' + READY),
          # Four CPUs: nobody is "you", and every location line is labelled.
          "match_locations_cpu4": re.compile(r'\[a11y\] voice yours( \w+)?: |'
                                             r'\[a11y\] voice opponents: "(main|left|right|top)"'),
          # The same on Pokémon Stadium.
          "match_locations_stadium": re.compile(r'\[a11y\] voice yours( \w+)?: |'
                                                r'\[a11y\] voice opponents: "(main|left|right)"'),
          # Held neutral, the stage never silences the locations.
          "match_locations_stadium_frozen": re.compile(r"\[a11y\] locations silent: "),
          # The same on Princess Peach's Castle.
          "match_locations_castle_cpu4": re.compile(r'\[a11y\] voice yours( \w+)?: |'
                                                    r'\[a11y\] voice opponents: "((left|right)( step| lift)?|tower)"'),
          # The same on Yoshi's Story.
          "match_locations_story_cpu4": re.compile(r'\[a11y\] voice yours( \w+)?: |'
                                                   r'\[a11y\] voice opponents: "(main|left|right|top|cloud)"'),
          # The same on Fountain of Dreams.
          "match_locations_fountain_cpu4": re.compile(r'\[a11y\] voice yours( \w+)?: |'
                                                      r'\[a11y\] voice opponents: "(main|left|right|top)"'),
          # The same on Jungle Japes.
          "match_locations_japes_cpu4": re.compile(r'\[a11y\] voice yours( \w+)?: |'
                                                   r'\[a11y\] voice opponents: "(main|left|right|top)"'),
          # The same on Hyrule Temple, any of its fourteen names unlabelled.
          "match_locations_temple_cpu4": re.compile(r'\[a11y\] voice yours( \w+)?: |'
                                                    r'\[a11y\] voice opponents: "[a-z ]+"$'),
          # A one-minute match: its starting minute is never said.
          "match_time": re.compile(r'"\d+ minutes? left"'),
          # The prompts up for one frame only, replaced before they are said.
          "memcard_create": ONE_FRAME_PROMPTS, "memcard_corrupted": ONE_FRAME_PROMPTS,
          # The scene's placeholder, which its first notice replaces.
          "unlock_notices": re.compile(r'"Unlock notice\. No speech yet\.'),
          # The screen's old placeholder, which its opening replaces.
          "rumble": re.compile(r'"Rumble\. No speech yet\.')}
# Lines a passing run must not log between an opening line and the closing
# line after it: no cue starts or stops while the port menu is open, since
# the game stands still then and the stops come just before the opening.
PORT_MENU_CUES = (re.compile(r'\[a11y\] speak \w+.*: "PC settings\. '),
                  re.compile(r'\[a11y\] speak \w+.*: "Back to game"$'),
                  re.compile(r"\[a11y\] cue [a-z ]+ (start|stop) "), "while the port menu was open")
# No location is said while Pokémon Stadium is transformed: from the
# neutral layout starting to sink until it has fully risen again.
STADIUM_SILENCE = (re.compile(r"\[a11y\] locations silent: the stage transforms$"),
                   re.compile(r"\[a11y\] locations again: the stage stands neutral$"),
                   re.compile(r'\[a11y\] voice opponents( \(\w+\))?: "CPU \d (main|left|right)"'),
                   "while the stage was transformed")
BETWEEN = {"match_port_menu": PORT_MENU_CUES, "match_locations_stadium": STADIUM_SILENCE}
# Lines a passing run logs exactly so many times, or a number of times in a
# range, for the same reason: the gap warning starts and stops once, at the
# edge, and never on the floor or the platforms.
GAP_ONCE = [(re.compile(r"\[a11y\] cue gap start "), 1), (re.compile(r"\[a11y\] cue gap stop "), 1)]
# The ledge warning on Final Destination: the left end's once, the right
# end's twice (on the way out and back), the gap warning once between; on
# Battlefield only the main floor's left end, never the platform's.
LEDGE = [(re.compile(r"\[a11y\] cue ledge left start "), 1), (re.compile(r"\[a11y\] cue ledge left stop "), 1),
         (re.compile(r"\[a11y\] cue ledge right start "), 2), (re.compile(r"\[a11y\] cue ledge right stop "), 2)]
LEDGE_BATTLEFIELD = [(re.compile(r"\[a11y\] cue ledge left start "), 1),
                     (re.compile(r"\[a11y\] cue ledge right start "), 0)]
# The platform cue on Battlefield: started on the left platform and stopped
# by the drop through it, never on the main floor.
PLATFORM_ONCE = [(re.compile(r"\[a11y\] cue platform start "), 1),
                 (re.compile(r"\[a11y\] cue platform stop "), 1)]
# The platform-above and ceiling cues: each start and stop its script waits
# for and no more, so neither stutters, and never the other cue. On
# Battlefield at GO, after the drop and after the pause, stopped on the
# left platform and at the pause; on Yoshi's Island at GO and after each of
# two pauses; on Kongo Jungle at GO and after the pause, sounding on through
# the climb onto the lower tier.
def above_counts(platform_starts, ceiling_starts):
    return [(re.compile(r"\[a11y\] cue platform above start "), platform_starts),
            (re.compile(r"\[a11y\] cue platform above stop "), max(platform_starts - 1, 0)),
            (re.compile(r"\[a11y\] cue ceiling start "), ceiling_starts),
            (re.compile(r"\[a11y\] cue ceiling stop "), max(ceiling_starts - 1, 0))]
# The wall cue: on Onett the left one at GO and after each of two pauses,
# sounding on through the drop to the street, never the right, with no left
# ledge warning at the awning's end in the Drugstore; on Princess
# Peach's Castle the right one as Link nears the tower's step and after the
# pause, with no right ledge warning there; in the ledge hang at most one
# blip of the left one as Link falls past the stage's side, none while he
# hangs, and the gap warning at the fall and after each of two pauses.
def wall_counts(side, starts):
    other = "right" if side == "left" else "left"
    return [(re.compile(r"\[a11y\] cue wall %s start " % side), starts),
            (re.compile(r"\[a11y\] cue wall %s stop " % side), starts - 1),
            (re.compile(r"\[a11y\] cue wall %s start " % other), 0)]
WALL_LEDGE_HANG = [(re.compile(r"\[a11y\] cue wall left start "), range(0, 2)),
                   (re.compile(r"\[a11y\] cue wall left stop "), range(0, 2)),
                   (re.compile(r"\[a11y\] cue wall right start "), 0),
                   (re.compile(r"\[a11y\] cue gap start "), 3),
                   (re.compile(r"\[a11y\] cue gap stop "), 2)]
# The Training menu says seven to nine numbers: No. of CPs and CP Damage
# changed and put back, then Right held on CP Damage, which says its first
# value, the game's first repeat and the value it settles on. The game's next
# two repeats come about 0.15 s apart, on the settle, so either may be said
# too; the quicker ones after them never.
TRAINING_NUMBERS = [(re.compile(r'\[a11y\] speak \w+( \(off\))?: "\d+"$'), range(7, 10))]
# The voices' samples: one for each settled run of steps on a Voice, Rate or
# Volume row and one for each Preview, the port menu's quick run of two steps
# Left among them.
YOUR_SAMPLE = re.compile(r'\[a11y\] voice yours: "Your voice"$')
THEIR_SAMPLE = re.compile(r"\[a11y\] voice opponents: \"Opponents' voice\"$")
VOICE_SAMPLES = [(YOUR_SAMPLE, 6), (THEIR_SAMPLE, 2)]
LAUNCHER_VOICE_SAMPLES = [(YOUR_SAMPLE, 5), (THEIR_SAMPLE, 1)]
COUNT = {"match_gap": GAP_ONCE, "match_gap_battlefield": GAP_ONCE, "match_ledge": GAP_ONCE + LEDGE,
         "match_ledge_battlefield": LEDGE_BATTLEFIELD,
         "match_platform_battlefield": PLATFORM_ONCE, "training_menu": TRAINING_NUMBERS,
         # Link's starting location, the left platform and the main floor
         # again, each said once; Mario, idle on the top platform, his
         # starting location alone.
         "match_locations_battlefield": [(re.compile(r'\[a11y\] voice yours: "main"$'), 2),
                                         (re.compile(r'\[a11y\] voice yours: "left"$'), 1),
                                         (re.compile(r'\[a11y\] voice yours: "(right|top)"$'), 0),
                                         (re.compile(r'\[a11y\] voice opponents: "top"$'), 1),
                                         (re.compile(r'\[a11y\] voice opponents: "(main|left|right)"$'), 0)],
         # Link's starting location on the left platform, the main floor
         # and the left platform again; Mario, idle on the right platform,
         # his starting location alone.
         "match_locations_stadium_frozen": [(re.compile(r'\[a11y\] voice yours: "left"$'), 2),
                                            (re.compile(r'\[a11y\] voice yours: "main"$'), 1),
                                            (re.compile(r'\[a11y\] voice yours: "right"$'), 0),
                                            (re.compile(r'\[a11y\] voice opponents: "right"$'), 1),
                                            (re.compile(r'\[a11y\] voice opponents: "(main|left)"$'), 0)],
         # Link's starting location on the left lift, then the left roof,
         # the left step, the tower, the right roof and the right step,
         # each said once; Mario, idle on the right lift, his starting
         # location alone.
         "match_locations_castle": [(re.compile(r'\[a11y\] voice yours: "%s"$' % name), 1)
                                    for name in ("left lift", "left", "left step", "tower", "right",
                                                 "right step")]
         + [(re.compile(r'\[a11y\] voice yours: "right lift"$'), 0),
            (re.compile(r'\[a11y\] voice opponents: "right lift"$'), 1),
            (re.compile(r'\[a11y\] voice opponents: "((left|right)( step)?|left lift|tower)"$'), 0)],
         # Link's starting location on the left platform, then the main
         # floor and the cloud, each said once; Mario, idle on the right
         # platform, his starting location alone.
         "match_locations_story": [(re.compile(r'\[a11y\] voice yours: "%s"$' % name), 1)
                                   for name in ("left", "main", "cloud")]
         + [(re.compile(r'\[a11y\] voice yours: "(right|top)"$'), 0),
            (re.compile(r'\[a11y\] voice opponents: "right"$'), 1),
            (re.compile(r'\[a11y\] voice opponents: "(main|left|top|cloud)"$'), 0)],
         # Link's starting location on the left platform, then the main
         # floor, the left platform again, the top and the right platform;
         # Mario, idle on the right platform, his starting location alone.
         "match_locations_fountain": [(re.compile(r'\[a11y\] voice yours: "%s"$' % name), count)
                                      for name, count in (("left", 2), ("main", 1), ("top", 1),
                                                          ("right", 1))]
         + [(re.compile(r'\[a11y\] voice opponents: "right"$'), 1),
            (re.compile(r'\[a11y\] voice opponents: "(main|left|top)"$'), 0)],
         # Link's starting location on the left pier, then the deck, the top
         # platform, the deck again and the right pier; Mario, idle on the
         # right pier, his starting location alone.
         "match_locations_japes": [(re.compile(r'\[a11y\] voice yours: "%s"$' % name), count)
                                   for name, count in (("left", 1), ("main", 2), ("top", 1),
                                                       ("right", 1))]
         + [(re.compile(r'\[a11y\] voice opponents: "right"$'), 1),
            (re.compile(r'\[a11y\] voice opponents: "(main|left|top)"$'), 0)],
         # Link's starting location on the main floor, then the bridge and
         # the cave, and none of the other names; Mario, idle on the right
         # floor's plank, his starting location alone.
         "match_locations_temple": [(re.compile(r'\[a11y\] voice yours: "%s"$' % name), 1)
                                    for name in ("main", "bridge", "cave")]
         + [(re.compile(r'\[a11y\] voice yours: "[a-z ]+"$'), 3),
            (re.compile(r'\[a11y\] voice opponents: "right"$'), 1),
            (re.compile(r'\[a11y\] voice opponents: "[a-z ]+"$'), 1)],
         "match_above_battlefield": above_counts(3, 0),
         "match_ceiling_yoshis_island": above_counts(0, 3),
         "match_above_kongo_jungle": above_counts(2, 0),
         "match_wall_onett": wall_counts("left", 3)
         + [(re.compile(r"\[a11y\] cue ledge left start "), 0)],
         "match_wall_peachs_castle": wall_counts("right", 2)
         + [(re.compile(r"\[a11y\] cue ledge right start "), 0)],
         "match_wall_ledge_hang": WALL_LEDGE_HANG,
         "port_menu_voices": VOICE_SAMPLES, "launcher_voices": LAUNCHER_VOICE_SAMPLES,
         # Three pauses, each said once: Retry and the unpause between say
         # nothing.
         "home_run_pause": [(re.compile(r'\[a11y\] speak \w+ \(off\): "Paused\.'), 3)],
         # One "No" for each Create Game Data? visit: Right at the end says nothing.
         "memcard_no": [(re.compile(r'\[a11y\] speak \w+ \(off\): "No"$'), 2)],
         # The key on the visit's first notice only.
         "unlock_notices": [(re.compile(r'\[a11y\] speak .*A for next\."$'), 1)],
         # Two Foods from the Training menu: each said once, and played once,
         # as the menu closes; the item's position cue started for each and
         # stopped by the pickup and by the menu.
         "match_items": [(re.compile(r"\[a11y\] cue item appearance \d play "), 2),
                         (re.compile(r'\[a11y\] speak queue[^:]*: "Food"$'), 2),
                         (re.compile(r"\[a11y\] cue item position start "), 2),
                         (re.compile(r"\[a11y\] cue item position stop "), 2),
                         # The first Food's pickup, the second left lying.
                         (re.compile(r'\[a11y\] voice yours[^:]*: "Food"$'), 1)],
         # Options' opening on Language once, the return by B: A on the
         # language in use reloads nothing, and each reload says the change
         # first.
         "language": [(re.compile(r'\[a11y\] speak \w+( \(off\))?: "Options\. Language\. '), 1)],
         # The banner said once, as the launcher opens; Check now in
         # Settings brings it no second time.
         "launcher_update": [(re.compile(r'\[a11y\] speak \w+ \(muted\): "Update available: 99\.0\.0"$'), 1)],
         # Five prompt openings; A on the erased row opens none.
         "erase_data": [(re.compile(r'\[a11y\] speak \w+( \(off\))?: "Erase\? No'), 5)],
         # The opening's keys on the first opening alone. Thirteen moves; Up
         # at the top of the list says nothing.
         "event_match": [(re.compile(r'\[a11y\] speak \w+( \(\w+\))?: ".*X to skip nine down'), 1),
                         (re.compile(r'\[a11y\] speak \w+( \(\w+\))?: "Lv\. '), 13)],
         # Thirteen moves, the last to Lv. 51; Down at the end of the list
         # says nothing.
         "event_match_records": [(re.compile(r'\[a11y\] speak \w+( \(\w+\))?: "Lv\. '), 13)],
         # P1 switched four times; Right with no names leaves P1 on its panel
         # and says nothing.
         "rumble": [(re.compile(r'\[a11y\] speak \w+( \(off\))?: "P1: O(n|ff)"$'), 4)],
         # Nine moves down and nine up; one at either end says nothing. Two
         # switches of a name.
         "rumble_names": [(re.compile(r'\[a11y\] speak \w+( \(off\))?: "[A-Z]+: O(n|ff)"$'), 18),
                          (re.compile(r'\[a11y\] speak \w+( \(off\))?: "O(n|ff)"$'), 2)],
         # The save brings Jigglypuff, named once.
         "challenger": [(re.compile(r'\[a11y\] speak .*A new foe has appeared: Jigglypuff\. A to fight\."$'), 1)]}


def threshold_crossings(lines, out):
    """Failure lines unless each damage figure said in a voice crossed a
    multiple of the damage interval, read from the run's a11y.ini, since the
    last one said in that voice. A stock line says a KO, which counts the
    next crossing from 0, as does a figure below the last said (a KO with
    stocks off, or a heal)."""
    try:
        with open(out + ".settings/a11y.ini", encoding="utf-8") as f:
            interval = int(re.search(r"^match_announcements\.damage_interval = (\d+)$", f.read(), re.M)[1])
    except (OSError, TypeError) as e:
        return [f">> FAILED: no damage interval in the run's a11y.ini: {e}"]
    failures, said = [], {}
    for line in lines:
        stock = re.search(r'\[a11y\] voice (\w+): "(\d+ stocks|last stock)"$', line)
        if stock:
            said[stock[1]] = 0
            continue
        m = re.search(r'\[a11y\] voice (\w+): "(\d+)"$', line)
        if not m:
            continue
        voice, figure = m[1], int(m[2])
        last = said.get(voice, 0)
        if figure < last:
            last = 0
        if figure // interval <= last // interval:
            failures.append(f">> FAILED: {voice} said {figure} after {last}, crossing no multiple of {interval}")
        said[voice] = figure
    return failures


def no_card_save(lines, out):
    """Failure lines if the run's card holds a save."""
    saves = glob.glob(os.path.join(glob.escape(out + ".settings"), "*", "Card A", "*.gci"))
    return [f">> FAILED: a save was written: {path}" for path in saves]


def no_count_after_result(lines, out):
    """Failure lines for a Multi-Man KO counter line ("9 left", "12 KOs")
    said after a run's result ("00:12.52.", "3 KOs.") and before character
    select's opening comes back: the result says the last count."""
    failures, ended = [], False
    for line in lines:
        if re.search(r'\[a11y\] speak \w+[^:]*: "(\d\d:\d\d\.\d\d|\d+ KOs)\."$', line):
            ended = True
        elif re.search(r'\[a11y\] speak \w+[^:]*: "[^"]*Melee character select\. ', line):
            ended = False
        elif ended and re.search(r'\[a11y\] speak \w+[^:]*: "\d+ (left|KOs)"$', line):
            failures.append(f">> FAILED: the KO counter after the run's result: {line}")
    return failures


# Checks of a transcript, each giving its failure lines: Thresholds says a
# figure only once it has crossed a multiple of the interval; No and OK on
# the memory card prompts write no save; the KO counter is silent after a
# Multi-Man run's result.
CHECK = {"match_thresholds": threshold_crossings, "memcard_no": no_card_save,
         "ten_man_clear": no_count_after_result, "css_multi_man": no_count_after_result,
         "ten_man_ko_counter": no_count_after_result}
NET = [("css_net-delay0", ["--delay", "0"]), ("css_net-delay10", ["--delay", "10"]),
       ("css_net-slow", ["--sim-delay-ms", "100"])]
# Direct Connect's two-copy runs meet over the internet through the router's
# forward of UDP 42050 and 42051 to this machine (docs/a11y/netplay.md, "Two
# copies on one machine"), so both take those ports and run one at a time.
DIRECT = ["direct_back", "direct_lost"]
FORWARDED_PORTS = "forwarded"
NET_RUNS = [name for name, _ in NET] + ["results_net", "match_net", "match_items_net", "lan_lobby"] + DIRECT
ONLINE = NET_RUNS + ["direct_call"]
# Each run's time the last time it passed, kept beside the transcripts, so a
# set starts its longest runs first and ends on short ones.
TIMES = "times.json"
# Failure lines worth repeating in the report.
FAILURE = re.compile(r">> .*(FAILED|warning: no pad change)")


class Run:
    """One drive.py or drive_net.py run: its command, its transcript (a
    file or a directory) and how many cache slots it takes, one a game."""

    def __init__(self, name, cmd, out, slots, env=None, ports=None, before=None):
        self.name, self.cmd, self.out, self.slots, self.env = name, cmd, out, slots, env or {}
        # Runs made first, in the same slots, each to pass its own checks.
        self.before = before or []
        # Ports no other run may use at the same time, or None.
        self.ports = ports
        self.seconds = 0.0
        self.code = None
        self.failures = []


def drive_run(name, out_dir, out=None):
    out = out or os.path.join(out_dir, name + ".log")
    script = os.path.join(HERE, name + ".drive")
    if not os.path.isfile(script):
        sys.exit(f"no script {script}")
    args, before = ARGS.get(name, []), []
    if name in CORRUPTED_SAVE_FROM:
        maker_name = CORRUPTED_SAVE_FROM[name]
        maker = drive_run(maker_name, out_dir, os.path.join(out_dir, f"{name}.{maker_name}.log"))
        before = [maker]
        args = [f"--card={os.path.join(maker.out + '.settings', US_SAVE)}", "--corrupt"]
    if name in SAVE_EDIT:
        save = os.path.splitext(out)[0] + ".gci"
        before = [Run(f"{name}.make_save", [sys.executable, os.path.join(HERE, "make_save.py"), *SAVE_EDIT[name],
                                            "--out", save], save, 1)]
        args = [f"--card={save}"]
    return Run(name, [sys.executable, os.path.join(HERE, "drive.py"), *args, script, "--out", out],
               out, 1, ENV.get(name), before=before)


def net_run(name, out_dir, base_b):
    """The online run called name, which the online group holds."""
    extra = ["--base-b", base_b] if base_b else []
    out = os.path.join(out_dir, name)
    if name == "lan_lobby":
        # The LAN lobby finds only copies in a LAN lobby, so the sessions
        # started at boot beside it go unseen. Its ports are its own, the
        # drivers' default being the Direct Connect runs'.
        return Run(name, [sys.executable, os.path.join(HERE, "drive_net.py"), "--lan", *extra,
                          "--port", "42150", "--out-dir", out, os.path.join(HERE, "lan_lobby.drive")],
                   out, 2)
    if name == "results_net":
        # Muted, so speech is on and quick chat leaves the D-pad to the
        # reading cursor, as for a player.
        return Run(name, [sys.executable, os.path.join(HERE, "drive_net.py"), "--muted", *extra,
                          "--port", "42160", "--key", "a11ylevelresults", "--out-dir", out,
                          os.path.join(HERE, "results_net.drive")], out, 2)
    if name == "match_net":
        # Muted, so the voices render and log their "plays" lines.
        return Run(name, [sys.executable, os.path.join(HERE, "drive_net.py"), "--muted", *extra,
                          "--port", "42170", "--key", "a11ylevelmatch", "--out-dir", out,
                          os.path.join(HERE, "match_net.drive")], out, 2)
    if name == "match_items_net":
        # Muted, so the cues and the voices run as for a player.
        return Run(name, [sys.executable, os.path.join(HERE, "drive_net.py"), "--muted", *extra,
                          "--port", "42180", "--key", "a11ylevelitems", "--out-dir", out,
                          os.path.join(HERE, "match_items_net.drive")], out, 2)
    if name in DIRECT:
        return Run(name, [sys.executable, os.path.join(HERE, "drive_net.py"), "--direct", "--muted", *extra,
                          "--out-dir", out, os.path.join(HERE, name + ".drive")], out, 2,
                   ports=FORWARDED_PORTS)
    i = [n for n, _ in NET].index(name)
    return Run(name, [sys.executable, os.path.join(HERE, "drive_net.py"), *NET[i][1], *extra,
                      "--port", str(42110 + 10 * i), "--key", f"a11ylevel{i}", "--out-dir", out,
                      os.path.join(HERE, "css_net.drive")], out, 2)


def named_run(name, out_dir, base_b):
    if name in NET_RUNS:
        return net_run(name, out_dir, base_b)
    if name == "css_net":
        sys.exit("css_net takes two games; name one of its runs: " + ", ".join(n for n, _ in NET))
    return drive_run(name, out_dir)


def load_times(out_dir):
    try:
        with open(os.path.join(out_dir, TIMES), encoding="utf-8") as f:
            return json.load(f)
    except (OSError, ValueError):
        return {}


def save_times(out_dir, times, runs):
    times.update({run.name: round(run.seconds, 1) for run in runs if run.code == 0})
    with open(os.path.join(out_dir, TIMES), "w", encoding="utf-8") as f:
        json.dump(times, f, indent=1, sort_keys=True)


def transcript_failures(name, out):
    """The failure lines of the checks the script called name has, read
    from its transcript out."""
    absent = ABSENT.get(name)
    counts = COUNT.get(name, [])
    between = BETWEEN.get(name)
    check = CHECK.get(name)
    if not (absent or counts or between or check):
        return []
    try:
        with open(out, encoding="utf-8", errors="replace") as f:
            logged_lines = [line.rstrip("\n") for line in f]
    except OSError as e:
        return [f">> FAILED: transcript unreadable: {e}"]
    failures = []
    if absent:
        failures += [f">> FAILED: logged {absent.pattern!r}: {line}" for line in logged_lines
                     if absent.search(line)]
    if between:
        opening, closing, banned, when = between
        inside = False
        for line in logged_lines:
            if opening.search(line):
                inside = True
            elif closing.search(line):
                inside = False
            elif inside and banned.search(line):
                failures.append(f">> FAILED: logged {banned.pattern!r} {when}: {line}")
    if check:
        failures += check(logged_lines, out)
    for pattern, times in counts:
        logged = sum(1 for line in logged_lines if pattern.search(line))
        if logged not in (times if isinstance(times, range) else (times,)):
            expected = f"{times.start} to {times.stop - 1}" if isinstance(times, range) else times
            failures.append(f">> FAILED: logged {pattern.pattern!r} {logged} times, not {expected}")
    return failures


def execute(run, taken, lock):
    slot_args = ["--cache-slots", ",".join(taken)] if run.slots == 2 else ["--cache-slot", taken[0]]
    env = dict(os.environ, **run.env)
    started = time.monotonic()
    for step in run.before + [run]:
        proc = subprocess.run(step.cmd + slot_args, cwd=REPO, env=env, stdin=subprocess.DEVNULL,
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        lines = proc.stdout.decode("utf-8", "replace").splitlines()
        failures = [line for line in lines if FAILURE.search(line)]
        checked = transcript_failures(step.name, step.out)
        run.code = proc.returncode or (1 if checked else 0)
        if step is not run and run.code != 0:
            # The report names the main run's transcript.
            run.failures.append(f">> FAILED: {step.name} first, {step.out}")
        run.failures += failures + checked
        if run.code != 0:
            break
    run.seconds = time.monotonic() - started
    with lock:
        print(f"{'pass' if run.code == 0 else 'FAIL'}  {run.name:22} {run.seconds:5.1f} s  {run.out}", flush=True)


def run_set(runs, jobs, times):
    """Start each run once enough cache slots (1..jobs) and its ports are
    free: the longest by its last passing time first, those never timed
    before them in their given order, and a shorter run in a gap too small
    for the next longer one."""
    waiting = sorted(runs, key=lambda run: -times.get(run.name, math.inf))
    free = [str(n) for n in range(1, jobs + 1)]
    held = set()
    cond = threading.Condition()

    def startable():
        return next((run for run in waiting if run.slots <= len(free) and run.ports not in held), None)

    def execute_and_free(run, taken):
        try:
            execute(run, taken, cond)
        finally:
            with cond:
                free.extend(taken)
                free.sort(key=int)
                held.discard(run.ports)
                cond.notify_all()

    threads = []
    while waiting:
        with cond:
            run = cond.wait_for(startable)
            waiting.remove(run)
            taken = free[:run.slots]
            del free[:run.slots]
            if run.ports:
                held.add(run.ports)
        t = threading.Thread(target=execute_and_free, args=(run, taken))
        t.start()
        threads.append(t)
        time.sleep(0.05)
    for t in threads:
        t.join()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("what", nargs="+", help="menus, online, online run names or script names")
    ap.add_argument("--jobs", type=int, default=8, help="games running at once (default 8)")
    ap.add_argument("--base-b", metavar="BUILD_DIR", help="online runs: instance b from this base port build")
    ap.add_argument("--out-dir", default=os.path.join(REPO, "build", "drive", "level"),
                    help="where transcripts go (default build/drive/level)")
    args = ap.parse_args()
    if sys.platform != "win32":
        ap.error("Windows only")
    if args.jobs < 2:
        ap.error("--jobs must be at least 2, the two games of an online run")
    os.makedirs(args.out_dir, exist_ok=True)

    sets, names = [], []
    for what in args.what:
        if what in ("menus", "online"):
            if names:
                sets.append([named_run(n, args.out_dir, args.base_b) for n in names])
                names = []
            if what == "menus":
                sets.append([drive_run(n, args.out_dir) for n in MENUS])
            else:
                if args.base_b:
                    print("left out with --base-b: direct_call (one game, the fork's, as in the online "
                          "level)", flush=True)
                online = [n for n in ONLINE if not (args.base_b and n == "direct_call")]
                sets.append([named_run(n, args.out_dir, args.base_b) for n in online])
        else:
            names.append(what)
    if names:
        sets.append([named_run(n, args.out_dir, args.base_b) for n in names])

    started = time.monotonic()
    times = load_times(args.out_dir)
    every = []
    for runs in sets:
        run_set(runs, args.jobs, times)
        every += runs
    save_times(args.out_dir, times, every)
    failed = [run for run in every if run.code != 0]
    print(f"{len(every) - len(failed)} of {len(every)} passed in {time.monotonic() - started:.0f} s")
    for run in failed:
        print(f"\n{run.name} (exit {run.code}), {run.out}:")
        for line in run.failures or ["no failure line; see the transcript"]:
            print(f"  {line}")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
