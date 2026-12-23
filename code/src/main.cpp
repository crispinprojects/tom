/*
 * TOM - Talking Output Machine
 * Copyright (C) 2026 <Alan Crispin>
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This file is part of TOM.
 *
 * TOM is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * TOM is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with TOM.  If not, see <https://www.gnu.org/licenses/>.
 */

/**
 * @file main.cpp
 * @ingroup tom
 * @brief TOM command-line entry point and output driver.
 *
 * @details
 * This file implements the user-facing executable for the TOM
 * text-to-speech synthesizer.
 *
 * Responsibilities:
 * - parse command-line arguments
 * - collect non-option arguments into the input phrase
 * - configure speed, pitch, and volume
 * - invoke the text frontend
 * - split input into sentence-level units
 * - build prosody plans
 * - schedule speech frames
 * - render PCM audio using the wave generator
 * - optionally write a 16-bit mono WAV file
 * - optionally print diagnostics via -debug
 *
 * @version 0.2.2-debug-word
 * @copyright 2026 <Alan Crispin>
 * @note License: GPL-3.0-or-later
 */

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdlib>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>
#include <cmath>
#include <sstream>
#include <utility>


//#include "dictionary.hpp"
#include "scheduler.hpp"
#include "wave_generator.hpp"
#include "text_frontend.hpp"
// TOM C++ Speech Synthesizer

constexpr std::size_t MAX_AUDIO_SAMPLES = 524288;
constexpr std::uint32_t SAMPLE_RATE_HZ = 22050;

/**
 * @brief Writes a mono 16-bit PCM WAV file.
 */
bool write_wav16(
    const std::string& filename,
    const std::vector<std::int16_t>& samples,
    std::uint32_t sample_rate)
{
    if (filename.empty()) {
        return false;
    }

    if (samples.size() > (std::numeric_limits<std::uint32_t>::max() - 36u) / 2u) {
        return false;
    }

    std::ofstream file(filename, std::ios::binary);
    if (!file) {
        return false;
    }

    auto write_u16 = [&file](std::uint16_t value) {
        file.put(static_cast<char>(value & 0xFFu));
        file.put(static_cast<char>((value >> 8) & 0xFFu));
    };

    auto write_u32 = [&file](std::uint32_t value) {
        file.put(static_cast<char>(value & 0xFFu));
        file.put(static_cast<char>((value >> 8) & 0xFFu));
        file.put(static_cast<char>((value >> 16) & 0xFFu));
        file.put(static_cast<char>((value >> 24) & 0xFFu));
    };

    std::uint32_t data_bytes = static_cast<std::uint32_t>(samples.size() * 2u);
    std::uint32_t riff_size = 36u + data_bytes;

    file.write("RIFF", 4);
    write_u32(riff_size);

    file.write("WAVE", 4);

    // fmt chunk
    file.write("fmt ", 4);
    write_u32(16u);                  // PCM fmt chunk size
    write_u16(1u);                   // PCM
    write_u16(1u);                   // mono
    write_u32(sample_rate);          // sample rate
    write_u32(sample_rate * 2u);     // byte rate for 16-bit mono
    write_u16(2u);                   // block align
    write_u16(16u);                  // bits per sample

    // data chunk
    file.write("data", 4);
    write_u32(data_bytes);

    for (std::int16_t s : samples) {
        std::uint16_t u = static_cast<std::uint16_t>(s);
        file.put(static_cast<char>(u & 0xFFu));
        file.put(static_cast<char>((u >> 8) & 0xFFu));
    }

    file.flush();
    return static_cast<bool>(file);
}

/**
 * @brief Prints usage information for the TOM executable.
 */
void print_help() {
    std::cout <<
    "TOM: Talking Output Machine - speech synthesiser\n"
    "usage: tom \"Phrase Text\" [options]\n"
    "options:\n"
    " -wav filename    Output directly to a 16-bit PCM WAV audio file\n"
    " -speed value     (default=72)\n"
    " -pitch value     (default=64)\n"
    " -debug           Print word-by-word LEXICON / G2P / prosody diagnostics\n"
    " -v               Print version information\n"
    "Punctuation:\n"
    " ,        short pause\n"
    " ; :      medium pause\n"
    " . ? !    sentence-final pause + sentence contour\n";
}

/**
 * @brief Prints TOM version information.
 */
void print_version() {
    std::cout <<
    "TOM: Talking Output Machine for Text Synthesis version 0.2.2 with debug\n";
}

/**
 * @brief Parses a C string into a clamped 8-bit unsigned integer.
 */
std::uint8_t parse_uint8(const char* s) {
    char* end = nullptr;
    long v = std::strtol(s, &end, 10);

    if (end == s || v < 0) {
        v = 0;
    }
    if (v > 255) {
        v = 255;
    }

    return static_cast<std::uint8_t>(v);
}

/**
 * @brief Parses a C string into a floating-point value.
 */
float parse_float(const char* s) {
    char* end = nullptr;
    double v = std::strtod(s, &end);

    if (end == s) {
        v = 1.0;
    }

    return static_cast<float>(v);
}

/**
 * @brief Counts non-silence phoneme tokens.
 */
std::size_t count_tokens(const std::string& s) {
    std::istringstream iss(s);
    std::string token;
    std::size_t n = 0;

    while (iss >> token) {
        if (token == "WBD") {
            continue;
        }

        if (sil_pause_level(token) > 0) {
            continue;
        }

        ++n;
    }

    return n;
}

/**
 * @brief Counts silence/pause tokens.
 */
std::size_t count_sil_tokens(const std::string& s) {
    std::istringstream iss(s);
    std::string token;
    std::size_t n = 0;

    while (iss >> token) {
        if (sil_pause_level(token) > 0) {
            ++n;
        }
    }

    return n;
}

/**
 * @brief Returns a human-readable name for a sentence type.
 */
std::string sentence_type_name(SentenceType t) {
    switch (t) {
        case SentenceType::Declarative:
            return "declarative";
        case SentenceType::Question:
            return "question";
        case SentenceType::Exclamation:
            return "exclamation";
        case SentenceType::Neutral:
        default:
            return "neutral";
    }
}

/**
 * @brief Determines sentence intonation type from the final punctuation mark.
 */
SentenceType sentence_type_for_text(const std::string& s) {
    for (auto it = s.rbegin(); it != s.rend(); ++it) {
        unsigned char c = static_cast<unsigned char>(*it);

        if (std::isspace(c) != 0) {
            continue;
        }

        if (*it == '?') {
            return SentenceType::Question;
        }
        if (*it == '!') {
            return SentenceType::Exclamation;
        }
        if (*it == '.') {
            return SentenceType::Declarative;
        }

        break;
    }

    return SentenceType::Neutral;
}

/**
 * @brief Splits normalized text into sentence-like units.
 */
std::vector<std::string> split_sentences(const std::string& text) {
    std::vector<std::string> sentences;
    std::string cur;

    auto trim = [](std::string& s) {
        while (!s.empty() &&
            (s.back() == ' ' ||
            s.back() == '\t' ||
            s.back() == '\r' ||
            s.back() == '\n')) {
            s.pop_back();
            }
    };

    auto is_sentence_punct = [](char c) {
        return c == '.' || c == '?' || c == '!';
    };

    for (std::size_t i = 0; i < text.size(); ++i) {
        char c = text[i];
        cur.push_back(c);

        if (is_sentence_punct(c)) {
            // Consume punctuation clusters like "?!" or "...".
            while (i + 1 < text.size() && is_sentence_punct(text[i + 1])) {
                ++i;
                cur.push_back(text[i]);
            }

            trim(cur);
            if (!cur.empty()) {
                sentences.push_back(cur);
            }
            cur.clear();
        }
    }

    trim(cur);
    if (!cur.empty()) {
        sentences.push_back(cur);
    }

    return sentences;
}

static bool is_trim_space(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static std::string trim_string(const std::string& s) {
    std::size_t begin = 0;
    std::size_t end = s.size();

    while (begin < end && is_trim_space(s[begin])) {
        ++begin;
    }

    while (end > begin && is_trim_space(s[end - 1])) {
        --end;
    }

    return s.substr(begin, end - begin);
}

static std::vector<std::string> split_words(const std::string& text) {
    std::vector<std::string> words;
    std::istringstream iss(text);
    std::string word;

    while (iss >> word) {
        words.push_back(word);
    }

    return words;
}

static std::vector<std::string> choose_word_labels(
    const std::string& raw_text,
    const std::string& normalized_text)
{
    std::vector<std::string> raw_words = split_words(raw_text);
    std::vector<std::string> normalized_words = split_words(normalized_text);

    // If the word count did not change during normalization,
    // use the original raw words for nicer debug labels.
    //
    // If normalization expanded a word, e.g. "25th" -> "TWENTY FIFTH",
    // use the normalized words because they map better to phoneme chunks.
    if (!raw_words.empty() && raw_words.size() == normalized_words.size()) {
        return raw_words;
    }

    if (!normalized_words.empty()) {
        return normalized_words;
    }

    return raw_words;
}

struct WordPhonemeChunk {
    std::string phones;
    std::string trailing;
};

static std::vector<WordPhonemeChunk> parse_word_phoneme_chunks(
    const std::string& phonemes)
{
    std::vector<std::string> tokens;
    std::istringstream iss(phonemes);
    std::string tok;

    while (iss >> tok) {
        tokens.push_back(tok);
    }

    std::vector<WordPhonemeChunk> chunks;
    std::string phones;
    bool have_phone = false;

    auto add_phone = [&](const std::string& t) {
        if (!phones.empty()) {
            phones.push_back(' ');
        }
        phones += t;
        have_phone = true;
    };

    for (std::size_t i = 0; i < tokens.size(); ++i) {
        const std::string& t = tokens[i];

        if (t == "WBD") {
            if (have_phone) {
                chunks.push_back({phones, std::string()});
            }

            phones.clear();
            have_phone = false;

            // Consume immediately following SIL* tokens as trailing pause
            // for the word that just ended.
            std::string trail;
            std::size_t j = i + 1;

            while (j < tokens.size() && sil_pause_level(tokens[j]) > 0) {
                if (!trail.empty()) {
                    trail.push_back(' ');
                }
                trail += tokens[j];
                ++j;
            }

            if (!trail.empty()) {
                if (!chunks.empty()) {
                    chunks.back().trailing = trail;
                } else {
                    chunks.push_back({std::string(), trail});
                }
            }

            i = j - 1;
        } else if (sil_pause_level(t) > 0) {
            // A pause with no current word is attached to the previous word
            // as trailing boundary pause.
            if (!have_phone && !chunks.empty()) {
                if (!chunks.back().trailing.empty()) {
                    chunks.back().trailing.push_back(' ');
                }
                chunks.back().trailing += t;
            } else {
                add_phone(t);
            }
        } else {
            add_phone(t);
        }
    }

    if (have_phone) {
        chunks.push_back({phones, std::string()});
    }

    return chunks;
}

static void print_word_by_word(
    const std::vector<std::string>& labels,
    const std::string& phonemes)
{
    std::vector<WordPhonemeChunk> chunks = parse_word_phoneme_chunks(phonemes);

    std::cout << "Word-by-word phonetic output:\n";

    std::size_t n = std::max(labels.size(), chunks.size());

    for (std::size_t i = 0; i < n; ++i) {
        std::string label;

        if (i < labels.size()) {
            label = labels[i];
        } else {
            label = "word " + std::to_string(i + 1);
        }

        if (i < chunks.size() &&
            (!chunks[i].phones.empty() || !chunks[i].trailing.empty())) {

            std::cout << "[" << label << "]";

        if (!chunks[i].phones.empty()) {
            std::cout << " " << chunks[i].phones;
        }

        std::cout << " WBD";

        if (!chunks[i].trailing.empty()) {
            std::cout << " " << chunks[i].trailing;
        }

        std::cout << '\n';
            } else {
                std::cout << "[" << label << "] WBD (no phonemes found)\n";
            }
    }
}

/**
 * @brief Prints basic PCM audio statistics.
 */
void print_audio_stats(
    const std::string& label,
    const std::vector<std::int16_t>& samples,
    std::uint32_t sample_rate)
{
    if (samples.empty()) {
        std::cout << label << ": no audio samples\n";
        return;
    }

    long long energy = 0;
    int peak = 0;
    long long full_scale = 0;
    long long hot = 0;
    long long low = 0;

    const int LOW_THRESHOLD = 16;
    const int HOT_THRESHOLD = 30000;

    for (std::int16_t s : samples) {
        int v = s;
        if (v < 0) {
            v = -v;
        }

        if (v > peak) {
            peak = v;
        }

        if (s == 32767 || s == -32768) {
            ++full_scale;
        }

        if (v >= HOT_THRESHOLD) {
            ++hot;
        }

        if (v < LOW_THRESHOLD) {
            ++low;
        }

        energy += static_cast<long long>(s) * static_cast<long long>(s);
    }

    double duration =
    static_cast<double>(samples.size()) /
    static_cast<double>(sample_rate);

    double rms =
    std::sqrt(
        static_cast<double>(energy) /
        static_cast<double>(samples.size())
    );

    double full_pct =
    100.0 *
    static_cast<double>(full_scale) /
    static_cast<double>(samples.size());

    double hot_pct =
    100.0 *
    static_cast<double>(hot) /
    static_cast<double>(samples.size());

    double low_pct =
    100.0 *
    static_cast<double>(low) /
    static_cast<double>(samples.size());

    double peak_dbfs =
    (peak > 0)
    ? 20.0 * std::log10(static_cast<double>(peak) / 32768.0)
    : -120.0;

    double rms_dbfs =
    (rms > 0.0)
    ? 20.0 * std::log10(rms / 32768.0)
    : -120.0;

    double crest =
    (peak > 0 && rms > 0.0)
    ? 20.0 * std::log10(static_cast<double>(peak) / rms)
    : 0.0;

    double peak_to_peak =
    static_cast<double>(peak) * 2.0 / 32768.0;

    std::cout
    << "Audio stats: "
    << label
    << " | samples=" << samples.size()
    << ", duration=" << std::fixed << std::setprecision(3) << duration << "s"
    << ", peak=" << peak
    << " (" << std::setprecision(2) << peak_dbfs << " dBFS)"
    << ", peak-to-peak=" << std::setprecision(3) << peak_to_peak
    << ", rms=" << std::setprecision(1) << rms
    << " (" << std::setprecision(2) << rms_dbfs << " dBFS)"
    << ", crest=" << std::setprecision(1) << crest << " dB"
    << ", full-scale=" << std::setprecision(3) << full_pct << "%"
    << ", hot>=30000=" << std::setprecision(3) << hot_pct << "%"
    << ", low<16=" << std::setprecision(3) << low_pct << "%\n";
}

/**
 * @brief PCM peak reducer before post-amplification (experimental)
 */
static void reduce_pcm16_peaks(
    std::vector<std::int16_t>& samples,
    float threshold_norm,
    float ceiling_norm)
{
    if (samples.empty()) {
        return;
    }

    float threshold = threshold_norm * 32768.0f;
    float ceiling = ceiling_norm * 32768.0f;

    if (threshold < 0.0f) {
        threshold = 0.0f;
    }

    if (ceiling > 32767.0f) {
        ceiling = 32767.0f;
    }

    float knee = ceiling - threshold;

    if (knee <= 0.0f) {
        knee = 1.0f;
    }

    for (std::size_t i = 0; i < samples.size(); ++i) {
        float x = static_cast<float>(samples[i]);

        if (!std::isfinite(x)) {
            x = 0.0f;
        }

        float ax = std::fabs(x);

        if (ax > threshold) {
            float over = ax - threshold;
            float limited = threshold + knee * std::tanh(over / knee);

            if (x < 0.0f) {
                x = -limited;
            } else {
                x = limited;
            }
        }

        if (x > 32767.0f) {
            x = 32767.0f;
        }

        if (x < -32768.0f) {
            x = -32768.0f;
        }

        long scaled = std::lround(x);

        if (scaled > 32767) {
            scaled = 32767;
        }

        if (scaled < -32768) {
            scaled = -32768;
        }

        samples[i] = static_cast<std::int16_t>(scaled);
    }
}

/**
 * @brief Post-amplifier
 */
static float amplify_pcm16_peak_normalize(
    std::vector<std::int16_t>& samples,
    int target_peak,
    float max_gain)
{
    if (samples.empty()) {
        return 1.0f;
    }

    if (target_peak <= 0) {
        return 1.0f;
    }

    if (max_gain <= 0.0f || !std::isfinite(max_gain)) {
        return 1.0f;
    }

    if (target_peak > 32767) {
        target_peak = 32767;
    }

    int max_abs = 0;

    for (std::int16_t s : samples) {
        int v = s;

        if (v < 0) {
            v = -v;
        }

        if (v > max_abs) {
            max_abs = v;
        }
    }

    if (max_abs == 0) {
        return 1.0f;
    }

    float gain = static_cast<float>(target_peak) / static_cast<float>(max_abs);

    if (gain > max_gain) {
        gain = max_gain;
    }

    if (gain < 0.0f) {
        gain = 0.0f;
    }

    if (!std::isfinite(gain)) {
        gain = 1.0f;
    }

    for (std::size_t i = 0; i < samples.size(); ++i) {
        float v = static_cast<float>(samples[i]) * gain;

        if (v > 32767.0f) {
            v = 32767.0f;
        }

        if (v < -32768.0f) {
            v = -32768.0f;
        }

        long scaled = std::lround(v);

        if (scaled > 32767) {
            scaled = 32767;
        }

        if (scaled < -32768) {
            scaled = -32768;
        }

        samples[i] = static_cast<std::int16_t>(scaled);
    }

    return gain;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        print_help();
        return 1;
    }

    std::uint8_t speed = 72;
    std::uint8_t pitch = 64;
    //float av = 1.0f;
    const char* wavfilename = nullptr;
    bool debug_text = false;

    std::string text_raw;

    for (int i = 1; i < argc; ++i) {
        if (argv[i][0] == '-') {
            std::string opt(argv[i]);

            if (opt == "-speed") {
                if (i + 1 < argc) {
                    speed = parse_uint8(argv[i + 1]);
                    ++i;
                } else {
                    std::cerr << "TOM: -speed requires a value\n";
                    return 1;
                }
            } else if (opt == "-pitch") {
                if (i + 1 < argc) {
                    pitch = parse_uint8(argv[i + 1]);
                    ++i;
                } else {
                    std::cerr << "TOM: -pitch requires a value\n";
                    return 1;
                }
            } else if (opt == "-wav") {
                if (i + 1 < argc) {
                    wavfilename = argv[i + 1];
                    ++i;
                } else {
                    std::cerr << "TOM: -wav requires a filename\n";
                    return 1;
                }
            }
            else if (opt == "-debug" || opt == "-debug-text") {
                debug_text = true;
            } else if (opt == "-v") {
                print_version();
                return 0;
            } else if (opt == "-h" || opt == "-help") {
                print_help();
                return 0;
            } else {
                std::cerr << "TOM: unknown option '" << opt << "'\n";
                print_help();
                return 1;
            }
        } else {
            if (!text_raw.empty()) {
                text_raw.push_back(' ');
            }
            text_raw.append(argv[i]);
        }
    }

    text_raw = trim_string(text_raw);

    if (text_raw.empty()) {
        std::cerr << "TOM Error: Input string empty.\n";
        return 1;
    }

    set_text_frontend_debug(debug_text);

    if (debug_text) {
        std::cout << "Input: " << text_raw << '\n';
        std::cout << "Speed: " << static_cast<int>(speed)
        << ", Pitch: " << static_cast<int>(pitch) << '\n';
        //<< ", Volume Factor: "
        //<< std::fixed << std::setprecision(2) << av << '\n';
    }

    // Split the raw text into sentences first so debug labels can keep
    // the original words where possible.
    std::vector<std::string> raw_sentences = split_sentences(text_raw);
    if (raw_sentences.empty()) {
        raw_sentences.push_back(text_raw);
    }

    std::vector<std::string> normalized_sentences;
    normalized_sentences.reserve(raw_sentences.size());

    for (const auto& raw_sentence : raw_sentences) {
        std::string normalized = normalize_text(raw_sentence);

        if (normalized.empty()) {
            normalized = raw_sentence;
        }

        normalized_sentences.push_back(std::move(normalized));
    }

    init_speech_scheduler(speed, pitch, 0, 0);

    std::vector<std::pair<std::string, SentenceType>> prosody_items;
    prosody_items.reserve(normalized_sentences.size());

    std::string all_translated;
    std::string all_syllabified;

    for (std::size_t si = 0; si < normalized_sentences.size(); ++si) {
        const std::string& sentence = normalized_sentences[si];
        const std::string& raw_sentence = raw_sentences[si];

        std::string translated_phonemes = text_to_phonemes(sentence);

        std::string syllabified_phonemes;
        bool syllab_ok = syllabify_phonemes(translated_phonemes, syllabified_phonemes);

        // Defensive fallback:
        // if normalization fails or produces an empty stream,
        // use the raw phoneme stream so we do not silently produce zero audio.
        if (!syllab_ok || syllabified_phonemes.empty()) {
            if (!translated_phonemes.empty()) {
                syllabified_phonemes = translated_phonemes;
            }
        }

        if (!all_translated.empty()) {
            all_translated.push_back(' ');
        }
        all_translated += translated_phonemes;

        if (!all_syllabified.empty()) {
            all_syllabified.push_back(' ');
        }
        all_syllabified += syllabified_phonemes;

        // Use the raw sentence for punctuation/type when available.
        SentenceType sentence_type = sentence_type_for_text(raw_sentence);

        if (debug_text) {
            std::cout << "Sentence: " << trim_string(raw_sentence) << '\n';
            std::cout << "Normalized sentence: " << sentence << '\n';

            std::vector<std::string> labels =
            choose_word_labels(raw_sentence, sentence);

            print_word_by_word(labels, translated_phonemes);

            ProsodyPlan debug_plan = build_prosody_plan(syllabified_phonemes, sentence_type);
            std::cout << describe_prosody_plan(debug_plan) << '\n';
        }

        prosody_items.emplace_back(std::move(syllabified_phonemes), sentence_type);
    }

    if (debug_text) {
        std::cout << "Phonetic output (raw): "
        << all_translated << '\n';

        std::cout << "Final phoneme stream: "
        << all_syllabified << '\n';

        std::cout
        << "Phoneme tokens: " << count_tokens(all_syllabified)
        << ", SIL tokens: " << count_sil_tokens(all_syllabified)
        << '\n';

        for (const auto& item : prosody_items) {
            std::cout
            << "Sentence type: " << sentence_type_name(item.second)
            << " | phonemes: " << item.first
            << '\n';
        }
    }

    std::vector<SpeechFrame> scheduled_frames;

    for (const auto& item : prosody_items) {
        std::vector<SpeechFrame> frames = schedule_prosody_frames(item.first, item.second);
        scheduled_frames.insert(scheduled_frames.end(), frames.begin(), frames.end());
    }


    WaveGenerator generator;

    // Original renderer at unity level.
    // The final loudness is now set by the post amplifier

    std::vector<std::int16_t> audio_output =
    generator.generate_speech_wave(scheduled_frames);

    if (audio_output.empty()) {
        std::cerr << "TOM Error: no audio samples were generated.\n";
        return 1;
    }

    // Post-amplifier settings.
    const int TARGET_PEAK = 24000;

    // Maximum amount of post-gain allowed.
    //
    // 256 can cause over-amplification
    // of a near-silent or corrupted stream.
    //const float MAX_POST_GAIN = 256.0f;
    const float MAX_POST_GAIN = 128.0f; //prevents accidental over-amplification

    reduce_pcm16_peaks(audio_output, 0.70f, 0.98f);

    float post_gain = amplify_pcm16_peak_normalize(audio_output,TARGET_PEAK,MAX_POST_GAIN);

    if (debug_text) {
        std::cout << "Audio samples: " << audio_output.size()
        << ", bytes: " << (audio_output.size() * 2)
        << " (legacy canvas: " << MAX_AUDIO_SAMPLES << ")\n";

        std::cout << "Post amplifier gain: "
        << std::fixed << std::setprecision(2)
        << post_gain << '\n';

        print_audio_stats("output", audio_output, SAMPLE_RATE_HZ);
    }


    if (wavfilename != nullptr) {
        if (write_wav16(std::string(wavfilename), audio_output, SAMPLE_RATE_HZ)) {
            if (debug_text) {
                std::cout << "TOM: Synthesized 16-bit PCM audio written safely to '"
                << wavfilename << "'.\n";
            }
        } else {
            std::cerr << "TOM Error: failed to write 16-bit PCM WAV file '"
            << wavfilename << "'.\n";
            return 1;
        }
    } else {
        if (debug_text) {
            std::cout << "TOM: Done. (No -wav file option declared)\n";
        }
    }

    return 0;
}
