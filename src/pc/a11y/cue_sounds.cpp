/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "cue_sounds.hpp"
#include "miniaudio.h"
#include "pc/pc.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <memory>
#include <numbers>
#include <vector>

namespace a11y {

Sound read_sound(ma_data_source* source, int frames) {
    Sound sound;
    sound.samples.resize(static_cast<size_t>(std::max(frames, 0)));
    ma_uint64 read = 0;
    if (ma_data_source_read_pcm_frames(source, sound.samples.data(), sound.samples.size(), &read) !=
        MA_SUCCESS)
    {
        read = 0;
    }
    sound.samples.resize(static_cast<size_t>(read));
    return sound;
}

namespace {

/* Raised-cosine gain i frames into an edge of edge frames: 0 to nearly 1. */
float edge_gain(int i, int edge) {
    return 0.5f - 0.5f * std::cos(std::numbers::pi_v<float> * static_cast<float>(i) /
                                  static_cast<float>(edge));
}

void fade_in_frames(Sound& sound, int edge) {
    for (int i = 0; i < edge; i++) {
        sound.samples[static_cast<size_t>(i)] *= edge_gain(i, edge);
    }
}

void fade_out_frames(Sound& sound, int edge) {
    const int size = static_cast<int>(sound.samples.size());
    for (int i = 0; i < edge; i++) {
        sound.samples[static_cast<size_t>(size - 1 - i)] *= edge_gain(i, edge);
    }
}

/* Scaled so its loudest sample is peak; silence is left alone. */
void scale_to_peak(Sound& sound, float peak) {
    float loudest = 0.0f;
    for (float sample : sound.samples) {
        loudest = std::max(loudest, std::fabs(sample));
    }
    if (loudest > 0.0f) {
        for (float& sample : sound.samples) {
            sample *= peak / loudest;
        }
    }
}

}  // namespace

void shape_edges(Sound& sound, float seconds) {
    const int size = static_cast<int>(sound.samples.size());
    const int edge = std::min(static_cast<int>(seconds * kCueRate), size / 2);
    fade_in_frames(sound, edge);
    fade_out_frames(sound, edge);
}

void fade_in(Sound& sound, float seconds) {
    const int size = static_cast<int>(sound.samples.size());
    fade_in_frames(sound, std::min(static_cast<int>(seconds * kCueRate), size));
}

void fade_out(Sound& sound, float seconds) {
    const int size = static_cast<int>(sound.samples.size());
    fade_out_frames(sound, std::min(static_cast<int>(seconds * kCueRate), size));
}

void lead_in(Sound& sound, float seconds) {
    const int frames = std::max(static_cast<int>(seconds * kCueRate), 0);
    sound.samples.insert(sound.samples.begin(), static_cast<size_t>(frames), 0.0f);
}

namespace {

/* A struck sound's ending, shared by the builders below: its attack and
 * tail shaped, scaled to 0.9 of full scale and kLeadInSeconds put before
 * it. */
void finish_hit(Sound& sound, float attack_seconds, float tail_seconds) {
    constexpr float kPeak = 0.9f;
    fade_in(sound, attack_seconds);
    fade_out(sound, tail_seconds);
    scale_to_peak(sound, kPeak);
    lead_in(sound, kLeadInSeconds);
}

/* White noise from a fixed seed, so a sound made from it is the same on
 * every run: a linear congruential generator, each sample from -1 to 1. */
class Noise {
public:
    explicit Noise(std::uint32_t seed) : m_seed(seed) {}
    double next() {
        m_seed = m_seed * 1664525u + 1013904223u;
        return static_cast<double>(m_seed) / 2147483648.0 - 1.0;
    }

private:
    std::uint32_t m_seed;
};

}  // namespace

Sound wood_sound(float hz) {
    /* Each mode: its frequency as a multiple of hz, its level, and how fast
     * it dies away, per second. */
    struct Mode {
        double ratio;
        double level;
        double decay;
    };
    constexpr Mode kModes[] = {{1.0, 1.0, 25.0}, {2.76, 0.4, 70.0}, {5.40, 0.15, 200.0}};
    constexpr float kSeconds = 0.14f;
    constexpr float kAttackSeconds = 0.002f;
    constexpr float kTailSeconds = 0.01f;
    Sound sound;
    sound.samples.resize(static_cast<size_t>(kSeconds * kCueRate));
    for (size_t i = 0; i < sound.samples.size(); i++) {
        const double t = static_cast<double>(i) / kCueRate;
        double tone = 0.0;
        for (const Mode& mode : kModes) {
            tone += mode.level * std::exp(-mode.decay * t) *
                    std::sin(2.0 * std::numbers::pi * hz * mode.ratio * t);
        }
        sound.samples[i] = static_cast<float>(tone);
    }
    finish_hit(sound, kAttackSeconds, kTailSeconds);
    return sound;
}

Sound thud_sound() {
    /* The body's pitch falls from kHighHz towards kLowHz with its time
     * constant, as a struck soft surface's does. */
    constexpr double kHighHz = 110.0;
    constexpr double kLowHz = 65.0;
    constexpr double kGlideSeconds = 0.03;
    constexpr double kBodyDecay = 30.0;
    /* The noise: its level beside the body, how fast it dies away, and the
     * low-pass's cutoff, which muffles it. */
    constexpr double kNoiseLevel = 0.6;
    constexpr double kNoiseDecay = 45.0;
    constexpr double kCutoffHz = 450.0;
    constexpr float kSeconds = 0.13f;
    constexpr float kAttackSeconds = 0.002f;
    constexpr float kTailSeconds = 0.015f;
    const double smoothing = 1.0 - std::exp(-2.0 * std::numbers::pi * kCutoffHz / kCueRate);
    Noise white(0x2545F491u);
    double noise = 0.0;
    double phase = 0.0;
    Sound sound;
    sound.samples.resize(static_cast<size_t>(kSeconds * kCueRate));
    for (size_t i = 0; i < sound.samples.size(); i++) {
        const double t = static_cast<double>(i) / kCueRate;
        const double hz = kLowHz + (kHighHz - kLowHz) * std::exp(-t / kGlideSeconds);
        phase += 2.0 * std::numbers::pi * hz / kCueRate;
        noise += smoothing * (white.next() - noise);
        const double body = std::exp(-kBodyDecay * t) * std::sin(phase);
        sound.samples[i] =
            static_cast<float>(body + kNoiseLevel * std::exp(-kNoiseDecay * t) * noise);
    }
    finish_hit(sound, kAttackSeconds, kTailSeconds);
    return sound;
}

Sound knock_sound() {
    /* The band-pass, a biquad (the Audio EQ Cookbook's, 0 dB peak gain):
     * a low Q keeps it broad, about an octave either side, so it stays
     * noise rather than a pitch. */
    constexpr double kCentreHz = 1200.0;
    constexpr double kQ = 0.7;
    constexpr double kDecay = 90.0;
    constexpr float kSeconds = 0.06f;
    constexpr float kAttackSeconds = 0.001f;
    constexpr float kTailSeconds = 0.01f;
    const double w = 2.0 * std::numbers::pi * kCentreHz / kCueRate;
    const double alpha = std::sin(w) / (2.0 * kQ);
    const double a0 = 1.0 + alpha;
    const double b0 = alpha / a0;
    const double b2 = -alpha / a0;
    const double a1 = -2.0 * std::cos(w) / a0;
    const double a2 = (1.0 - alpha) / a0;
    /* A seed other than the thud's. */
    Noise noise(0x9E3779B9u);
    double x1 = 0.0;
    double x2 = 0.0;
    double y1 = 0.0;
    double y2 = 0.0;
    Sound sound;
    sound.samples.resize(static_cast<size_t>(kSeconds * kCueRate));
    for (size_t i = 0; i < sound.samples.size(); i++) {
        const double t = static_cast<double>(i) / kCueRate;
        const double white = noise.next();
        const double band = b0 * white + b2 * x2 - a1 * y1 - a2 * y2;
        x2 = x1;
        x1 = white;
        y2 = y1;
        y1 = band;
        sound.samples[i] = static_cast<float>(band * std::exp(-kDecay * t));
    }
    finish_hit(sound, kAttackSeconds, kTailSeconds);
    return sound;
}

namespace {

/* The decoded file, or empty with why. Read into memory first, through a
 * filesystem path made from the UTF-8 text, so an install folder outside
 * ASCII opens on Windows too, where miniaudio's own file reading takes the
 * system code page. */
Sound decode_file(const std::string& path, std::string& why) {
    const std::filesystem::path file(
        std::u8string(reinterpret_cast<const char8_t*>(path.data()), path.size()));
    std::error_code error;
    if (!std::filesystem::is_regular_file(file, error)) {
        why = "no such file";
        return {};
    }
    std::ifstream stream(file, std::ios::binary);
    if (!stream.is_open()) {
        why = "cannot open it";
        return {};
    }
    const std::vector<char> bytes{
        std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>()};
    const ma_decoder_config config = ma_decoder_config_init(ma_format_f32, 1, kCueRate);
    ma_decoder decoder;
    const ma_result opened = ma_decoder_init_memory(bytes.data(), bytes.size(), &config, &decoder);
    if (opened != MA_SUCCESS) {
        why = std::string("cannot decode (") + ma_result_description(opened) + ")";
        return {};
    }
    constexpr ma_uint64 kChunk = 4096;
    Sound sound;
    for (;;) {
        const size_t done = sound.samples.size();
        sound.samples.resize(done + kChunk);
        ma_uint64 read = 0;
        const ma_result result =
            ma_decoder_read_pcm_frames(&decoder, sound.samples.data() + done, kChunk, &read);
        sound.samples.resize(done + static_cast<size_t>(read));
        if (result != MA_SUCCESS || read == 0) {
            break;
        }
    }
    ma_decoder_uninit(&decoder);
    if (sound.samples.empty()) {
        why = "no sound in it";
    }
    return sound;
}

}  // namespace

Sound load_sound(const std::string& path) {
    std::string why;
    Sound sound = decode_file(path, why);
    if (sound.samples.empty()) {
        pc_log_line("[a11y] cue sound %s not loaded: %s", path.c_str(), why.c_str());
        return sound;
    }
    lead_in(sound, kLeadInSeconds);
    return sound;
}

std::shared_ptr<const PitchedCopies> pitched_copies(
    float lowest, float highest, const std::function<Sound(float pitch)>& make) {
    auto copies = std::make_shared<PitchedCopies>();
    copies->lowest = lowest;
    /* Past highest by less than a semitone at most; a hair under a whole
     * count of semitones is that count, not one more. */
    constexpr float kSlack = 1e-3f;
    const float semitones = PitchedCopies::kSemitonesPerOctave * std::log2(highest / lowest);
    const int count = std::max(1, static_cast<int>(std::ceil(semitones - kSlack)) + 1);
    for (int i = 0; i < count; i++) {
        copies->sounds.push_back(make(copies->pitch_of(i)));
    }
    return copies;
}

}  // namespace a11y
