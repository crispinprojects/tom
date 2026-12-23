/**
 * @file scheduler.cpp
 * @ingroup tom
 * @brief Implementation of phoneme scheduling, syllabification, and prosody planning.
 *
 * @details
 * This module converts phoneme strings into scheduled speech frames.
 *
 * It is responsible for:
 * - finding phoneme acoustic rules
 * - identifying pause tokens
 * - building syllables from consonant/vowel sequences
 * - assigning onset/nucleus/coda roles
 * - applying stress-based timing and amplitude scaling
 * - applying sentence-level intonation
 * - producing the ordered `SpeechFrame` list consumed by the wave generator
 *
 * The implementation is intentionally deterministic and portable.
 *
 * @copyright 2026 <Alan Crispin>
 * @note License: GPL-3.0-or-later
 */

#include "scheduler.hpp"
#include "lookup_tables.hpp"

#include <algorithm>
#include <cstddef>
#include <sstream>
#include <string>
#include <vector>
#include <type_traits>


/**
 * @brief Scheduler configuration state.
 *
 * @details
 * Holds the user-supplied speech controls used by the scheduling functions.
 *
 * - `speed`: speaking speed control.
 *   Higher values generally produce shorter frame durations.
 * - `pitch`: base pitch target.
 * - `mouth`: reserved for future mouth/openness control.
 * - `throat`: reserved for future throat/tension control.
 *
 * @note
 * This object has static storage duration and internal linkage.
 */
static struct SchedulerContext {
    std::uint8_t speed = 72;
    std::uint8_t pitch = 64;
    std::uint8_t mouth = 0;
    std::uint8_t throat = 0;
} ctx;


/**
 * @brief Finds the acoustic rule table entry for a phoneme name.
 *
 * @param name Clean phoneme name, e.g. `"IH"`, `"K"`, `"NG"`.
 *
 * @return Pointer to the matching descriptor, or `nullptr` if not found.
 */
static const PhonemeDescriptor* find_phoneme_rules(const std::string& name) {
    for (const auto& rule : tom_phoneme_rules) {
        if (name == rule.name) {
            return &rule;
        }
    }
    return nullptr;
}

/**
 * @brief Splits a string into whitespace-delimited tokens.
 *
 * @param input Input string.
 *
 * @return Vector of tokens.
 */
static std::vector<std::string> split_whitespace(const std::string& input) {
    std::vector<std::string> tokens;
    std::istringstream iss(input);
    std::string token;

    while (iss >> token) {
        tokens.push_back(token);
    }

    return tokens;
}

/**
 * @brief Linearly interpolates two 16-bit values.
 *
 * @param from Starting value.
 * @param to   Ending value.
 * @param t    Interpolation factor in `[0, 1]`.
 *
 * @return Interpolated value.
 */
static std::uint16_t lerp_u16(std::uint16_t from, std::uint16_t to, float t) {
    int a = static_cast<int>(from);
    int b = static_cast<int>(to);

    int result = a + static_cast<int>((b - a) * t);

    if (result < 0) {
        result = 0;
    }
    if (result > 65535) {
        result = 65535;
    }

    return static_cast<std::uint16_t>(result);
}

/**
 * @brief Linearly interpolates two floating-point values with clamping.
 *
 * @param from Starting value.
 * @param to   Ending value.
 * @param t    Interpolation factor, clamped to `[0, 1]`.
 *
 * @return Interpolated value.
 */
static float lerp_float(float from, float to, float t) {
    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }
    return from + (to - from) * t;
}

/**
 * @brief Returns `true` if the token is a silence/pause token.
 *
 * @param token Token string.
 *
 * @return `true` for `SIL`, `SIL_SHORT`, `SIL_MEDIUM`, or `SIL_LONG`.
 */
bool is_sil_pause_token(const std::string& token) {
    return token == "SIL" ||
    token == "SIL_SHORT" ||
    token == "SIL_MEDIUM" ||
    token == "SIL_LONG";
}

/**
 * @brief Returns the pause level for a silence token.
 *
 * @param token Token to test.
 *
 * @return Pause level: `0`, `1`, `2`, or `3`.
 */
int sil_pause_level(const std::string& token) {
    if (token == "SIL" || token == "SIL_SHORT") {
        return 1;
    }
    if (token == "SIL_MEDIUM") {
        return 2;
    }
    if (token == "SIL_LONG") {
        return 3;
    }
    return 0;
}

/**
 * @brief Returns the base duration for a pause token.
 *
 * @param token Silence/pause token.
 *
 * @return Base duration in scheduler time units.
 *
 * @details
 * Longer pauses are used for sentence-final boundaries.
 */
static float pause_base_duration(const std::string& token) {
    int level = sil_pause_level(token);
    if (level >= 3) {
        return 20.0f;
    }
    if (level == 2) {
        return 12.0f;
    }
    return 6.0f;
}

/**
 * @brief Applies articulatory hints to a speech frame.
 *
 * @param name  Clean phoneme name.
 * @param frame Frame to modify.
 *
 * @details
 * Sets:
 * - plosive burst behavior
 * - fricative noise behavior
 * - aspiration
 * - voiced/unvoiced flags
 * - noise gain
 */
static void apply_frame_hints(const std::string& name, SpeechFrame& frame) {
    frame.voiced = (frame.type == PhonemeType::Voiced);
    frame.plosive = false;
    frame.fricative = false;
    frame.noise_gain = 0.0f;
    frame.aspiration = 0.0f;

    if (name == "P" || name == "T" || name == "K" ||
        name == "B" || name == "D" || name == "G") {

        frame.plosive = true;
    frame.noise_gain = 0.35f;

    if (name == "P" || name == "T" || name == "K") {
        frame.aspiration = 0.25f;
    } else {
        frame.aspiration = 0.08f;
    }

    // Voiced plosives should use the glottal source.
    if (name == "B" || name == "D" || name == "G") {
        frame.voiced = true;
    }

    return;
        }

        if (name == "F") {
            frame.fricative = true;
            frame.noise_gain = 0.42f;
            frame.aspiration = 0.18f;
            return;
        }

        if (name == "TH" || name == "DH") {
            frame.fricative = true;
            frame.noise_gain = 0.38f;
            frame.aspiration = 0.12f;

            if (name == "DH") {
                frame.voiced = true;
            } else {
                frame.voiced = false;
            }

            return;
        }

        if (name == "S" || name == "Z" || name == "SH" || name == "ZH") {
            frame.fricative = true;
            frame.noise_gain = 0.55f;
            frame.aspiration = 0.10f;

            if (name == "Z" || name == "ZH") {
                frame.voiced = true;
            } else {
                frame.voiced = false;
            }

            return;
        }

        if (name == "CH" || name == "JH") {
            frame.fricative = true;
            frame.noise_gain = 0.55f;
            frame.aspiration = 0.12f;

            if (name == "JH") {
                frame.voiced = true;
            } else {
                frame.voiced = false;
            }

            return;
        }

        if (name == "H" || name == "HH") {
            frame.fricative = true;
            frame.noise_gain = 0.30f;
            frame.aspiration = 0.18f;

            if (name == "HH") {
                frame.voiced = false;
            }

            return;
        }

        if (name == "V" || name == "Z" || name == "ZH") {
            frame.fricative = true;
            frame.noise_gain = 0.18f;
            frame.aspiration = 0.04f;
            frame.voiced = true;
            return;
        }

        if (name == "M" || name == "N" || name == "NG") {
            frame.noise_gain = 0.02f;
            frame.aspiration = 0.0f;
            return;
        }

        if (name == "W" || name == "Y" || name == "R" || name == "L" || name == "EL") {
            frame.noise_gain = 0.04f;
            frame.aspiration = 0.0f;
            return;
        }

        if (frame.voiced) {
            frame.noise_gain = 0.015f;
            frame.aspiration = 0.0f;
        }
}

/**
 * @brief Scales a formant amplitude value in-place.
 *
 * @tparam T Numeric amplitude type, for example `std::uint8_t`,
 *           `std::uint16_t`, or `float`.
 *
 * @param[in,out] amp Amplitude value to scale.
 * @param scale       Multiplicative scale factor.
 *
 * @details
 * This is a function template so the same scaling logic can be used for
 * different numeric amplitude storage types.
 *
 * If `scale` is zero or negative, the amplitude is forced to zero.
 *
 * The maximum allowed amplitude is selected at compile time based on `T`:
 * - floating-point types: clamped to `255`
 * - 1-byte integer types: clamped to `255`
 * - 2-byte integer types: clamped to `65535`
 * - larger integer types: clamped to `1,000,000,000`
 *
 * @note
 * The implementation assumes that `T` is an arithmetic type that can be
 * converted to and from `float`.
 */
template <typename T>
static void scale_formant_amplitude(T& amp, float scale) {
    if (scale <= 0.0f) {
        amp = T(0);
        return;
    }

    float v = static_cast<float>(amp) * scale;

    float max_amp = 255.0f;

    if constexpr (!std::is_floating_point_v<T>) {
        if constexpr (sizeof(T) > 1 && sizeof(T) <= 2) {
            max_amp = 65535.0f;
        } else if constexpr (sizeof(T) > 2) {
            max_amp = 1000000000.0f;
        }
    }

    if (v < 0.0f) {
        v = 0.0f;
    }
    if (v > max_amp) {
        v = max_amp;
    }

    if constexpr (std::is_floating_point_v<T>) {
        amp = static_cast<T>(v);
    } else {
        amp = static_cast<T>(static_cast<int>(v));
    }
}

/**
 * @brief Scales all six formant amplitudes in a speech frame.
 *
 * @param[in,out] frame Speech frame to modify.
 * @param scale        Multiplicative amplitude scale.
 *
 * @details
 * Applies the same amplitude scale to all formant resonator amplitudes:
 * `f1.amplitude` through `f6.amplitude`.
 *
 * This is used during scheduling to apply syllable-level, phone-level,
 * and envelope-based amplitude changes.
 */
static void scale_frame_amplitudes(SpeechFrame& frame, float scale)
{
    scale_formant_amplitude(frame.f1.amplitude, scale);
    scale_formant_amplitude(frame.f2.amplitude, scale);
    scale_formant_amplitude(frame.f3.amplitude, scale);
    scale_formant_amplitude(frame.f4.amplitude, scale);
    scale_formant_amplitude(frame.f5.amplitude, scale);
    scale_formant_amplitude(frame.f6.amplitude, scale);
}

/**
 * @brief Parses a stressed phoneme token into clean name and stress level.
 *
 * @param token  Input token, e.g. `"IH1"`.
 * @param clean  Output clean phoneme name, e.g. `"IH"`.
 * @param stress Output stress level: `0`, `1`, or `2`.
 *
 * @return `true` if a valid phoneme name was extracted.
 */
static bool parse_stress_token(const std::string& token, std::string& clean, int& stress) {
    clean.clear();
    clean.reserve(16);
    stress = 0;

    for (std::size_t m = 0; m < token.size() && m < 15; ++m) {
        char c = token[m];

        if (c == '1') {
            stress = 1;
        } else if (c == '2') {
            stress = 2;
        } else if (c == '0') {
            stress = 0;
        } else if (clean.size() < 15) {
            clean.push_back(c);
        }
    }

    return !clean.empty();
}

/**
 * @brief Returns `true` if the phoneme name is vowel-like.
 *
 * @param name Clean phoneme name.
 *
 * @return `true` if the phoneme can function as a syllable nucleus.
 */
static bool is_vowel_like_name(const std::string& name) {
    static const char* vowels[] = {
        "AA",
        "AE",
        "AH",
        "AO",
        "AW",
        "EH",
        "EI",
        "IH",
        "IY",
        "OW",
        "OY",
        "UH",
        "UW",
        "UX",
        "ER",
        "EL",
        "AY",
        "EY"
    };

    for (const char* v : vowels) {
        if (name == v) {
            return true;
        }
    }

    return false;
}

/**
 * @brief Internal representation of one phoneme token during prosody planning.
 *
 * @details
 * This is not the same as a final `ProsodyPhonePlan`.
 * It is a temporary structure used while the scheduler builds syllables
 * and assigns prosodic roles.
 *
 * Fields:
 * - `raw`: original token, including any stress suffix
 * - `clean`: phoneme name without the stress suffix
 * - `stress`: extracted stress level, typically `0`, `1`, or `2`
 * - `desc`: pointer to the acoustic descriptor for the phoneme
 * - `vowel_like`: `true` if the phoneme can act as a syllable nucleus
 */
struct PhoneItem {
    std::string raw;
    std::string clean;
    int stress = 0;
    const PhonemeDescriptor* desc = nullptr;
    bool vowel_like = false;
};

/**
 * @brief Creates a `ProsodyPhonePlan` from an internal `PhoneItem`.
 *
 * @param item Internal phoneme item.
 * @param role Syllable role for the phone, for example:
 *             `"onset"`, `"nucleus"`, `"coda"`, or `"other"`.
 *
 * @return A `ProsodyPhonePlan` with the role assigned.
 *
 * @details
 * This helper copies the basic phone information and adds the syllable
 * role used later for duration, amplitude, and pitch scaling.
 */
static ProsodyPhonePlan make_phone_plan(const PhoneItem& item, const char* role) {
    ProsodyPhonePlan phone;
    phone.raw = item.raw;
    phone.clean = item.clean;
    phone.stress = item.stress;
    phone.role = role;
    return phone;
}

/**
 * @brief Returns `true` if the token marks a word boundary.
 *
 * @param token Token to test.
 *
 * @return `true` if the token is `WBD`, otherwise `false`.
 *
 * @details
 * Word boundaries separate words for syllabification but do not create
 * audible pauses by themselves.
 */
static bool is_word_boundary_token(const std::string& token) {
    return token == "WBD";
}

/**
 * @brief Returns the number of consonants to assign as coda.
 *
 * @param count Number of consonants between the previous vowel and the
 *              current vowel.
 *
 * @return Number of consonants to treat as the coda of the preceding
 *         syllable.
 *
 * @details
 * This uses a simple rule:
 * - zero consonants: no coda
 * - one consonant: no coda, it becomes onset
 * - two or more consonants: up to two consonants become coda
 *
 * The remaining consonants are treated as onset for the next syllable.
 */
static std::size_t between_coda_count(std::size_t count) {
    if (count <= 1) {
        return 0;
    }

    return std::min<std::size_t>(2, count - 1);
}

/**
 * @brief Returns the number of consonants to assign as onset.
 *
 * @param count Number of consonants between the previous vowel and the
 *              current vowel.
 *
 * @return Number of consonants to treat as the onset of the following
 *         syllable.
 *
 * @details
 * This is the complement of `between_coda_count()`.
 *
 * For example, if there are three consonants between vowels and two are
 * assigned as coda, then one is assigned as onset.
 */
static std::size_t between_onset_count(std::size_t count) {
    if (count == 0) {
        return 0;
    }

    return count - between_coda_count(count);
}

/**
 * @brief Builds syllables for a word or phoneme segment.
 *
 * @param phones Ordered phone items.
 *
 * @return Vector of syllables.
 *
 * @details
 * Syllabification is rule-based:
 * - one syllable per vowel nucleus where possible
 * - consonants before the first vowel become onset
 * - consonants between vowels are split into coda/onset
 * - final consonants become coda
 * - consonant-only chunks are treated as one syllable-like unit
 */
static std::vector<ProsodySyllable> build_syllables_for_segment(const std::vector<PhoneItem>& phones) {
    std::vector<ProsodySyllable> syllables;

    if (phones.empty()) {
        return syllables;
    }

    std::vector<std::size_t> vowel_indices;
    for (std::size_t i = 0; i < phones.size(); ++i) {
        if (phones[i].vowel_like) {
            vowel_indices.push_back(i);
        }
    }

    // Consonant-only chunk: treat as one unstressed syllable-like unit.
    if (vowel_indices.empty()) {
        ProsodySyllable syl;
        for (const auto& phone : phones) {
            syl.phones.push_back(make_phone_plan(phone, "other"));
        }

        int max_stress = 0;
        for (const auto& phone : phones) {
            if (phone.stress > max_stress) {
                max_stress = phone.stress;
            }
        }
        syl.stress = max_stress;
        syl.nucleus.clear();

        syllables.push_back(std::move(syl));
        return syllables;
    }

    // Create one syllable per vowel nucleus.
    syllables.reserve(vowel_indices.size());

    for (std::size_t i = 0; i < vowel_indices.size(); ++i) {
        std::size_t v = vowel_indices[i];
        ProsodySyllable syl;

        syl.nucleus = phones[v].clean;

        if (i == 0) {
            // Initial consonants before the first vowel are onset.
            for (std::size_t j = 0; j < v; ++j) {
                syl.phones.push_back(make_phone_plan(phones[j], "onset"));
            }
        } else {
            // Consonants between previous vowel and current vowel.
            std::size_t seg_start = vowel_indices[i - 1] + 1;
            std::size_t seg_end = v;
            std::size_t count = seg_end - seg_start;

            std::size_t onset_count = between_onset_count(count);
            std::size_t onset_start = seg_end - onset_count;

            for (std::size_t idx = onset_start; idx < seg_end; ++idx) {
                syl.phones.push_back(make_phone_plan(phones[idx], "onset"));
            }
        }

        // Nucleus.
        syl.phones.push_back(make_phone_plan(phones[v], "nucleus"));

        int max_stress = 0;
        for (const auto& phone : phones) {
            if (phone.stress > max_stress) {
                max_stress = phone.stress;
            }
        }
        syl.stress = max_stress;

        syllables.push_back(std::move(syl));
    }

    // Add codas between vowels.
    for (std::size_t i = 0; i + 1 < vowel_indices.size(); ++i) {
        std::size_t seg_start = vowel_indices[i] + 1;
        std::size_t seg_end = vowel_indices[i + 1];
        std::size_t count = seg_end - seg_start;

        std::size_t coda_count = between_coda_count(count);

        if (coda_count > 0) {
            for (std::size_t idx = seg_start; idx < seg_start + coda_count; ++idx) {
                syllables[i].phones.push_back(make_phone_plan(phones[idx], "coda"));
            }
        }
    }

    // Add final coda after the last vowel.
    for (std::size_t j = vowel_indices.back() + 1; j < phones.size(); ++j) {
        syllables.back().phones.push_back(make_phone_plan(phones[j], "coda"));
    }

    // Final stress pass.
    for (auto& syl : syllables) {
        int max_stress = 0;
        for (const auto& phone : syl.phones) {
            if (phone.stress > max_stress) {
                max_stress = phone.stress;
            }
        }
        syl.stress = max_stress;
    }

    return syllables;
}

/**
 * @brief Computes a sentence-level pitch contour offset.
 *
 * @param sentence_type Sentence intonation type.
 * @param pos           Normalized position in sentence, `0..1`.
 * @param final_syllable `true` if this is the final syllable.
 *
 * @return Pitch offset in semitone-like scheduler units.
 *
 * @details
 * The contour is intentionally coarse:
 * - declarative: falling
 * - question: rising, with final boost
 * - exclamation: falling with emphasis
 * - neutral: mild falling
 */
static float sentence_contour_for(
    SentenceType sentence_type,
    float pos,
    bool final_syllable)
{
    switch (sentence_type) {
        case SentenceType::Declarative:
        {
            float contour = 3.0f - 7.0f * pos;

            if (final_syllable) {
                contour -= 1.5f;
            }

            return contour;
        }

        case SentenceType::Question:
        {
            float contour = -2.0f + 9.0f * pos;

            if (final_syllable) {
                contour += 4.0f;
            }

            return contour;
        }

        case SentenceType::Exclamation:
        {
            float contour = 6.0f - 10.0f * pos;

            if (final_syllable) {
                contour -= 3.0f;
            }

            return contour;
        }

        case SentenceType::Neutral:
        default:
        {
            float contour = 1.0f - 4.0f * pos;

            if (final_syllable) {
                contour -= 1.0f;
            }

            return contour;
        }
    }
}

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
ProsodyPlan build_prosody_plan(const std::string& phoneme_string,SentenceType sentence_type)
{
    ProsodyPlan plan;
    plan.sentence_type = sentence_type;

    std::string cleaned;
    cleaned.reserve(phoneme_string.size());

    for (char c : phoneme_string) {
        if (c != '[' && c != ']') {
            cleaned.push_back(c);
        }
    }

    std::vector<std::string> raw_tokens = split_whitespace(cleaned);

    struct WordChunk {
        std::vector<PhoneItem> phones;
    };

    struct Phrase {
        std::vector<WordChunk> words;
    };

    std::vector<Phrase> phrases;

    Phrase current_phrase;
    WordChunk current_word;
    bool phrase_has_words = false;

    for (const auto& raw : raw_tokens) {
        // Pause token: phrase boundary.
        if (sil_pause_level(raw) > 0) {
            if (!current_word.phones.empty()) {
                current_phrase.words.push_back(std::move(current_word));
                phrase_has_words = true;
                current_word = WordChunk{};
            }

            if (phrase_has_words) {
                phrases.push_back(std::move(current_phrase));
                current_phrase = Phrase{};
                phrase_has_words = false;
            }

            continue;
        }

        // Word boundary token: syllabification boundary, not a pause.
        if (is_word_boundary_token(raw)) {
            if (!current_word.phones.empty()) {
                current_phrase.words.push_back(std::move(current_word));
                phrase_has_words = true;
                current_word = WordChunk{};
            }

            continue;
        }

        std::string clean;
        int stress = 0;

        if (!parse_stress_token(raw, clean, stress)) {
            continue;
        }

        const PhonemeDescriptor* desc = find_phoneme_rules(clean);
        if (!desc) {
            continue;
        }

        PhoneItem item;
        item.raw = raw;
        item.clean = clean;
        item.stress = stress;
        item.desc = desc;
        item.vowel_like = is_vowel_like_name(clean);

        current_word.phones.push_back(std::move(item));
    }

    if (!current_word.phones.empty()) {
        current_phrase.words.push_back(std::move(current_word));
        phrase_has_words = true;
    }

    if (phrase_has_words) {
        phrases.push_back(std::move(current_phrase));
    }

    // Build syllables word by word.
    for (const auto& phrase : phrases) {
        std::size_t first_syllable = plan.syllables.size();

        for (const auto& word : phrase.words) {
            std::vector<ProsodySyllable> syllables =
            build_syllables_for_segment(word.phones);

            for (auto& syl : syllables) {
                plan.syllables.push_back(std::move(syl));
            }
        }

        std::size_t last_syllable = plan.syllables.size();

        if (last_syllable > first_syllable) {
            plan.syllables[first_syllable].phrase_start = true;
            plan.syllables[last_syllable - 1].phrase_end = true;
        }
    }

    if (plan.syllables.empty()) {
        return plan;
    }

    plan.syllables.back().final_syllable = true;

    const int total_syllables = static_cast<int>(plan.syllables.size());

    for (int i = 0; i < total_syllables; ++i) {
        auto& syl = plan.syllables[i];

        float pos = (total_syllables > 1)
        ? static_cast<float>(i) / static_cast<float>(total_syllables - 1)
        : 0.5f;

        bool final_syllable = syl.final_syllable;

        float stress_accent = 0.0f;
        if (syl.stress == 1) {
            stress_accent = 7.0f;
        } else if (syl.stress == 2) {
            stress_accent = 3.5f;
        }

        float contour = sentence_contour_for(sentence_type, pos, final_syllable);

        if (syl.phrase_start) {
            stress_accent += 2.0f;
        }

        if (final_syllable && sentence_type == SentenceType::Question) {
            stress_accent += 4.0f;
        }

        if (final_syllable && sentence_type == SentenceType::Exclamation) {
            stress_accent -= 4.0f;
        }

        float duration_scale = 1.0f;
        if (syl.stress == 1) {
            duration_scale = 1.45f;
        } else if (syl.stress == 2) {
            duration_scale = 1.15f;
        } else {
            duration_scale = 0.82f;
        }

        if (syl.phrase_start) {
            duration_scale *= 1.02f;
        }

        if (syl.phrase_end) {
            duration_scale *= 1.01f;
        }

        float amplitude_scale = 1.0f;
        if (syl.stress == 1) {
            amplitude_scale = 1.12f;
        } else if (syl.stress == 2) {
            amplitude_scale = 1.04f;
        } else {
            amplitude_scale = 0.90f;
        }

        if (syl.phrase_start) {
            amplitude_scale *= 1.02f;
        }

        if (final_syllable && sentence_type != SentenceType::Exclamation) {
            amplitude_scale *= 0.97f;
        }

        syl.duration_scale = duration_scale;
        syl.amplitude_scale = amplitude_scale;
        syl.pitch_offset = stress_accent + contour;

        // Propagate syllable prosody to phones.
        for (auto& phone : syl.phones) {
            phone.phrase_start = syl.phrase_start;
            phone.phrase_end = syl.phrase_end;
            phone.final_syllable = syl.final_syllable;

            if (phone.role == "nucleus") {
                phone.duration_scale = syl.duration_scale * 1.10f;
                phone.amplitude_scale = syl.amplitude_scale * 1.08f;
                phone.pitch_offset = syl.pitch_offset;
            } else if (phone.role == "onset") {
                phone.duration_scale = syl.duration_scale * 0.96f;
                phone.amplitude_scale = syl.amplitude_scale * 0.97f;
                phone.pitch_offset = syl.pitch_offset - 1.5f;
            } else if (phone.role == "coda") {
                phone.duration_scale = syl.duration_scale * 0.92f;
                phone.amplitude_scale = syl.amplitude_scale * 0.95f;
                phone.pitch_offset = syl.pitch_offset - 1.0f;
            } else {
                phone.duration_scale = syl.duration_scale;
                phone.amplitude_scale = syl.amplitude_scale;
                phone.pitch_offset = syl.pitch_offset;
            }

            if (phone.pitch_offset < -20.0f) {
                phone.pitch_offset = -20.0f;
            }
            if (phone.pitch_offset > 30.0f) {
                phone.pitch_offset = 30.0f;
            }
        }
    }

    return plan;
}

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
std::string describe_prosody_plan(const ProsodyPlan& plan) {
    std::ostringstream oss;

    oss << "Prosody plan: "
    << plan.syllables.size()
    << " syllables\n";

    for (std::size_t i = 0; i < plan.syllables.size(); ++i) {
        const auto& syl = plan.syllables[i];

        oss << "  [" << i << "]";

        if (!syl.nucleus.empty()) {
            oss << " nucleus=" << syl.nucleus;
        }

        oss << " stress=" << syl.stress;

        if (syl.phrase_start) {
            oss << " phrase_start";
        }
        if (syl.phrase_end) {
            oss << " phrase_end";
        }
        if (syl.final_syllable) {
            oss << " final";
        }

        oss << " dur=" << syl.duration_scale
        << " amp=" << syl.amplitude_scale
        << " pitch_off=" << syl.pitch_offset
        << " phones:";

        for (const auto& phone : syl.phones) {
            oss << " " << phone.clean << "(" << phone.role << ")";
        }

        oss << "\n";
    }

    return oss.str();
}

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
    std::uint8_t mouth,
    std::uint8_t throat)
{
    ctx.speed = speed;
    ctx.pitch = pitch;
    ctx.mouth = mouth;
    ctx.throat = throat;
}

/**
 * @brief Normalizes a phoneme stream by coalescing duplicate pause tokens.
 *
 * @param input  Input phoneme string.
 * @param output Output normalized phoneme string.
 *
 * @return `true` on success.
 *
 * @details
 * This function performs light phoneme-stream normalization before
 * syllable planning.
 *
 * It:
 * - splits the input into whitespace-separated tokens
 * - preserves non-pause tokens in order
 * - coalesces consecutive pause tokens
 * - keeps the strongest pause token when multiple pause tokens appear
 * - writes the normalized token stream to `output`
 *
 * @note
 * Despite the name, this function does not perform full syllabification.
 * Full syllable construction is performed by `build_prosody_plan()` and
 * `build_syllables_for_segment()`.
 */
bool syllabify_phonemes(const std::string& input, std::string& output)
{
    output.clear();

    if (input.empty()) {
        return true;
    }

    std::vector<std::string> tokens = split_whitespace(input);

    if (tokens.empty()) {
        return true;
    }

    std::vector<std::string> normalized;
    normalized.reserve(tokens.size());

    bool pending_pause = false;
    std::string pending_pause_token;
    int pending_pause_level = 0;

    for (const auto& tok : tokens) {
        int level = sil_pause_level(tok);

        if (level == 0) {
            if (pending_pause) {
                if (!normalized.empty()) {
                    normalized.push_back(pending_pause_token);
                }

                pending_pause = false;
                pending_pause_token.clear();
                pending_pause_level = 0;
            }

            normalized.push_back(tok);
        } else {
            if (!pending_pause) {
                pending_pause = true;
                pending_pause_token = tok;
                pending_pause_level = level;
            } else if (level > pending_pause_level) {
                pending_pause_level = level;
                pending_pause_token = tok;
            }
        }
    }

    if (pending_pause && !normalized.empty()) {
        normalized.push_back(pending_pause_token);
    }

    // Defensive fallback.
    if (normalized.empty()) {
        normalized = tokens;
    }

    std::string out;
    for (std::size_t i = 0; i < normalized.size(); ++i) {
        if (i != 0) {
            out.push_back(' ');
        }
        out += normalized[i];
    }

    output = out;
    return true;
}

/**
 * @brief Schedules prosody-aware speech frames from a phoneme string.
 *
 * @param phoneme_string Whitespace-separated phoneme stream.
 * @param sentence_type  Sentence intonation type.
 *
 * @return Ordered vector of `SpeechFrame` objects ready for waveform
 *         rendering.
 *
 * @details
 * This is the main scheduling entry point used by the command-line
 * frontend.
 *
 * The function:
 * - removes bracket characters from the phoneme stream
 * - builds a `ProsodyPlan`
 * - flattens the prosody plan into an ordered per-phone sequence
 * - iterates over the raw phoneme tokens
 * - inserts silence frames for `SIL*` pause tokens
 * - applies word-boundary relaxation for `WBD`
 * - applies duration scaling
 * - applies formant smoothing
 * - applies pitch targets and intonation offsets
 * - applies amplitude scaling
 * - applies plosive/fricative articulatory hints
 * - produces the final `SpeechFrame` sequence
 *
 * @note
 * The generated frame list is capped at `2000` frames to avoid runaway
 * scheduling in constrained environments.
 */
std::vector<SpeechFrame> schedule_prosody_frames(
    const std::string& phoneme_string,
    SentenceType sentence_type)
{
    std::string cleaned;
    cleaned.reserve(phoneme_string.size());

    for (char c : phoneme_string) {
        if (c != '[' && c != ']') {
            cleaned.push_back(c);
        }
    }

    ProsodyPlan plan = build_prosody_plan(phoneme_string, sentence_type);

    std::vector<const ProsodyPhonePlan*> flat_plan;
    flat_plan.reserve(128);

    for (const auto& syl : plan.syllables) {
        for (const auto& phone : syl.phones) {
            flat_plan.push_back(&phone);
        }
    }

    std::vector<std::string> raw_tokens = split_whitespace(cleaned);

    std::vector<SpeechFrame> frames;
    frames.reserve(2000);

    std::uint16_t last_vowel_f1 = 500;
    std::uint16_t last_vowel_f2 = 1500;
    std::uint16_t last_vowel_f3 = 2500;

    float duration_remainder = 0.0f;
    float last_pitch = static_cast<float>(ctx.pitch);

    std::size_t phone_plan_index = 0;

    for (const auto& raw : raw_tokens) {
        if (frames.size() >= 2000) {
            break;
        }

        if (raw == "WBD") {
            last_pitch = lerp_float(last_pitch, static_cast<float>(ctx.pitch), 0.35f);

            // Small word-boundary formant relaxation helps reduce “word gluing.”
            last_vowel_f1 = lerp_u16(last_vowel_f1, 500, 0.25f);
            last_vowel_f2 = lerp_u16(last_vowel_f2, 1500, 0.25f);
            last_vowel_f3 = lerp_u16(last_vowel_f3, 2500, 0.25f);

            continue;
        }

        int pause_level = sil_pause_level(raw);

        if (pause_level > 0) {
            float base_duration = pause_base_duration(raw);

            float raw_duration =
            (base_duration * static_cast<float>(256 - ctx.speed)) /
            128.0f;

            float total_duration_float = raw_duration + duration_remainder;
            int frame_duration = static_cast<int>(total_duration_float);
            duration_remainder =
            total_duration_float - static_cast<float>(frame_duration);

            if (frame_duration <= 0) {
                frame_duration = 1;
            }

            for (int k = 0; k < frame_duration && frames.size() < 2000; ++k) {
                SpeechFrame frame;
                frame.type = PhonemeType::Silence;
                frame.pitch = 0;
                frames.push_back(frame);
            }

            // Phrase boundary: relax pitch and formant target state.
            last_pitch = static_cast<float>(ctx.pitch) * 0.98f;
            last_vowel_f1 = lerp_u16(last_vowel_f1, 500, 0.35f);
            last_vowel_f2 = lerp_u16(last_vowel_f2, 1500, 0.35f);
            last_vowel_f3 = lerp_u16(last_vowel_f3, 2500, 0.35f);

            continue;
        }

        std::string clean;
        int stress = 0;

        if (!parse_stress_token(raw, clean, stress)) {
            continue;
        }

        const PhonemeDescriptor* desc = find_phoneme_rules(clean);
        if (!desc) {
            continue;
        }

        const ProsodyPhonePlan* pplan = nullptr;
        if (phone_plan_index < flat_plan.size()) {
            pplan = flat_plan[phone_plan_index++];
        }

        float duration_scale = 1.0f;
        float amplitude_scale = 1.0f;
        float pitch_offset = 0.0f;
        std::string role = "other";
        bool final_syllable = false;

        if (pplan) {
            duration_scale = pplan->duration_scale;
            amplitude_scale = pplan->amplitude_scale;
            pitch_offset = pplan->pitch_offset;
            role = pplan->role;
            final_syllable = pplan->final_syllable;
        } else {
            // Fallback if plan lookup fails for any reason.
            if (desc->type == PhonemeType::Voiced) {
                if (stress == 1) {
                    duration_scale = 1.45f;
                    amplitude_scale = 1.12f;
                    pitch_offset = 14.0f;
                } else if (stress == 2) {
                    duration_scale = 1.15f;
                    amplitude_scale = 1.04f;
                    pitch_offset = 7.0f;
                } else {
                    duration_scale = 0.82f;
                    amplitude_scale = 0.90f;
                    pitch_offset = 0.0f;
                }
            }
        }

        bool is_nucleus = (role == "nucleus") || is_vowel_like_name(clean);

        float base_duration = 14.0f;
        if (desc->type == PhonemeType::Noise) {
            base_duration = 6.0f;
        } else if (desc->type == PhonemeType::Silence) {
            base_duration = 4.0f;
        }

        base_duration *= duration_scale;

        // Give Diphthongs  a little more time to sound natural.
        if (clean == "AY" ||
            clean == "AW" ||
            clean == "EY" ||
            clean == "OY" ||
            clean == "OW") {
            base_duration *= 1.18f;
            }



        float raw_duration =
        (base_duration * static_cast<float>(256 - ctx.speed)) /
        128.0f;

        float total_duration_float = raw_duration + duration_remainder;
        int frame_duration = static_cast<int>(total_duration_float);
        duration_remainder =
        total_duration_float - static_cast<float>(frame_duration);

        if (frame_duration <= 0) {
            frame_duration = 1;
        }

        int smooth_frames = std::max(1, frame_duration / 6);
        if (is_nucleus) {
            smooth_frames = std::max(smooth_frames, frame_duration / 3);
        }

        for (int k = 0; k < frame_duration && frames.size() < 2000; ++k) {
            float ramp =
            (frame_duration > 1)
            ? static_cast<float>(k) / static_cast<float>(frame_duration - 1)
            : 0.0f;

            SpeechFrame frame;

            std::uint16_t target_f1 = desc->f1_hz;
            std::uint16_t target_f2 = desc->f2_hz;
            std::uint16_t target_f3 = desc->f3_hz;

            if (k < smooth_frames) {
                float blend_ramp =
                (smooth_frames > 1)
                ? static_cast<float>(k) / static_cast<float>(smooth_frames - 1)
                : 1.0f;

                target_f1 = lerp_u16(last_vowel_f1, desc->f1_hz, blend_ramp);
                target_f2 = lerp_u16(last_vowel_f2, desc->f2_hz, blend_ramp);
                target_f3 = lerp_u16(last_vowel_f3, desc->f3_hz, blend_ramp);
            }

            frame.f1.frequency = target_f1;
            frame.f2.frequency = target_f2;
            frame.f3.frequency = target_f3;

            frame.f4.frequency = desc->f4_hz;
            frame.f5.frequency = desc->f5_hz;
            frame.f6.frequency = desc->f6_hz;

            frame.f1.amplitude = desc->a1;
            frame.f2.amplitude = desc->a2;
            frame.f3.amplitude = desc->a3;
            frame.f4.amplitude = desc->a4;
            frame.f5.amplitude = desc->a5;
            frame.f6.amplitude = desc->a6;

            frame.f1.bandwidth = desc->b1;
            frame.f2.bandwidth = desc->b2;
            frame.f3.bandwidth = desc->b3;
            frame.f4.bandwidth = desc->b4;
            frame.f5.bandwidth = desc->b5;
            frame.f6.bandwidth = desc->b6;

            const std::uint16_t MIN_BANDWIDTH = 40;

            if (frame.f1.bandwidth < MIN_BANDWIDTH) frame.f1.bandwidth = MIN_BANDWIDTH;
            if (frame.f2.bandwidth < MIN_BANDWIDTH) frame.f2.bandwidth = MIN_BANDWIDTH;
            if (frame.f3.bandwidth < MIN_BANDWIDTH) frame.f3.bandwidth = MIN_BANDWIDTH;
            if (frame.f4.bandwidth < MIN_BANDWIDTH) frame.f4.bandwidth = MIN_BANDWIDTH;
            if (frame.f5.bandwidth < MIN_BANDWIDTH) frame.f5.bandwidth = MIN_BANDWIDTH;
            if (frame.f6.bandwidth < MIN_BANDWIDTH) frame.f6.bandwidth = MIN_BANDWIDTH;

            scale_frame_amplitudes(frame, amplitude_scale);

            frame.type = desc->type;
            apply_frame_hints(clean, frame);

            float target_pitch = static_cast<float>(ctx.pitch) + pitch_offset;

            if (target_pitch < 20.0f) {
                target_pitch = 20.0f;
            }
            if (target_pitch > 600.0f) {
                target_pitch = 600.0f;
            }

            float frame_pitch = lerp_float(last_pitch, target_pitch, 0.45f);

            float within_phone_ramp = 1.0f;

            if (is_nucleus && final_syllable && sentence_type == SentenceType::Question) {
                within_phone_ramp = 1.0f + 0.025f * ramp;
            } else if (is_nucleus) {
                within_phone_ramp = 1.0f - 0.020f * ramp;
            } else {
                within_phone_ramp = 1.0f - 0.010f * ramp;
            }

            float actual_pitch = frame_pitch * within_phone_ramp;

            if (actual_pitch < 20.0f) {
                actual_pitch = 20.0f;
            }
            if (actual_pitch > 600.0f) {
                actual_pitch = 600.0f;
            }

            frame.pitch = static_cast<std::uint16_t>(actual_pitch);
            last_pitch = actual_pitch;

            float attack = 1.0f;
            float release = 1.0f;

            if (frame.type != PhonemeType::Silence && frame_duration > 2) {
                float t = static_cast<float>(k) / static_cast<float>(frame_duration - 1);
                attack = std::min(1.0f, t / 0.22f);
                release = std::min(1.0f, (1.0f - t) / 0.35f);
            }

            float env = std::min(attack, release);

            if (frame.plosive && k < 3) {
                int remain = frame_duration - k;
                if (remain < 0) {
                    remain = 0;
                }

                float p_floor = 0.75f * std::min(1.0f, static_cast<float>(remain) / 3.0f);
                env = std::max(env, p_floor);
            }

            if (frame.fricative) {
                // Release-aware floor avoids a hard cut at the end of fricatives.
                env = std::max(env, 0.80f * release);
            }

            scale_frame_amplitudes(frame, env);
            frame.noise_gain *= env;
            frame.aspiration *= env;

            frames.push_back(frame);
        }

        if (is_nucleus) {
            last_vowel_f1 = desc->f1_hz;
            last_vowel_f2 = desc->f2_hz;
            last_vowel_f3 = desc->f3_hz;
        }
    }

    return frames;
}

/**
 * @brief Schedules speech frames using neutral sentence intonation.
 *
 * @param phoneme_string Whitespace-separated phoneme stream.
 *
 * @return Ordered vector of `SpeechFrame` objects ready for waveform
 *         rendering.
 *
 * @details
 * Convenience wrapper around `schedule_prosody_frames()`.
 *
 * This is useful when the caller does not need sentence-type-specific
 * intonation and wants to use the default neutral contour.
 */
std::vector<SpeechFrame> schedule_phoneme_frames(
    const std::string& phoneme_string)
{
    return schedule_prosody_frames(phoneme_string, SentenceType::Neutral);
}
