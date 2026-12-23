/**
 * @file text_frontend.hpp
 * @ingroup tom
 * @brief Text frontend interface for TOM.
 *
 * @details
 * The text frontend prepares raw user text for phoneme generation.
 *
 * Responsibilities:
 * - debug flag control
 * - pronunciation override lookup
 * - rule-based grapheme-to-phoneme fallback
 * - text normalization
 * - email, time, number, and abbreviation handling
 * - full phrase-to-phoneme conversion
 *
 * The output is a whitespace-separated phoneme stream compatible with
 * the scheduler.
 *
 * @copyright 2026 <Alan Crispin>
 * @note License: GPL-3.0-or-later
 * @see dictionary.hpp, scheduler.hpp
 */
#pragma once

#include <string>

/**
 * @brief Normalizes raw text before lexicon lookup.
 *
 * Handles:
 * - uppercasing
 * - emails
 * - times
 * - ordinals
 * - decimals
 * - percentages
 * - common abbreviations
 * - common contractions
 */
std::string normalize_text(const std::string& input);

/**
 * @brief Converts a phrase to TOM phoneme tokens.
 *
 * Pipeline:
 * raw phrase
 *   -> normalize_text()
 *   -> tokenize
 *   -> dictionary lookup
 *   -> cleaned lookup
 *   -> pronunciation override
 *   -> G2P fallback
 *   -> phoneme token string with WBD and SIL pauses
 */
std::string text_to_phonemes(const std::string& input_phrase);

/**
 * @brief Rule-based fallback for unknown words.
 */
std::string g2p_fallback(const std::string& word);

/**
 * @brief Enables or disables LEXICON / OVERRIDE / G2P debug output.
 */
void set_text_frontend_debug(bool enabled);

/**
 * @brief Returns a forced pronunciation for a word, or empty string if none exists.
 */
std::string pronunciation_override(const std::string& word);
