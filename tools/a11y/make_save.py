#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
r"""Make a memory card save for a test, edited from a fresh one.

Windows only. Writes a save file (a .gci, the emulated card's file) that
drive.py --card loads, or starts the maintainer's own game on it.

  python tools/a11y/make_save.py challenger NAME [--out GCI]
  python tools/a11y/make_save.py challenger NAME --play [--dry-run]
  python tools/a11y/make_save.py names [--out GCI]
  python tools/a11y/make_save.py names --play [--dry-run]
  python tools/a11y/make_save.py events [--uncleared LV[,LV...]] [--out GCI]
  python tools/a11y/make_save.py events --play [--dry-run]
  python tools/a11y/make_save.py multiman [--out GCI]
  python tools/a11y/make_save.py multiman --play [--dry-run]
  python tools/a11y/make_save.py show GCI

Edits:

  challenger NAME   NAME comes after the next VS match: every other
                    character that can be unlocked is unlocked, and the VS
                    match count is set to NAME's threshold. NAME is one of
                    the 11 (Jigglypuff, Dr. Mario, Pichu, Falco, Marth,
                    Young Link, Ganondorf, Mewtwo, Luigi, Roy, Mr. Game &
                    Watch), in any case, spaces and punctuation optional.
                    The game checks the count after every VS match with a
                    human, a match quit from the pause included, which
                    leaves the count as it was: so every VS match brings
                    NAME, run after run, until NAME is beaten.
  names             Ten names, as Name Entry would make them, more than the
                    eight Rumble's names list shows, so it scrolls: ANNA,
                    BEN, CARL, DORA, ED, FAY, GUS, HAL, IVY and JO, in the
                    first name tag slots, their rumble on and off by turns
                    from ANNA's on. Any names the save held are replaced.
  events            The Event Match list with records: every event cleared
                    but Lv. 2, so a cleared row and an uncleared one sit side
                    by side, and Adventure cleared with Captain Falcon, which
                    with 50 events cleared lists all 51. Each record names its
                    event: a time 01:NN 45 for Lv. NN (Lv. 1 01:01 45), and
                    for the five KO count events, Lv. 11, 13, 19, 31 and 32,
                    NNNN (Lv. 11 1111). --uncleared names the events to leave
                    uncleared instead, by Lv. number, comma-separated; with
                    two or more the list is shorter (show says how far).
  multiman          10-Man and 100-Man Melee cleared with every character,
                    so character select's record panel shows a total time
                    in both. Each clear time names its character by its
                    place in the game's character order (Captain Falcon 0,
                    Fox 2, Link 6, Ganondorf 24): 10-Man 00:NN 45 with NN
                    10 more than the place (Fox 00:12 45), totalling
                    09:21 25; 100-Man 03:NN 45 with NN the place (Fox
                    03:02 45), totalling 1:20:11 25, which the panel draws
                    with its hours.

show prints what the edits touch in a save, each copy of it.

The edit starts from a fresh save, the one the game makes on an empty card
at "Create Game Data?", kept as build/drive/cache/fresh_save.gci. The first
time it is needed, a drive.py --card run of memcard_create.drive makes it,
silent and in the background, in the shader cache slot --cache-slot names.
Delete it to have it made again, after a base merge that changes the save.

--out names the edited save (default build/drive/<edit>.gci, challenger.gci,
names.gci, events.gci or multiman.gci, overwritten each time). For a drive run:

  python tools/a11y/make_save.py challenger jigglypuff
  python tools/a11y/drive.py tools/a11y/challenger.drive --card=build/drive/challenger.gci

--play is the maintainer's own test: it writes the save into a test folder,
build/play, with a copy of the maintainer's accessibility settings
(%APPDATA%\melee-pc\a11y.ini), and starts build\melee.exe on the disc
there, as a player's game: with the card, no boot scene, sound, and the
window taking focus. MELEE_USER_DIR and MELEE_CACHE_DIR name the folder to
the game, so the game's settings, card, shader caches and log
(melee-pc.log) are the folder's, and %APPDATA%\melee-pc is only read, for
a11y.ini. Each --play copies the save and a11y.ini in again, so the
challenger comes again even after a win, and a setting changed during the
test is not kept; the rest of the folder stays. An agent never runs
--play: --dry-run makes the folder and prints the command, its folder and
the environment it changes, instead of starting the game.

The save's layout and the challengers' thresholds: docs/a11y/native-menus.md,
"The save file" and "Challengers and their thresholds".
"""
import argparse
import os
import re
import shutil
import struct
import subprocess
import sys
import unicodedata

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
FRESH_SAVE = os.path.join(REPO, "build", "drive", "cache", "fresh_save.gci")
PLAY_DIR = os.path.join(REPO, "build", "play")

# The card cipher, a port of HSD_Encrypt and HSD_Decrypt
# (src/sysdolphin/baselib/crypt.c). A block is sealed from byte 16 on:
# bytes 0 to 15 get the checksum of the rest, then each byte is scrambled
# with the byte before it, already scrambled, as its key.
KEYS = (0x26, 0xFF, 0xE8, 0xEF, 0x42, 0xD6, 0x01, 0x54, 0x14, 0xA3, 0x80, 0xFD, 0x6E)
SECTOR = 0x2000
GCI_ENTRY = 0x40
PAYLOAD = 0x20  # the block header's size
BLOCK_ID = 0x10  # big-endian u16 in the header
SAVE_BLOCK_ID = 1
SAVE_SIZE = 0x1790  # GmSaveData
# The name tags: seven blocks, ids 2 to 8, each a bank of 19 name tags
# (NameTagDataBank, the card's manifest in lbcardgame.c), slot n in bank
# n // 19 at n % 19 (GetPersistentNameData).
FIRST_TAG_BLOCK_ID = 2
TAG_BANKS = 7
TAG_BANK_SLOTS = 19
TAG_SIZE = 0x1A4  # NameTagData
TAG_SLOTS = 120  # GM_NAMETAG_COUNT, the slots the game uses


def checksum(data):
    """The 16-byte sum HSD_Encrypt keeps in a block's first bytes: the
    bytes added in turn to a 16-byte seed, then each byte equal to the one
    before it flipped."""
    m = bytearray((0x01, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF,
                   0xFE, 0xDC, 0xBA, 0x98, 0x76, 0x54, 0x32, 0x10))
    for i, b in enumerate(data):
        m[i % 16] = (m[i % 16] + b) & 0xFF
    for i in range(1, 16):
        if m[i - 1] == m[i]:
            m[i] ^= 0xFF
    return bytes(m)


def _scramble(prev, cur):
    v = (prev ^ cur ^ KEYS[prev % 13]) & 0xFF
    k = prev % 7
    if k == 0:
        r = ((v & 1) | ((v << 3) & 0x10) | ((v >> 1) & 2) | ((v << 2) & 0x20) | ((v >> 2) & 4)
             | ((v << 1) & 0x40) | ((v >> 3) & 8) | (v & 0x80))
    elif k == 1:
        r = (((v << 3) & 8) | ((v >> 1) & 1) | (v & 4) | ((v << 3) & 0x40) | ((v << 1) & 0x20)
             | ((v >> 1) & 0x10) | ((v << 1) & 0x80) | ((v >> 6) & 2))
    elif k == 2:
        r = (((v << 6) & 0x40) | ((v << 4) & 0x20) | ((v >> 2) & 1) | ((v >> 2) & 2) | ((v >> 1) & 8)
             | ((v << 2) & 0x80) | ((v >> 4) & 4) | ((v >> 3) & 0x10))
    elif k == 3:
        r = (((v << 1) & 2) | ((v << 2) & 8) | ((v << 5) & 0x80) | ((v << 1) & 0x10) | ((v >> 4) & 1)
             | ((v >> 3) & 4) | ((v >> 1) & 0x20) | ((v >> 1) & 0x40))
    elif k == 4:
        r = (((v << 7) & 0x80) | ((v << 1) & 4) | ((v << 3) & 0x20) | ((v >> 3) & 1) | ((v << 2) & 0x40)
             | ((v >> 4) & 2) | ((v >> 2) & 0x10) | ((v >> 4) & 8))
    elif k == 5:
        r = (((v & 1) << 5) | ((v << 5) & 0x40) | ((v << 2) & 0x10) | (v & 8) | ((v << 3) & 0x80)
             | ((v >> 5) & 1) | ((v >> 5) & 2) | ((v >> 5) & 4))
    else:
        r = (((v << 2) & 4) | (v & 2) | ((v & 4) << 4) | ((v << 4) & 0x80) | (v & 0x10) | ((v >> 2) & 8)
             | ((v >> 6) & 1) | ((v >> 2) & 0x20))
    return r & 0xFF


def _unscramble(prev, c):
    k = prev % 7
    if k == 0:
        c = ((c & 1) | ((c << 1) & 4) | ((c << 2) & 0x10) | ((c << 3) & 0x40) | ((c >> 3) & 2)
             | ((c >> 2) & 8) | ((c >> 1) & 0x20) | (c & 0x80))
    elif k == 1:
        c = (((c << 1) & 2) | ((c << 6) & 0x80) | (c & 4) | ((c >> 3) & 1) | ((c << 1) & 0x20)
             | ((c >> 1) & 0x10) | ((c >> 3) & 8) | ((c >> 1) & 0x40))
    elif k == 2:
        c = (((c & 1) << 2) | ((c << 2) & 8) | ((c << 4) & 0x40) | ((c << 1) & 0x10) | ((c << 3) & 0x80)
             | ((c >> 4) & 2) | ((c >> 6) & 1) | ((c >> 2) & 0x20))
    elif k == 3:
        c = (((c << 4) & 0x10) | ((c >> 1) & 1) | ((c << 3) & 0x20) | ((c >> 2) & 2) | ((c >> 1) & 8)
             | ((c << 1) & 0x40) | ((c << 1) & 0x80) | ((c >> 5) & 4))
    elif k == 4:
        c = (((c << 3) & 8) | ((c << 4) & 0x20) | ((c >> 1) & 2) | ((c << 4) & 0x80) | ((c << 2) & 0x40)
             | ((c >> 3) & 4) | ((c >> 2) & 0x10) | ((c >> 7) & 1))
    elif k == 5:
        c = (((c & 1) << 5) | ((c << 5) & 0x40) | ((c & 4) << 5) | (c & 8) | ((c >> 2) & 4)
             | ((c >> 5) & 1) | ((c >> 5) & 2) | ((c >> 3) & 0x10))
    else:
        c = (((c << 6) & 0x40) | (c & 2) | ((c >> 2) & 1) | ((c << 2) & 0x20) | (c & 0x10)
             | ((c << 2) & 0x80) | ((c >> 4) & 4) | ((c >> 4) & 8))
    return ((c & 0xFF) ^ KEYS[prev % 13] ^ prev) & 0xFF


def encrypt(block):
    """HSD_Encrypt: the checksum of block[16:] into block[0:16], then
    block[16:] scrambled."""
    b = bytearray(block)
    b[0:16] = checksum(b[16:])
    for i in range(16, len(b)):
        b[i] = _scramble(b[i - 1], b[i])
    return bytes(b)


def decrypt(block):
    """HSD_Decrypt: (the plain block, whether its checksum holds)."""
    b = bytearray(block)
    prev = b[15]
    for i in range(16, len(b)):
        cur = b[i]
        b[i] = _unscramble(prev, cur)
        prev = cur
    return bytes(b), checksum(b[16:]) == bytes(b[0:16])


def block_copies(data, block_id):
    """Each copy of the block block_id in the GCI bytes data: (sector, plain
    block), the copies whose checksum holds."""
    sectors = (len(data) - GCI_ENTRY) // SECTOR
    for sector in range(1, sectors):
        start = GCI_ENTRY + sector * SECTOR
        plain, ok = decrypt(data[start:start + SECTOR])
        if ok and struct.unpack_from(">H", plain, BLOCK_ID)[0] == block_id:
            yield sector, plain


def save_copies(data):
    """Each copy of GmSaveData in the GCI bytes data: (sector, plain block),
    the block one whose checksum holds."""
    return block_copies(data, SAVE_BLOCK_ID)


def edit_block(data, block_id, size, edit, what):
    """The GCI bytes data with edit applied to the first size bytes of the
    payload of every copy of the block block_id, and the number of copies.
    edit takes those bytes, a bytearray, and changes them in place.
    ValueError, naming what, if the file holds no copy."""
    out = bytearray(data)
    copies = 0
    for sector, plain in block_copies(data, block_id):
        block = bytearray(plain)
        payload = block[PAYLOAD:PAYLOAD + size]
        edit(payload)
        block[PAYLOAD:PAYLOAD + size] = payload
        sealed = encrypt(bytes(block))
        start = GCI_ENTRY + sector * SECTOR
        out[start:start + SECTOR] = sealed
        copies += 1
    if not copies:
        raise ValueError(f"no block of the game's {what} whose checksum holds: not a save of this game, "
                         "or the cipher no longer matches the game's")
    return bytes(out), copies


def edit_save(data, edit):
    """The GCI bytes data with edit applied to every copy of GmSaveData, and
    the number of copies. edit takes the save's bytes, a bytearray, and
    changes them in place. ValueError if the file holds no copy."""
    return edit_block(data, SAVE_BLOCK_ID, SAVE_SIZE, edit, "save data")


# GmSaveData's fields the edits touch (src/melee/gm/types.h).
CHARACTERS = 0x00  # u16, the unlocked characters' bits
VS_MATCHES = 0x08  # u32, VS matches played (unk_8.x0)
VS_SECONDS = 0x0C  # u32, VS play time in seconds (unk_8.x4)
ALL_CHARACTERS = 0x7FF

# The 11 characters that can be unlocked: name, unlock bit (lbl_803B78C8,
# gm_1601.c) and the VS match count that brings them (lbl_803B7AD0,
# gm_16F1.c). After a VS match, gm_80172DD4 brings the locked character
# with the lowest threshold at or below the count.
CHALLENGERS = (
    ("Mr. Game & Watch", 0, 1000), ("Luigi", 1, 800), ("Marth", 2, 400), ("Mewtwo", 3, 700),
    ("Jigglypuff", 4, 50), ("Falco", 5, 300), ("Young Link", 6, 500), ("Dr. Mario", 7, 100),
    ("Roy", 8, 900), ("Pichu", 9, 200), ("Ganondorf", 10, 600),
)


def _key(name):
    """name without case, spaces, punctuation, "and" or a leading "Mr", so
    "Mr. Game & Watch" and "gameandwatch" are one."""
    key = re.sub(r"[^a-z0-9]", "", name.lower()).replace("and", "")
    return key[2:] if key.startswith("mr") else key


def challenger_name(name):
    """The challenger NAME means, as CHALLENGERS spells it; ValueError for
    none."""
    for known, _, _ in CHALLENGERS:
        if name and _key(name) == _key(known):
            return known
    raise ValueError(f"{name!r} is no challenger; one of: " + ", ".join(n for n, _, _ in CHALLENGERS))


def challenger_edit(name):
    """The edit that makes NAME come after the next VS match."""
    _, bit, threshold = next(c for c in CHALLENGERS if c[0] == challenger_name(name))

    def edit(save):
        struct.pack_into("<H", save, CHARACTERS, ALL_CHARACTERS & ~(1 << bit))
        struct.pack_into("<I", save, VS_MATCHES, threshold)

    return edit


def describe(save):
    characters, = struct.unpack_from("<H", save, CHARACTERS)
    matches, seconds = struct.unpack_from("<II", save, VS_MATCHES)
    locked = [n for n, bit, _ in CHALLENGERS if not characters & (1 << bit)]
    return (f"locked: {', '.join(locked) or 'none'}; VS matches {matches}; "
            f"VS play time {seconds // 3600}:{seconds // 60 % 60:02}:{seconds % 60:02}")


# NameTagData's fields the names edit touches (src/melee/gm/types.h).
TAG_NAME = 0x198  # char[8], Shift-JIS; an empty slot's starts with 0
TAG_NAME_SIZE = 8
TAG_RUMBLE = 0x1A1  # u8 rumble_enabled

# The names edit's names in slot order, with their rumble: ten, more than
# the eight Rumble's names list shows, on and off by turns.
NAMES = tuple((name, i % 2 == 0) for i, name in enumerate(
    ("ANNA", "BEN", "CARL", "DORA", "ED", "FAY", "GUS", "HAL", "IVY", "JO")))


def name_tag_bytes(name):
    """name as Name Entry writes it: one to four characters, each the
    full-width Shift-JIS form of a capital, a digit or a space (the US name
    keyboard's), zero-padded to the slot's eight bytes. ValueError for any
    other."""
    if not 0 < len(name) <= 4 or not re.fullmatch(r"[A-Z0-9 ]+", name):
        raise ValueError(f"{name!r} is no name: one to four capitals, digits or spaces")
    wide = "".join("　" if c == " " else chr(ord(c) + 0xFEE0) for c in name)
    return wide.encode("cp932").ljust(TAG_NAME_SIZE, b"\x00")


def names_edits(names=NAMES):
    """The names edit as {block id: edit} for edit_block: names, (name,
    rumble) pairs, written into the first name tag slots, as Name Entry
    keeps them, and every later slot emptied. A name's other fields stay as
    the fresh save has them, cleared, as CreateNameAtIndex leaves a new
    name's."""
    if len(names) > TAG_SLOTS:
        raise ValueError(f"{len(names)} names; the game keeps {TAG_SLOTS}")
    tags = [(name_tag_bytes(name), rumble) for name, rumble in names]

    def bank_edit(bank):
        def edit(payload):
            for i in range(TAG_BANK_SLOTS):
                slot = bank * TAG_BANK_SLOTS + i
                at = i * TAG_SIZE
                if slot < len(tags):
                    name, rumble = tags[slot]
                    payload[at + TAG_NAME:at + TAG_NAME + TAG_NAME_SIZE] = name
                    payload[at + TAG_RUMBLE] = 1 if rumble else 0
                else:
                    payload[at + TAG_NAME] = 0
        return edit

    return {FIRST_TAG_BLOCK_ID + bank: bank_edit(bank) for bank in range(TAG_BANKS)}


def edit_names(data, names=NAMES):
    """The GCI bytes data with names written into its name tags, and the
    number of blocks edited. ValueError if a bank has no copy."""
    edited = 0
    for block_id, edit in names_edits(names).items():
        data, copies = edit_block(data, block_id, TAG_BANK_SLOTS * TAG_SIZE, edit,
                                  f"name tags (block {block_id})")
        edited += copies
    return data, edited


def saved_names(data):
    """The names in the GCI bytes data's name tags, as (slot, name, rumble)
    in slot order, from the first copy of each bank; empty slots left
    out."""
    out = []
    for bank in range(TAG_BANKS):
        copy = next(block_copies(data, FIRST_TAG_BLOCK_ID + bank), None)
        if copy is None:
            continue
        payload = copy[1][PAYLOAD:]
        for i in range(TAG_BANK_SLOTS):
            at = i * TAG_SIZE
            raw = payload[at + TAG_NAME:at + TAG_NAME + TAG_NAME_SIZE].split(b"\x00")[0]
            if raw:
                name = raw.decode("cp932", errors="replace")
                out.append((bank * TAG_BANK_SLOTS + i, name, payload[at + TAG_RUMBLE] != 0))
    return out


def describe_names(data):
    names = saved_names(data)
    if not names:
        return "no names"
    # Full-width letters folded to ASCII, which any console prints.
    return f"{len(names)} names: " + ", ".join(
        f"{unicodedata.normalize('NFKC', n)} ({'on' if r else 'off'})" for _, n, r in names)


# GmSaveData's fields the events edit touches (src/melee/gm/types.h), each
# keyed by the event's place in the Event Match list, Lv. 1 at 0.
EVENTS_CLEARED = 0x200  # u64, bit n set once Lv. n+1 is cleared (x1A68)
EVENT_RECORDS = 0x208  # u32 per event, its record, 0 for none (x1A70)
EVENT_COUNT = 51
# The events whose record is a score, a KO count drawn [KOs] (the disc's
# event table, gm_801BEB8C), as screenshots of the list show them: Lv. 11,
# 13, 19, 31 and 32. The rest record a time in frames, drawn [TIME].
SCORE_EVENTS = frozenset((10, 12, 18, 30, 31))
# FighterData per SelectableCharacterKind (x1F2C): a flag word at 0x7C whose
# bit 5, Adventure cleared with that character (gmMainLib_8015D25C), is what
# lists Lv. 51 once 50 events are cleared (mnEvent_8024CE74). Bit order as
# GCC lays out a bitfield on PC, from the lowest bit.
FIGHTERS = 0x6C4
FIGHTER_SIZE = 0xAC
FIGHTER_FLAGS = 0x7C  # u16
ADVENTURE_CLEARED = 1 << 5
ADVENTURE_FIGHTER = 0  # Captain Falcon, the first SelectableCharacterKind
FIGHTER_COUNT = 25
# Unlock bits (CHALLENGERS) of the characters the list's length checks
# between 27 and 49 events cleared: Falco, Luigi, Jigglypuff and Young Link
# list it to Lv. 39, all 11 to Lv. 50.
FIRST_FOUR = (1 << 5) | (1 << 1) | (1 << 4) | (1 << 6)


def event_record(event):
    """The events edit's record for the event at list place event, one that
    says its Lv. N: a score NNNN (Lv. 11 1111, Lv. 31 3131), a time 01:NN 45
    as the list draws it (minutes, seconds, hundredths, from frames at 60 a
    second)."""
    lv = event + 1
    if event in SCORE_EVENTS:
        return lv * 100 + lv
    return (60 + lv) * 60 + 27  # 27 frames, 45 hundredths as the list rounds


def record_text(event, record):
    """A record as the Event Match list draws it (mnEvent_8024D5B0)."""
    if event in SCORE_EVENTS:
        return f"{record} [KOs]"
    return f"{record // 3600 % 60:02}:{record // 60 % 60:02} {99 * (record % 60) // 59:02} [TIME]"


def events_edit(uncleared):
    """The edit that clears every event but those at the list places in
    uncleared, each with event_record's record, the others with none, and
    sets Adventure cleared with ADVENTURE_FIGHTER, so that with one left
    uncleared the list runs to Lv. 51."""
    def edit(save):
        cleared = 0
        for event in range(EVENT_COUNT):
            done = event not in uncleared
            cleared |= done << event
            struct.pack_into("<I", save, EVENT_RECORDS + 4 * event, event_record(event) if done else 0)
        struct.pack_into("<Q", save, EVENTS_CLEARED, cleared)
        flags = FIGHTERS + ADVENTURE_FIGHTER * FIGHTER_SIZE + FIGHTER_FLAGS
        struct.pack_into("<H", save, flags, struct.unpack_from("<H", save, flags)[0] | ADVENTURE_CLEARED)

    return edit


def event_levels(text):
    """The list places of a comma-separated list of Lv. numbers; ValueError
    for any outside 1 to 51."""
    try:
        levels = {int(lv) for lv in text.split(",") if lv.strip()}
    except ValueError:
        levels = {0}
    if not all(1 <= lv <= EVENT_COUNT for lv in levels):
        raise ValueError(f"{text!r}: Lv. numbers 1 to {EVENT_COUNT}, comma-separated")
    return frozenset(lv - 1 for lv in levels)


# FighterData's Multi-Man fields (struct FighterData_x7C, src/melee/gm/types.h):
# the flag word's bits 1 and 2, 10-Man and 100-Man cleared with that character
# (gmMainLib_8015D6BC, gmMainLib_8015D710), and a word for each, its KOs until
# the clear and then the clear time in frames (gmMainLib_8015D6A4,
# gmMainLib_8015D6F8).
TEN_MAN_CLEARED = 1 << 1
HUNDRED_MAN_CLEARED = 1 << 2
TEN_MAN_RECORD = 0x98  # s32
HUNDRED_MAN_RECORD = 0x9C  # s32


def multiman_records(fighter):
    """The multiman edit's clear times, in frames, for the character at
    fighter in the game's order (SelectableCharacterKind): 10-Man 00:NN 45
    with NN = 10 + fighter, 100-Man 03:NN 45 with NN = fighter."""
    return (10 + fighter) * 60 + 27, (180 + fighter) * 60 + 27


def panel_time(frames):
    """A time as character select's record panel draws it (gm_801636D8 and
    drawTimeText in mncharsel.c): minutes and seconds, hours before them
    from an hour, then the hundredths."""
    seconds = frames // 60
    hundredths = 99 * (frames % 60) // 59
    hours = seconds // 3600 % 256
    if hours >= 100:
        return "99:59:59 99"
    clock = f"{seconds // 60 % 60:02}:{seconds % 60:02}"
    return f"{hours}:{clock} {hundredths:02}" if hours else f"{clock} {hundredths:02}"


def multiman_edit(save):
    """Clears 10-Man and 100-Man with every character, each with
    multiman_records' times."""
    for f in range(FIGHTER_COUNT):
        base = FIGHTERS + f * FIGHTER_SIZE
        flags, = struct.unpack_from("<H", save, base + FIGHTER_FLAGS)
        struct.pack_into("<H", save, base + FIGHTER_FLAGS, flags | TEN_MAN_CLEARED | HUNDRED_MAN_CLEARED)
        ten, hundred = multiman_records(f)
        struct.pack_into("<i", save, base + TEN_MAN_RECORD, ten)
        struct.pack_into("<i", save, base + HUNDRED_MAN_RECORD, hundred)


def describe_multiman(save):
    rows = []
    for name, bit, offset in (("10-Man", TEN_MAN_CLEARED, TEN_MAN_RECORD),
                              ("100-Man", HUNDRED_MAN_CLEARED, HUNDRED_MAN_RECORD)):
        cleared = [struct.unpack_from("<i", save, FIGHTERS + f * FIGHTER_SIZE + offset)[0]
                   for f in range(FIGHTER_COUNT)
                   if struct.unpack_from("<H", save, FIGHTERS + f * FIGHTER_SIZE + FIGHTER_FLAGS)[0] & bit]
        text = f"{name} cleared with {len(cleared)} of {FIGHTER_COUNT}"
        if len(cleared) == FIGHTER_COUNT:
            text += f", total {panel_time(sum(cleared))}"
        rows.append(text)
    return "; ".join(rows)


def describe_events(save):
    cleared, = struct.unpack_from("<Q", save, EVENTS_CLEARED)
    records = struct.unpack_from(f"<{EVENT_COUNT}I", save, EVENT_RECORDS)
    characters, = struct.unpack_from("<H", save, CHARACTERS)
    n = sum(1 for e in range(EVENT_COUNT) if cleared & (1 << e))
    adventure = sum(1 for f in range(FIGHTER_COUNT) if struct.unpack_from(
        "<H", save, FIGHTERS + f * FIGHTER_SIZE + FIGHTER_FLAGS)[0] & ADVENTURE_CLEARED)
    # The list's last first row (mnEvent_8024CE74), nine rows shown; the
    # port's unlock-all setting counts every character unlocked.
    if n >= 50:
        last = 42 if adventure else 41
    elif n >= 27:
        last = (41 if characters & ALL_CHARACTERS == ALL_CHARACTERS
                else 30 if characters & FIRST_FOUR == FIRST_FOUR else 21)
    else:
        last = 1 if n <= 5 else 6 if n <= 9 else 11 if n <= 15 else 16 if n <= 21 else 20
    uncleared = [f"Lv. {e + 1}" for e in range(EVENT_COUNT) if not cleared & (1 << e)]
    text = (f"events cleared: {n} of {EVENT_COUNT}, the list to Lv. {last + 9}; "
            f"Adventure cleared with {adventure} character(s)")
    if 0 < len(uncleared) <= 5:
        text += f"; uncleared: {', '.join(uncleared)}"
    shown = [f"Lv. {e + 1} {record_text(e, r)}" for e, r in enumerate(records) if cleared & (1 << e)]
    if shown:
        text += "\nevent records: " + ", ".join(shown)
    return text


def make_fresh_save(cache_slot):
    """FRESH_SAVE, made by the game the first time: memcard_create.drive on
    the run's own empty card answers Yes to "Create Game Data?". Its
    transcript and settings folder are removed once the save is out, and
    kept for a look if the run fails."""
    if os.path.isfile(FRESH_SAVE):
        return FRESH_SAVE
    out = os.path.join(REPO, "build", "drive", f"fresh_save.{cache_slot}.log")
    print(f">> making the fresh save: drive.py memcard_create.drive --card, transcript {out}", flush=True)
    code = subprocess.call([sys.executable, os.path.join(HERE, "drive.py"), "--card=",
                            os.path.join(HERE, "memcard_create.drive"), "--out", out, "--cache-slot", cache_slot],
                           cwd=REPO, stdin=subprocess.DEVNULL)
    folder = os.path.join(out + ".settings", "USA", "Card A")
    made = [os.path.join(folder, f) for f in os.listdir(folder)] if os.path.isdir(folder) else []
    if code != 0 or len(made) != 1:
        sys.exit(f">> FAILED: no fresh save made (drive.py exit {code}, {len(made)} file(s) in {folder}); "
                 f"see {out}")
    os.makedirs(os.path.dirname(FRESH_SAVE), exist_ok=True)
    # Through a temporary name, so a run beside this one never reads half a file.
    shutil.copyfile(made[0], FRESH_SAVE + ".part")
    os.replace(FRESH_SAVE + ".part", FRESH_SAVE)
    for path in (out, out + ".game.log"):
        if os.path.exists(path):
            os.remove(path)
    shutil.rmtree(out + ".settings", ignore_errors=True)
    print(f">> fresh save: {FRESH_SAVE}", flush=True)
    return FRESH_SAVE


def read(path):
    with open(path, "rb") as f:
        return f.read()


def show(path):
    data = read(path)
    copies = list(save_copies(data))
    if not copies:
        sys.exit(f"{path}: no block of the game's save data")
    for sector, plain in copies:
        save = plain[PAYLOAD:PAYLOAD + SAVE_SIZE]
        print(f"sector {sector}: {describe(save)}")
        print("  " + describe_events(save).replace("\n", "\n  "))
        print("  " + describe_multiman(save))
    print(describe_names(data))


def play(data, disc, dry_run):
    """The maintainer's test: the save and a copy of their a11y.ini into
    PLAY_DIR, and their game started there, or with dry_run what would
    start printed."""
    import drive  # Windows only; the edits above need none of it

    os.makedirs(PLAY_DIR, exist_ok=True)
    region, _ = drive.card_save_place(data)
    # The card's folder emptied first: the save copied in again resets it.
    shutil.rmtree(os.path.join(PLAY_DIR, region, "Card A"), ignore_errors=True)
    save = drive.put_card_save(PLAY_DIR, data)
    print(f"save: {save}")
    appdata = os.environ.get("APPDATA")
    own_ini = os.path.join(appdata, "melee-pc", "a11y.ini") if appdata else None
    ini = os.path.join(PLAY_DIR, "a11y.ini")
    if own_ini and os.path.isfile(own_ini):
        shutil.copyfile(own_ini, ini)
        print(f"accessibility settings: {ini}, copied from {own_ini}")
    else:
        if os.path.exists(ini):
            os.remove(ini)
        print(f"accessibility settings: the defaults, no {own_ini or 'APPDATA'}")

    exe = os.path.join(REPO, "build", "melee.exe")
    command = [exe, os.path.join(REPO, disc)]
    cwd = os.path.dirname(exe)  # resources/ beside melee.exe, as a player's copy has it
    changes = {"MELEE_USER_DIR": PLAY_DIR, "MELEE_CACHE_DIR": PLAY_DIR,
               "MELEE_LOG_FILE": os.path.join(PLAY_DIR, "melee-pc.log")}
    # Each would undo the test: a boot scene skips loading the card and
    # later overwrites its save, another a11y.ini than the copy or a
    # switch's override for the run would replace the maintainer's settings,
    # and the drivers' switches (a shell left from a drive run) would make
    # the game silent, keep its focus or wait on a pipe no one feeds.
    removed = ("MELEE_BOOT_SCENE", "MELEE_A11Y_SETTINGS", "MELEE_A11Y", "MELEE_A11Y_STEER",
               "MELEE_A11Y_CUES", "MELEE_A11Y_SCREEN_READER", "SDL_AUDIO_DRIVER",
               "SDL_WINDOW_ACTIVATE_WHEN_SHOWN", "MELEE_KEY_FIFO", "MELEE_A11Y_EVENT_FIFO",
               "MELEE_NO_ATTRACT", "MELEE_EXIT_AFTER_FRAMES")
    env = {k: v for k, v in os.environ.items() if k not in removed}
    env.update(changes)
    if dry_run:
        print("dry run, the game not started:")
        print("  command: " + subprocess.list2cmdline(command))
        print(f"  folder: {cwd}")
        for k, v in changes.items():
            print(f"  set {k}={v}")
        for k in removed:
            if k in os.environ:
                print(f"  unset {k} (was set)")
        return
    if not os.path.isfile(exe):
        sys.exit(f"no {exe}: build the game first")
    # Its own process group, so Ctrl+C in this terminal leaves the game be;
    # its console output beside the log, never in the terminal.
    with open(os.path.join(PLAY_DIR, "console.log"), "wb") as console:
        subprocess.Popen(command, cwd=cwd, env=env, stdin=subprocess.DEVNULL, stdout=console,
                         stderr=subprocess.STDOUT, creationflags=subprocess.CREATE_NEW_PROCESS_GROUP)
    print("game started")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="what", required=True)
    shown = sub.add_parser("show", help="print what the edits touch in a save")
    shown.add_argument("gci", nargs="?", default=FRESH_SAVE, help="the save (default the fresh save)")
    chal = sub.add_parser("challenger", help="NAME comes after the next VS match")
    chal.add_argument("name", help="the challenger, one of the 11 (jigglypuff, mewtwo, ...)")
    names = sub.add_parser("names", help="ten names, so that Rumble's names list scrolls")
    events = sub.add_parser("events", help="every event but Lv. 2 cleared, each with a record")
    events.add_argument("--uncleared", default="2", metavar="LV[,LV...]",
                        help="the events left uncleared, by Lv. number (default 2)")
    multiman = sub.add_parser("multiman", help="10-Man and 100-Man cleared with every character")
    # The options every edit takes.
    for p in (chal, names, events, multiman):
        p.add_argument("--out", help="the edited save (default build/drive/<edit>.gci)")
        p.add_argument("--fresh", help="the save to edit (default the fresh save, made if missing)")
        p.add_argument("--cache-slot", default="1",
                       help="the drive.py shader cache slot for making the fresh save (default 1)")
        p.add_argument("--play", action="store_true",
                       help="the maintainer's test: the save into build/play and the game started there")
        p.add_argument("--dry-run", action="store_true", help="with --play, print what would start instead")
        p.add_argument("--disc", default="melee.iso", help="with --play, the disc, relative to the repo root")
    args = ap.parse_args()
    sys.stdout.reconfigure(errors="replace")

    if args.what == "show":
        show(args.gci)
        return
    if args.dry_run and not args.play:
        ap.error("--dry-run is --play's")
    if args.play and args.out:
        ap.error("--play writes the save into build/play; --out is for a drive run's save")
    try:
        if args.what == "challenger":
            name = challenger_name(args.name)
        elif args.what == "events":
            uncleared = event_levels(args.uncleared)
    except ValueError as e:
        ap.error(str(e))
    fresh = args.fresh or make_fresh_save(args.cache_slot)
    try:
        if args.what == "challenger":
            data, copies = edit_save(read(fresh), challenger_edit(name))
        elif args.what == "events":
            data, copies = edit_save(read(fresh), events_edit(uncleared))
        elif args.what == "multiman":
            data, copies = edit_save(read(fresh), multiman_edit)
        else:
            data, copies = edit_names(read(fresh))
    except (OSError, ValueError) as e:
        sys.exit(f">> FAILED: {fresh}: {e}")
    if args.what == "challenger":
        copy = next(save_copies(data))[1]
        print(f"{name} comes after the next VS match ({describe(copy[PAYLOAD:PAYLOAD + SAVE_SIZE])}; "
              f"{copies} copies edited)")
    elif args.what == "events":
        copy = next(save_copies(data))[1]
        print(f"{describe_events(copy[PAYLOAD:PAYLOAD + SAVE_SIZE])}\n({copies} copies edited)")
    elif args.what == "multiman":
        copy = next(save_copies(data))[1]
        print(f"{describe_multiman(copy[PAYLOAD:PAYLOAD + SAVE_SIZE])} ({copies} copies edited)")
    else:
        print(f"{describe_names(data)} ({copies} blocks edited)")
    if args.play:
        try:
            play(data, args.disc, args.dry_run)
        except (OSError, ValueError) as e:
            sys.exit(f">> FAILED: {e}")
        return
    out = args.out or os.path.join(REPO, "build", "drive", f"{args.what}.gci")
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    with open(out, "wb") as f:
        f.write(data)
    print(f"wrote {out}")


if __name__ == "__main__":
    main()
