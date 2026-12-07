/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Times as the game's record screens draw them, from frames at 60 a second:
 * minutes and seconds two digits each, then the hundredths, which the screens
 * set apart with a space and draw smaller. By ear that space sounds like a
 * number of its own, so the words put a decimal point there: "00:41.23"
 * (.scratch/multi-man-melee/spec.md, "Records on character select"). The
 * words are here for every reader that says a record time: Event Match's
 * list, character select's record panel and a Multi-Man run's result. */
#pragma once
#include <cstdint>
#include <string>

namespace a11y {

/* n as two digits, its last two: "05". */
inline std::string time_two_digits(std::uint32_t n) {
    std::string out(2, '0');
    out[0] = static_cast<char>('0' + n / 10 % 10);
    out[1] = static_cast<char>('0' + n % 10);
    return out;
}

/* The hundredths a time shows, stretched from the frame within the second
 * as the game computes them, in single precision: frame 59 is 99. */
inline std::uint32_t time_hundredths(std::uint32_t frames) {
    return static_cast<std::uint32_t>(99.0f * static_cast<float>(frames % 60) / 59.0f);
}

/* Minutes, seconds and hundredths, "41:05.23", the minutes wrapping at 60:
 * a time with no hours. */
inline std::string clock_words(std::uint32_t frames) {
    std::uint32_t seconds = frames / 60;
    return time_two_digits(seconds / 60 % 60) + ":" + time_two_digits(seconds % 60) + "." +
           time_two_digits(time_hundredths(frames));
}

/* A time as character select's record panel draws it (gm_801636D8 and
 * drawTimeText in mncharsel.c), and the frozen timer of a Multi-Man run:
 * "00:41.23"; from an hour the hours before them, "1:02:03.45"; from 100
 * hours the cap, "99:59:59.99". The game keeps the hours in a byte, so past
 * 255 they would start again from 0: kept here too, though no record gets
 * there. */
inline std::string record_time_words(std::uint32_t frames) {
    std::uint32_t seconds = frames / 60;
    std::uint32_t hours = static_cast<std::uint8_t>(seconds / 60 / 60);
    if (hours >= 100) {
        return "99:59:59.99";
    }
    std::string clock = clock_words(frames);
    return hours == 0 ? clock : std::to_string(hours) + ":" + clock;
}

}  // namespace a11y
