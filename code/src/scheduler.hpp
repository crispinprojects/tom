/**
 * @file scheduler.hpp
 * @ingroup tom
 * @brief Scheduler and prosody planning API.
 *
 * @details
 * This header defines the data structures and functions used to convert
 * phoneme strings into scheduled speech frames.
 *
 * The scheduler is responsible for:
 * - pause token handling
 * - syllable construction
 * - word and phrase boundaries
 * - sentence-level intonation
 * - stress-based duration and amplitude scaling
 * - per-phone prosody annotations
 * - generation of `SpeechFrame` sequences for the waveform renderer
 *
 * @copyright 2026 <Alan Crispin>
 * @note License: GPL-3.0-or-later
 */

#pragma once

#include "wave_generator.hpp"

#include <cstdint>
#include <string>
#include <vector>

enum class SentenceType {
    Neutral,
    Declarative,
    Question,
    Exclamation
};

/**
 * @struct ProsodyPhonePlan
 * @brief Per-phoneme prosody assignment inside a syllable.
 */
struct ProsodyPhonePlan {
    std::string raw;
    std::string clean;
    std::string role; // "onset", "nucleus", "coda", "other"

    int stress = 0;

    float duration_scale = 1.0f;
    float amplitude_scale = 1.0f;
    float pitch_offset = 0.0f;

    bool phrase_start = false;
    bool phrase_end = false;
    bool final_syllable = false;
};

/**
 * @struct ProsodySyllable
 * @brief A lightweight syllable-level prosody unit.
 */
struct ProsodySyllable {
    std::vector<ProsodyPhonePlan> phones;

    std::string nucleus;
    int stress = 0;

    bool phrase_start = false;
    bool phrase_end = false;
    bool final_syllable = false;

    float duration_scale = 1.0f;
    float amplitude_scale = 1.0f;
    float pitch_offset = 0.0f;
};

/**
 * @struct ProsodyPlan
 * @brief A lightweight sentence/phrase-level prosody plan.
 */
struct ProsodyPlan {
    SentenceType sentence_type = SentenceType::Neutral;
    std::vector<ProsodySyllable> syllables;
};

/**
 * @brief Initializes the scheduler context.
 *
 * @param speed    Speaking speed control, typically 0..255.
 * @param pitch    Base pitch control, typically 0..255.
 * @param mouth    Optional mouth/openness control.
 * @param throat   Optional throat/tension control.
 *
 * @details
 * Speed and pitch affect frame durations and pitch targets.
 * Mouth and throat are currently reserved for future acoustic control.
 */
void init_speech_scheduler(
    std::uint8_t speed,
    std::uint8_t pitch,
    std::uint8_t mouth = 0,
    std::uint8_t throat = 0);

/**
 * @brief Returns `true` if the token is a silence/pause token.
 *
 * @param token Token string.
 *
 * @return `true` for `SIL`, `SIL_SHORT`, `SIL_MEDIUM`, or `SIL_LONG`.
 */
bool syllabify_phonemes(const std::string& input, std::string& output);


bool is_sil_pause_token(const std::string& token);

/**
 * @brief Returns the pause level for a silence token.
 *
 * @param token Token string.
 *
 * @return
 * - `0` if not a pause token
 * - `1` for short pause
 * - `2` for medium pause
 * - `3` for long pause
 */
int sil_pause_level(const std::string& token);


/**
 * @brief Builds a syllable and prosody plan from a phoneme string.
 *
 * @param phoneme_string   Whitespace-separated phoneme stream.
 * @param sentence_type    Sentence intonation type.
 *
 * @return Fully populated `ProsodyPlan`.
 *
 * @details
 * The plan includes:
 * - syllable segmentation
 * - onset/nucleus/coda assignment
 * - stress propagation
 * - phrase boundary flags
 * - sentence-level pitch contour
 * - per-phone duration, amplitude, and pitch scaling
 */
ProsodyPlan build_prosody_plan(const std::string& phoneme_string,SentenceType sentence_type);

/**
 * @brief Returns a human-readable description of a prosody plan.
 *
 * @param plan Prosody plan to describe.
 *
 * @return Diagnostic string.
 *
 * @details
 * Useful for `-debug-text` output and for unit-testing prosody behavior.
 */
std::string describe_prosody_plan(const ProsodyPlan& plan);

/**
 * @brief Schedules speech frames using neutral sentence intonation.
 *
 * @param phoneme_string Whitespace-separated phoneme stream.
 *
 * @return Sequence of `SpeechFrame` objects.
 *
 * @note
 * This is a convenience wrapper around `schedule_prosody_frames()`.
 */
std::vector<SpeechFrame> schedule_phoneme_frames(const std::string& phoneme_string);

std::vector<SpeechFrame> schedule_prosody_frames(const std::string& phoneme_string, SentenceType sentence_type);
