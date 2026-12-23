/**
 * @file text_frontend.cpp
 * @ingroup tom
 * @brief Implementation of text normalization, lexicon lookup, and G2P fallback.
 *
 * @details
 * This module implements the front end of the TOM pipeline.
 *
 * It converts user-visible text into a normalized form and then into
 * an ARPAbet-style phoneme stream.
 *
 * Main features:
 * - uppercase normalization
 * - email address expansion
 * - time normalization
 * - number normalization
 * - ordinal normalization
 * - percentage normalization
 * - common abbreviation handling
 * - contraction expansion
 * - dictionary lookup
 * - pronunciation overrides
 * - rule-based G2P fallback
 *
 * The output is consumed by the scheduler.
 *
 * @copyright 2026 <Alan Crispin>
 * @note License: GPL-3.0-or-later
 */

#include "text_frontend.hpp"
#include "dictionary.hpp"

#include <cctype>
#include <cstddef>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

static bool text_frontend_debug_enabled = false;

/**
 * @brief Enables or disables internal text-frontend debug output.
 *
 * @param enabled Debug flag.
 */
void set_text_frontend_debug(bool enabled) {
    text_frontend_debug_enabled = enabled;
}

/**
 * @brief Prints a debug message if text-frontend debug mode is enabled.
 *
 * @param tag    Debug category, e.g. `"LEXICON"`, `"G2P"`, `"OVERRIDE"`.
 * @param word   Word or token being processed.
 * @param detail Optional detail string.
 */
static void dbg(const char* tag, const std::string& word, const std::string& detail = "") {
    if (!text_frontend_debug_enabled) {
        return;
    }

    std::cout << '[' << tag << "] " << word;

    if (!detail.empty()) {
        std::cout << " -> " << detail;
    }

    std::cout << '\n';
}

/**
 * @brief Returns `true` if the character is alphabetic.
 *
 * @param c Character to test.
 */
static bool is_alpha(char c) {
    return std::isalpha(static_cast<unsigned char>(c)) != 0;
}

/**
 * @brief Returns `true` if the character is a decimal digit.
 *
 * @param c Character to test.
 */
static bool is_digit(char c) {
    return std::isdigit(static_cast<unsigned char>(c)) != 0;
}

/**
 * @brief Returns `true` if the character is alphanumeric.
 *
 * @param c Character to test.
 */
static bool is_alnum(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) != 0;
}

/**
 * @brief Returns `true` if the character is whitespace.
 *
 * @param c Character to test.
 */
static bool is_space(char c) {
    return std::isspace(static_cast<unsigned char>(c)) != 0;
}

/**
 * @brief Converts a string to uppercase.
 *
 * @param s Input string.
 *
 * @return Uppercase copy.
 */
static std::string to_upper(const std::string& s) {
    std::string out;
    out.reserve(s.size());

    for (char c : s) {
        out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(c))));
    }

    return out;
}
/**
 * @brief Collapses whitespace and trims the ends of a string.
 *
 * @param s Input string.
 *
 * @return Normalized string with single spaces.
 */
static std::string collapse_spaces(const std::string& s) {
    std::string out;
    out.reserve(s.size());

    for (char c : s) {
        if (is_space(c)) {
            if (!out.empty() && !is_space(out.back())) {
                out.push_back(' ');
            }
        } else {
            out.push_back(c);
        }
    }

    std::size_t begin = 0;
    while (begin < out.size() && is_space(out[begin])) {
        ++begin;
    }

    std::size_t end = out.size();
    while (end > begin && is_space(out[end - 1])) {
        --end;
    }

    return out.substr(begin, end - begin);
}

/**
 * @brief Trims leading and trailing whitespace.
 *
 * @param s Input string.
 *
 * @return Trimmed string.
 */
static std::string trim(const std::string& s) {
    std::size_t begin = 0;
    while (begin < s.size() && is_space(s[begin])) {
        ++begin;
    }

    std::size_t end = s.size();
    while (end > begin && is_space(s[end - 1])) {
        --end;
    }

    return s.substr(begin, end - begin);
}

/**
 * @brief Replaces one character with a string.
 *
 * @param s    Input string.
 * @param from Character to replace.
 * @param to   Replacement string.
 *
 * @return New string.
 */
static std::string replace_char(const std::string& s, char from, const std::string& to) {
    std::string out;
    out.reserve(s.size());

    for (char c : s) {
        if (c == from) {
            out += to;
        } else {
            out.push_back(c);
        }
    }

    return out;
}

/**
 * @brief Replaces an exact word occurrence with a replacement string.
 *
 * @param s           String to modify.
 * @param old_text    Word to search for.
 * @param replacement Replacement text.
 *
 * @details
 * Word boundaries are required. This avoids replacing substrings inside
 * longer words.
 */
static void replace_exact_word(std::string& s, const std::string& old_text, const std::string& replacement) {
    if (old_text.empty()) {
        return;
    }

    std::size_t pos = 0;

    while ((pos = s.find(old_text, pos)) != std::string::npos) {
        bool left_ok = (pos == 0) || !is_alnum(s[pos - 1]);

        std::size_t end = pos + old_text.size();

        // bool right_ok =
        // (end == s.size()) ||
        // !is_alnum(s[end]) ||
        // (old_text.back() == '.');

        bool right_ok = (end == s.size()) || !is_alnum(s[end]);

        if (left_ok && right_ok) {
            s.replace(pos, old_text.size(), replacement);
            pos += replacement.size();
        } else {
            ++pos;
        }
    }
}

/**
 * @brief Parses a decimal integer from a substring.
 *
 * @param s     String.
 * @param start Start index.
 * @param end   End index, exclusive.
 *
 * @return Parsed value.
 *
 * @details
 * Parsing is clamped to avoid overflow in very long digit strings.
 */
static long long parse_number(const std::string& s, std::size_t start, std::size_t end) {
    long long value = 0;

    for (std::size_t i = start; i < end; ++i) {
        if (!is_digit(s[i])) {
            continue;
        }

        int d = s[i] - '0';

        if (value < 1000000000000LL) {
            value = value * 10 + d;
        }
    }

    return value;
}

/**
 * @brief Returns the English word for a value from 0 to 19.
 *
 * @param n Value.
 *
 * @return Uppercase word.
 */
static const char* ones_word(long long n) {
    static const char* words[] = {
        "ZERO", "ONE", "TWO", "THREE", "FOUR",
        "FIVE", "SIX", "SEVEN", "EIGHT", "NINE",
        "TEN", "ELEVEN", "TWELVE", "THIRTEEN", "FOURTEEN",
        "FIFTEEN", "SIXTEEN", "SEVENTEEN", "EIGHTEEN", "NINETEEN"
    };

    if (n < 0 || n > 19) {
        return "ZERO";
    }

    return words[n];
}

/**
 * @brief Returns the tens word for 20, 30, ..., 90.
 *
 * @param t Tens value, 2..9.
 *
 * @return Uppercase word.
 */
static std::string tens_base(int t) {
    switch (t) {
        case 2: return "TWENTY";
        case 3: return "THIRTY";
        case 4: return "FORTY";
        case 5: return "FIFTY";
        case 6: return "SIXTY";
        case 7: return "SEVENTY";
        case 8: return "EIGHTY";
        case 9: return "NINETY";
        default: return "";
    }
}

/**
 * @brief Returns the ordinal tens word.
 *
 * @param t Tens value, 2..9.
 *
 * @return Uppercase ordinal word.
 */
static std::string ordinal_tens(int t) {
    switch (t) {
        case 2: return "TWENTIETH";
        case 3: return "THIRTIETH";
        case 4: return "FORTIETH";
        case 5: return "FIFTIETH";
        case 6: return "SIXTIETH";
        case 7: return "SEVENTIETH";
        case 8: return "EIGHTIETH";
        case 9: return "NINETIETH";
        default: return "";
    }
}

/**
 * @brief Returns the ordinal word for 1..20.
 *
 * @param n Value.
 *
 * @return Uppercase ordinal word.
 */
static std::string ordinal_unit_1_20(long long n) {
    switch (n) {
        case 1: return "FIRST";
        case 2: return "SECOND";
        case 3: return "THIRD";
        case 4: return "FOURTH";
        case 5: return "FIFTH";
        case 6: return "SIXTH";
        case 7: return "SEVENTH";
        case 8: return "EIGHTH";
        case 9: return "NINTH";
        case 10: return "TENTH";
        case 11: return "ELEVENTH";
        case 12: return "TWELFTH";
        case 13: return "THIRTEENTH";
        case 14: return "FOURTEENTH";
        case 15: return "FIFTEENTH";
        case 16: return "SIXTEENTH";
        case 17: return "SEVENTEENTH";
        case 18: return "EIGHTEENTH";
        case 19: return "NINETEENTH";
        case 20: return "TWENTIETH";
        default: return "";
    }
}

/**
 * @brief Converts a number below 100 into words.
 *
 * @param n Number.
 *
 * @return Uppercase word string.
 */
static std::string number_below_100(long long n) {
    if (n < 0 || n > 99) {
        return "ZERO";
    }

    if (n < 20) {
        return ones_word(n);
    }

    std::string out = tens_base(static_cast<int>(n / 10));

    if (n % 10 != 0) {
        out += " ";
        out += ones_word(n % 10);
    }

    return out;
}

/**
 * @brief Converts a number below 1000 into words.
 *
 * @param n Number.
 *
 * @return Uppercase word string.
 */
static std::string number_below_1000(long long n) {
    if (n < 0 || n > 999) {
        return "ZERO";
    }

    if (n < 100) {
        return number_below_100(n);
    }

    std::string out;
    out += ones_word(n / 100);
    out += " HUNDRED";

    long long rem = n % 100;

    if (rem != 0) {
        out += " ";
        out += number_below_100(rem);
    }

    return out;
}

/**
 * @brief Converts a number into English words.
 *
 * @param n Number.
 *
 * @return Uppercase word string.
 *
 * @details
 * Supports:
 * - zero
 * - negative numbers
 * - thousands
 * - millions
 * - billions
 */
static std::string number_to_words(long long n) {
    if (n < 0) {
        return "MINUS " + number_to_words(-n);
    }

    if (n == 0) {
        return "ZERO";
    }

    if (n < 1000) {
        return number_below_1000(n);
    }

    std::string out;

    if (n >= 1000000000LL) {
        out += number_below_1000(n / 1000000000LL);
        out += " BILLION ";
        n %= 1000000000LL;
    }

    if (n >= 1000000LL) {
        out += number_below_1000(n / 1000000LL);
        out += " MILLION ";
        n %= 1000000LL;
    }

    if (n >= 1000LL) {
        out += number_below_1000(n / 1000LL);
        out += " THOUSAND ";
        n %= 1000LL;
    }

    if (n > 0) {
        if (!out.empty()) {
            out.push_back(' ');
        }
        out += number_below_1000(n);
    }

    return collapse_spaces(out);
}

/**
 * @brief Converts a number below 100 into ordinal words.
 *
 * @param n Number.
 *
 * @return Uppercase ordinal word string.
 */
static std::string ordinal_below_100(long long n) {
    if (n == 0) {
        return "ZERO TH";
    }

    if (n >= 11 && n <= 13) {
        return ordinal_unit_1_20(n);
    }

    int last = static_cast<int>(n % 10);
    int tens = static_cast<int>(n / 10);

    if (n == last) {
        return ordinal_unit_1_20(last);
    }

    if (last == 0) {
        return ordinal_tens(tens);
    }

    return tens_base(tens) + " " + ordinal_unit_1_20(last);
}

/**
 * @brief Converts a number into ordinal words.
 *
 * @param n Number.
 *
 * @return Uppercase ordinal word string.
 */
static std::string ordinal_to_words(long long n) {
    if (n == 0) {
        return "ZERO TH";
    }

    if (n < 100) {
        return ordinal_below_100(n);
    }

    long long rem100 = n % 100;

    if (rem100 == 0) {
        return number_to_words(n) + " TH";
    }

    std::string stem = number_to_words(n - rem100);
    return stem + " " + ordinal_below_100(rem100);
}

/**
 * @brief Normalizes email addresses into spoken form.
 *
 * @param s Input string.
 *
 * @return Modified string.
 *
 * @example
 * `john@example.com` becomes `JOHN AT EXAMPLE DOT COM`.
 */
static std::string normalize_emails(std::string s) {
    std::size_t pos = 0;

    while ((pos = s.find('@', pos)) != std::string::npos) {
        std::size_t local_start = pos;

        while (local_start > 0) {
            char c = s[local_start - 1];

            if (is_alnum(c) || c == '_' || c == '+' || c == '%' || c == '-') {
                --local_start;
                continue;
            }

            if (c == '.' && local_start >= 2 && is_alnum(s[local_start - 2])) {
                --local_start;
                continue;
            }

            break;
        }

        std::size_t domain_start = pos + 1;
        std::size_t domain_end = domain_start;

        while (domain_end < s.size()) {
            char c = s[domain_end];

            if (is_alnum(c) || c == '-') {
                ++domain_end;
                continue;
            }

            if (c == '.' && domain_end + 1 < s.size() && is_alnum(s[domain_end + 1])) {
                ++domain_end;
                continue;
            }

            break;
        }

        if (local_start < pos && domain_start < domain_end) {
            std::string local = s.substr(local_start, pos - local_start);
            std::string domain = s.substr(domain_start, domain_end - domain_start);

            local = trim(replace_char(local, '.', " DOT "));
            domain = trim(replace_char(domain, '.', " DOT "));

            std::string replacement = local + " AT " + domain;

            s.replace(local_start, domain_end - local_start, replacement);

            pos = local_start + replacement.size();
        } else {
            ++pos;
        }
    }

    return collapse_spaces(s);
}

/**
 * @brief Normalizes time expressions into spoken form.
 *
 * @param s Input string.
 *
 * @return Modified string.
 *
 * @details
 * Handles forms such as:
 * - `9:30 AM`
 * - `12:00 PM`
 * - `9 AM`
 * - `12 PM`
 */
static std::string normalize_times(std::string s) {
    // H:MM AM/PM
    {
        std::size_t pos = 0;

        while ((pos = s.find(':', pos)) != std::string::npos) {
            std::size_t left = pos;
            while (left > 0 && is_digit(s[left - 1])) {
                --left;
            }

            std::size_t right = pos + 1;
            while (right < s.size() && is_digit(s[right])) {
                ++right;
            }

            bool valid =
            left < pos &&
            right > pos + 1 &&
            (left == 0 || !is_alnum(s[left - 1])) &&
            (right == s.size() || !is_alnum(s[right]));

            if (valid) {
                long long hour = parse_number(s, left, pos);
                long long minute = parse_number(s, pos + 1, right);

                std::string replacement = number_to_words(hour);

                if (minute == 0) {
                    replacement += " O CLOCK";
                } else {
                    replacement += " ";
                    replacement += number_to_words(minute);
                }

                std::size_t k = right;
                while (k < s.size() && is_space(s[k])) {
                    ++k;
                }

                if (k + 2 <= s.size() &&
                    ((s[k] == 'A' && s[k + 1] == 'M') ||
                    (s[k] == 'P' && s[k + 1] == 'M')) &&
                    (k + 2 == s.size() || !is_alnum(s[k + 2]))) {

                    replacement += " ";
                replacement += s.substr(k, 2);
                k += 2;
                    }

                    s.replace(left, k - left, replacement);
                    pos = left + replacement.size();
                    continue;
            }

            ++pos;
        }
    }

    // H AM / H PM without colon
    {
        std::size_t i = 0;

        while (i < s.size()) {
            if (is_digit(s[i])) {
                std::size_t j = i;
                while (j < s.size() && is_digit(s[j])) {
                    ++j;
                }

                if (j - i <= 2) {
                    std::size_t k = j;
                    while (k < s.size() && is_space(s[k])) {
                        ++k;
                    }

                    if (k + 2 <= s.size() &&
                        ((s[k] == 'A' && s[k + 1] == 'M') ||
                        (s[k] == 'P' && s[k + 1] == 'M')) &&
                        (k + 2 == s.size() || !is_alnum(s[k + 2]))) {

                        long long hour = parse_number(s, i, j);
                    std::string replacement = number_to_words(hour);

                    s.replace(i, j - i, replacement);
                    i += replacement.size();
                    continue;
                        }
                }
            }

            ++i;
        }
    }

    return collapse_spaces(s);
}

/**
 * @brief Normalizes numbers, ordinals, decimals, and percentages.
 *
 * @param s Input string.
 *
 * @return Modified string.
 *
 * @details
 * Handles:
 * - plain integers
 * - ordinals such as `1ST`, `25TH`
 * - decimals such as `3.14`
 * - percentages such as `50%`
 */
static std::string normalize_numbers(std::string s) {
    std::string out;
    out.reserve(s.size());

    std::size_t i = 0;

    while (i < s.size()) {
        if (is_digit(s[i])) {
            std::size_t j = i;
            long long value = 0;
            bool too_big = false;

            while (j < s.size() && is_digit(s[j])) {
                int d = s[j] - '0';

                if (value < 1000000000000LL) {
                    value = value * 10 + d;
                } else {
                    too_big = true;
                }

                ++j;
            }

            // Ordinal suffixes: 1ST, 2ND, 3RD, 25TH
            if (j + 2 <= s.size()) {
                std::string suffix = s.substr(j, 2);

                if ((suffix == "ST" ||
                    suffix == "ND" ||
                    suffix == "RD" ||
                    suffix == "TH") &&
                    (j + 2 == s.size() || !is_alnum(s[j + 2]))) {

                    out += ordinal_to_words(value);
                i = j + 2;
                continue;
                    }
            }

            // Decimal: 3.14 -> THREE POINT ONE FOUR
            if (j < s.size() && s[j] == '.' &&
                j + 1 < s.size() && is_digit(s[j + 1])) {

                std::size_t k = j + 1;
            while (k < s.size() && is_digit(s[k])) {
                ++k;
            }

            std::string integer_words;

            if (too_big) {
                for (std::size_t d = i; d < j; ++d) {
                    if (d != i) {
                        integer_words += " ";
                    }
                    integer_words += number_to_words(s[d] - '0');
                }
            } else {
                integer_words = number_to_words(value);
            }

            out += integer_words;
            out += " POINT ";

            for (std::size_t d = j + 1; d < k; ++d) {
                if (d > j + 1) {
                    out += " ";
                }
                out += number_to_words(s[d] - '0');
            }

            i = k;
            continue;
                }

                // Percentage: 50% -> FIFTY PERCENT
                if (j < s.size() && s[j] == '%') {
                    out += number_to_words(value);
                    out += " PERCENT";
                    i = j + 1;
                    continue;
                }

                // Plain number
                if (too_big) {
                    for (std::size_t d = i; d < j; ++d) {
                        if (d != i) {
                            out += " ";
                        }
                        out += number_to_words(s[d] - '0');
                    }
                } else {
                    out += number_to_words(value);
                }

                i = j;
                continue;
        }

        out.push_back(s[i]);
        ++i;
    }

    return collapse_spaces(out);
}

/**
 * @brief Applies common abbreviation and contraction rules.
 *
 * @param s Input string.
 *
 * @return Modified string.
 *
 * @details
 * Examples:
 * - `DR.` -> `DOCTOR`
 * - `IT'S` -> `IT IS`
 * - `DON'T` -> `DO NOT`
 * - `E-MAIL` -> `EMAIL`
 */
static std::string normalize_common_rules(std::string s) {
    // Email / compound forms
    replace_exact_word(s, "E-MAIL", "EMAIL");
    replace_exact_word(s, "E MAIL", "EMAIL");

    // Time
    replace_exact_word(s, "O'CLOCK", "O CLOCK");

    // Abbreviations with dot
    replace_exact_word(s, "DR.", "DOCTOR");
    replace_exact_word(s, "MR.", "MISTER");
    replace_exact_word(s, "MRS.", "MISSUS");
    replace_exact_word(s, "MS.", "MISS");
    replace_exact_word(s, "ST.", "SAINT");
    replace_exact_word(s, "VS.", "VERSUS");

    // Abbreviations without dot
    replace_exact_word(s, "MRS", "MISSUS");
    replace_exact_word(s, "MS", "MISS");
    replace_exact_word(s, "MR", "MISTER");
    replace_exact_word(s, "DR", "DOCTOR");
    replace_exact_word(s, "ST", "SAINT");
    replace_exact_word(s, "VS", "VERSUS");

    // Contractions
    replace_exact_word(s, "IT'S", "IT IS");
    replace_exact_word(s, "I'M", "I AM");
    replace_exact_word(s, "YOU'RE", "YOU ARE");
    replace_exact_word(s, "WE'RE", "WE ARE");
    replace_exact_word(s, "THEY'RE", "THEY ARE");
    replace_exact_word(s, "HE'S", "HE IS");
    replace_exact_word(s, "SHE'S", "SHE IS");

    replace_exact_word(s, "I'VE", "I HAVE");
    replace_exact_word(s, "YOU'VE", "YOU HAVE");
    replace_exact_word(s, "WE'VE", "WE HAVE");
    replace_exact_word(s, "THEY'VE", "THEY HAVE");

    replace_exact_word(s, "I'LL", "I WILL");
    replace_exact_word(s, "YOU'LL", "YOU WILL");
    replace_exact_word(s, "WE'LL", "WE WILL");
    replace_exact_word(s, "THEY'LL", "THEY WILL");
    replace_exact_word(s, "HE'LL", "HE WILL");
    replace_exact_word(s, "SHE'LL", "SHE WILL");

    replace_exact_word(s, "DON'T", "DO NOT");
    replace_exact_word(s, "CAN'T", "CANNOT");
    replace_exact_word(s, "WON'T", "WILL NOT");
    replace_exact_word(s, "AREN'T", "ARE NOT");
    replace_exact_word(s, "ISN'T", "IS NOT");
    replace_exact_word(s, "WASN'T", "WAS NOT");
    replace_exact_word(s, "WEREN'T", "WERE NOT");
    replace_exact_word(s, "HASN'T", "HAS NOT");
    replace_exact_word(s, "HADN'T", "HAD NOT");
    replace_exact_word(s, "WOULDN'T", "WOULD NOT");
    replace_exact_word(s, "COULDN'T", "COULD NOT");
    replace_exact_word(s, "SHOULD'NT", "SHOULD NOT");

    // Common spelling variants without apostrophes
    replace_exact_word(s, "DONT", "DO NOT");
    replace_exact_word(s, "CANT", "CANNOT");
    replace_exact_word(s, "WONT", "WILL NOT");

    return collapse_spaces(s);
}

/**
 * @brief Finds a dictionary entry for an uppercase word.
 *
 * @param word Uppercase word.
 *
 * @return Pointer to the matching entry, or `nullptr`.
 */
static const PhoneticEntry* find_dictionary_entry(const std::string& word) {
    for (const auto& entry : dictionary) {
        if (entry.text == word) {
            return &entry;
        }
    }

    return nullptr;
}

/**
 * @brief Returns `true` if the character is an English vowel letter.
 *
 * @param c Character to test.
 */
static bool is_vowel_letter(char c) {
    return c == 'A' || c == 'E' || c == 'I' || c == 'O' || c == 'U';
}

/**
 * @brief Returns `true` if the character is an English consonant letter.
 *
 * @param c Character to test.
 */
static bool is_consonant_letter(char c) {
    return is_alpha(c) && !is_vowel_letter(c);
}

/**
 * @brief Adds consonant phoneme tokens for a letter.
 *
 * @param out    Output token vector.
 * @param c      Current letter.
 * @param next   Next letter, or zero if none.
 *
 * @details
 * Handles common special cases:
 * - `C` before `E`, `I`, `Y`
 * - `G` before `E`, `I`, `Y`
 * - `Q` before `U`
 * - `X`
 * - `H`
 * - `J`
 */
static void add_consonant_tokens(std::vector<std::string>& out, char c, char next) {
    if (c == 'C') {
        if (next == 'E' || next == 'I' || next == 'Y') {
            out.push_back("S");
        } else {
            out.push_back("K");
        }
        return;
    }

    if (c == 'G') {
        if (next == 'E' || next == 'I' || next == 'Y') {
            out.push_back("JH");
        } else {
            out.push_back("G");
        }
        return;
    }

    if (c == 'Q') {
        if (next == 'U') {
            out.push_back("K");
            out.push_back("W");
        } else {
            out.push_back("K");
        }
        return;
    }

    if (c == 'X') {
        out.push_back("K");
        out.push_back("S");
        return;
    }

    if (c == 'H') {
        out.push_back("HH");
        return;
    }

    if (c == 'J') {
        out.push_back("JH");
        return;
    }

    if (c == 'Y') {
        out.push_back("Y");
        return;
    }

    if (c == 'B' || c == 'D' || c == 'F' || c == 'K' ||
        c == 'L' || c == 'M' || c == 'N' || c == 'P' ||
        c == 'R' || c == 'S' || c == 'T' || c == 'V' ||
        c == 'W' || c == 'Z') {

        out.push_back(std::string(1, c));
    return;
        }
}

/**
 * @brief Returns `true` if the vowel is final before one consonant.
 *
 * @param w Input word.
 * @param i Vowel index.
 *
 * @details
 * Used for simple closed-vowel heuristics.
 */
static bool is_final_closed_vowel(const std::string& w, std::size_t i) {
    return (i + 2 == w.size()) && is_consonant_letter(w[i + 1]);
}

/**
 * @brief Generates base G2P tokens for a word.
 *
 * @param w Uppercase word.
 *
 * @return Generated phoneme tokens.
 *
 * @details
 * This is the core rule-based spelling-to-sound converter.
 */
static std::vector<std::string> g2p_base_tokens(const std::string& w) {
    std::vector<std::string> out;

    auto add = [&out](const std::string& token) {
        if (!token.empty()) {
            out.push_back(token);
        }
    };

    std::size_t i = 0;

    auto starts = [&w, &i](const std::string& pattern) {
        return w.size() >= pattern.size() && w.compare(i, pattern.size(), pattern) == 0;
    };

    while (i < w.size()) {
        if (starts("TION")) {
            add("SH");
            add("AH0");
            add("N");
            i += 4;
            continue;
        }

        if (starts("SION")) {
            add("ZH");
            add("AH0");
            add("N");
            i += 4;
            continue;
        }

        if (starts("ICAL")) {
            add("AY1");
            add("K");
            add("AH0");
            add("L");
            i += 4;
            continue;
        }

        if (starts("IC")) {
            add("IH0");
            add("K");
            i += 2;
            continue;
        }

        if (starts("ITY")) {
            add("IH0");
            add("T");
            add("IY0");
            i += 3;
            continue;
        }

        if (starts("ING")) {
            add("IH0");
            add("NG");
            i += 3;
            continue;
        }

        if (starts("OUS")) {
            add("AH0");
            add("S");
            i += 3;
            continue;
        }

        if (starts("FUL")) {
            add("F");
            add("AH0");
            add("L");
            i += 3;
            continue;
        }

        if (starts("LY")) {
            add("L");
            add("IY0");
            i += 2;
            continue;
        }

        if (starts("ER")) {
            add("ER0");
            i += 2;
            continue;
        }

        if (starts("EST")) {
            add("EH1");
            add("S");
            add("T");
            i += 3;
            continue;
        }

        if (starts("ED")) {
            add("IH0");
            add("D");
            i += 2;
            continue;
        }

        if (starts("ES")) {
            add("IH0");
            add("Z");
            i += 2;
            continue;
        }

        if (starts("EA")) {
            add("IY1");
            i += 2;
            continue;
        }

        if (starts("EE")) {
            add("IY1");
            i += 2;
            continue;
        }

        if (starts("OO")) {
            add("UW1");
            i += 2;
            continue;
        }

        if (starts("OW")) {
            add("AW1");
            i += 2;
            continue;
        }

        if (starts("OU")) {
            add("AW1");
            i += 2;
            continue;
        }

        if (starts("AI")) {
            add("EY1");
            i += 2;
            continue;
        }

        if (starts("AY")) {
            add("EY1");
            i += 2;
            continue;
        }

        if (starts("OI")) {
            add("OY1");
            i += 2;
            continue;
        }

        if (starts("OY")) {
            add("OY1");
            i += 2;
            continue;
        }

        if (starts("PH")) {
            add("F");
            i += 2;
            continue;
        }

        if (starts("QU")) {
            add("K");
            add("W");
            i += 2;
            continue;
        }

        if (starts("CH")) {
            add("CH");
            i += 2;
            continue;
        }

        if (starts("SH")) {
            add("SH");
            i += 2;
            continue;
        }

        if (starts("TH")) {
            add("TH");
            i += 2;
            continue;
        }

        if (starts("NG")) {
            add("NG");
            i += 2;
            continue;
        }

        char c = w[i];
        char next = (i + 1 < w.size()) ? w[i + 1] : 0;

        if (c == 'X' || c == 'C' || c == 'Q' || c == 'G' ||
            c == 'H' || c == 'J' || c == 'Y') {

            add_consonant_tokens(out, c, next);
        ++i;
        continue;
            }

            if (c == 'A') {
                add(is_final_closed_vowel(w, i) ? "AE1" : "EY1");
            } else if (c == 'E') {
                add(is_final_closed_vowel(w, i) ? "EH1" : "IY1");
            } else if (c == 'I') {
                add(is_final_closed_vowel(w, i) ? "IH1" : "AY1");
            } else if (c == 'O') {
                add(is_final_closed_vowel(w, i) ? "AA1" : "OW1");
            } else if (c == 'U') {
                add(is_final_closed_vowel(w, i) ? "AH1" : "UW1");
            } else if (c == 'B') {
                add("B");
            } else if (c == 'D') {
                add("D");
            } else if (c == 'F') {
                add("F");
            } else if (c == 'K') {
                add("K");
            } else if (c == 'L') {
                add("L");
            } else if (c == 'M') {
                add("M");
            } else if (c == 'N') {
                add("N");
            } else if (c == 'P') {
                add("P");
            } else if (c == 'R') {
                add("R");
            } else if (c == 'S') {
                add("S");
            } else if (c == 'T') {
                add("T");
            } else if (c == 'V') {
                add("V");
            } else if (c == 'W') {
                add("W");
            } else if (c == 'Z') {
                add("Z");
            }

            ++i;
    }

    return out;
}

/**
 * @brief Applies silent-e / magic-e handling.
 *
 * @param w Uppercase word.
 *
 * @return Generated phoneme tokens.
 *
 * @details
 * Used for patterns such as:
 * - `make`
 * - `cute`
 * - `time`
 */
static std::vector<std::string> magic_e_tokens(const std::string& w) {
    std::size_t n = w.size();

    if (n < 3 || w.back() != 'E') {
        return g2p_base_tokens(w);
    }

    if (is_consonant_letter(w[n - 2]) && is_vowel_letter(w[n - 3])) {
        std::string stem = w.substr(0, n - 3);
        char vowel = w[n - 3];
        char final_consonant = w[n - 2];

        std::vector<std::string> out = g2p_base_tokens(stem);

        if (vowel == 'A') {
            out.push_back("EY1");
        } else if (vowel == 'E') {
            out.push_back("IY1");
        } else if (vowel == 'I') {
            out.push_back("AY1");
        } else if (vowel == 'O') {
            out.push_back("OW1");
        } else if (vowel == 'U') {
            out.push_back("UW1");
        }

        add_consonant_tokens(out, final_consonant, 'E');

        return out;
    }

    return g2p_base_tokens(w);
}

/**
 * @brief Removes the stress digit from a phoneme token.
 *
 * @param token Phoneme token.
 *
 * @return Token without trailing stress digit.
 */
static std::string base_of(const std::string& token) {
    if (token.empty()) {
        return token;
    }

    char last = token.back();

    if (last == '0' || last == '1' || last == '2') {
        return token.substr(0, token.size() - 1);
    }

    return token;
}


/**
 * @brief Returns the stress digit from a phoneme token.
 *
 * @param token Phoneme token.
 *
 * @return Stress level: `0`, `1`, or `2`.
 */
static int stress_of(const std::string& token) {
    if (token.empty()) {
        return 0;
    }

    char last = token.back();

    if (last == '0' || last == '1' || last == '2') {
        return last - '0';
    }

    return 0;
}

/**
 * @brief Returns `true` if the phoneme base is a vowel-like nucleus.
 *
 * @param base Phoneme base, without stress digit.
 */
static bool is_vowel_base(const std::string& base) {
    return base == "AA" ||
    base == "AE" ||
    base == "AH" ||
    base == "AO" ||
    base == "AW" ||
    base == "EH" ||
    base == "EI" ||
    base == "IH" ||
    base == "IY" ||
    base == "OW" ||
    base == "OY" ||
    base == "UH" ||
    base == "UW" ||
    base == "UX" ||
    base == "ER" ||
    base == "EL" ||
    base == "AY" ||
    base == "EY";
}

/**
 * @brief Sets the stress digit on a vowel-like phoneme token.
 *
 * @param token  Phoneme token to modify.
 * @param stress Stress level: `0`, `1`, or `2`.
 */
static void set_token_stress(std::string& token, int stress) {
    std::string base = base_of(token);

    if (is_vowel_base(base)) {
        token = base;
        token.push_back(static_cast<char>('0' + stress));
    } else {
        token = base;
    }
}

/**
 * @brief Clears stress from all tokens in a vector.
 *
 * @param tokens Token vector to modify.
 */
static void clear_all_stress(std::vector<std::string>& tokens) {
    for (auto& token : tokens) {
        set_token_stress(token, 0);
    }
}

/**
 * @brief Finds the last vowel index before a suffix.
 *
 * @param tokens             Phoneme token vector.
 * @param suffix_token_count Number of suffix tokens.
 *
 * @return Index of the vowel to stress, or `tokens.size()` if not found.
 */
static std::size_t find_last_vowel_before(
    const std::vector<std::string>& tokens,
    std::size_t suffix_token_count)
{
    if (tokens.size() <= suffix_token_count) {
        return tokens.size();
    }

    std::size_t limit = tokens.size() - suffix_token_count;

    for (std::size_t i = limit; i > 0; --i) {
        if (is_vowel_base(base_of(tokens[i - 1]))) {
            return i - 1;
        }
    }

    return tokens.size();
}

/**
 * @brief Applies suffix-specific stress rules.
 *
 * @param word   Original uppercase word.
 * @param tokens Phoneme token vector to modify.
 *
 * @details
 * Handles common suffixes such as:
 * - `TION`
 * - `SION`
 * - `ICAL`
 * - `ITY`
 * - `ESS`
 * - `ISH`
 * - `OUS`
 * - `IC`
 */
static void apply_suffix_stress(const std::string& word, std::vector<std::string>& tokens) {
    if (tokens.empty()) {
        return;
    }

    auto ends_with = [&word](const std::string& suffix) {
        return word.size() >= suffix.size() &&
        word.compare(word.size() - suffix.size(), suffix.size(), suffix) == 0;
    };

    auto set_primary_idx = [&tokens](std::size_t idx) {
        if (idx < tokens.size()) {
            set_token_stress(tokens[idx], 1);
        }
    };

    if (ends_with("TION") || ends_with("SION")) {
        clear_all_stress(tokens);

        std::size_t idx = find_last_vowel_before(tokens, 3);

        if (idx != tokens.size()) {
            set_primary_idx(idx);
        } else if (!tokens.empty()) {
            set_primary_idx(0);
        }

        return;
    }

    if (ends_with("ICAL")) {
        clear_all_stress(tokens);

        if (tokens.size() >= 4) {
            set_primary_idx(tokens.size() - 4);
        } else if (!tokens.empty()) {
            set_primary_idx(0);
        }

        return;
    }

    if (ends_with("ITY")) {
        clear_all_stress(tokens);

        std::size_t idx = find_last_vowel_before(tokens, 3);

        if (idx != tokens.size()) {
            set_primary_idx(idx);
        } else if (!tokens.empty()) {
            set_primary_idx(0);
        }

        return;
    }

    if (ends_with("ESS") || ends_with("ISH") || ends_with("OUS")) {
        clear_all_stress(tokens);

        std::size_t idx = find_last_vowel_before(tokens, 2);

        if (idx != tokens.size()) {
            set_primary_idx(idx);
        } else if (!tokens.empty()) {
            set_primary_idx(0);
        }

        return;
    }

    if (ends_with("IC") && !ends_with("ICAL")) {
        clear_all_stress(tokens);

        if (tokens.size() >= 2) {
            set_primary_idx(tokens.size() - 2);
        } else if (!tokens.empty()) {
            set_primary_idx(0);
        }

        return;
    }
}

/**
 * @brief Merges consecutive identical phoneme tokens.
 *
 * @param in Input tokens.
 *
 * @return Merged tokens.
 *
 * @details
 * If two consecutive tokens have the same base, the higher stress
 * version is kept.
 */
static std::vector<std::string> merge_consecutive_tokens(const std::vector<std::string>& in) {
    std::vector<std::string> out;

    for (const auto& token : in) {
        if (token.empty()) {
            continue;
        }

        if (!out.empty() && base_of(token) == base_of(out.back())) {
            if (stress_of(token) > stress_of(out.back())) {
                out.back() = token;
            }
            continue;
        }

        out.push_back(token);
    }

    return out;
}

/**
 * @brief Finalizes G2P tokens.
 *
 * @param tokens Input tokens.
 * @param word   Original uppercase word.
 *
 * @return Finalized tokens.
 *
 * @details
 * This function:
 * - merges repeated tokens
 * - applies suffix stress rules
 * - ensures that at least one primary stress marker exists
 */
static std::vector<std::string> finalize_g2p_tokens(
    std::vector<std::string> tokens,
    const std::string& word)
{
    tokens = merge_consecutive_tokens(tokens);

    apply_suffix_stress(word, tokens);

    bool has_primary = false;

    for (const auto& token : tokens) {
        if (stress_of(token) == 1) {
            has_primary = true;
            break;
        }
    }

    if (!has_primary) {
        bool found = false;

        for (auto& token : tokens) {
            if (is_vowel_base(base_of(token))) {
                token = base_of(token) + "1";
                found = true;
                break;
            }
        }

        if (!found && !tokens.empty()) {
            tokens[0] = base_of(tokens[0]) + "1";
        }
    }

    return tokens;
}

/**
 * @brief Joins tokens into a whitespace-separated string.
 *
 * @param tokens Token vector.
 *
 * @return Joined string.
 */
static std::string join_tokens(const std::vector<std::string>& tokens) {
    std::string out;

    for (std::size_t i = 0; i < tokens.size(); ++i) {
        if (i != 0) {
            out.push_back(' ');
        }

        out += tokens[i];
    }

    return out;
}

/**
 * @brief Returns the alphabetic characters of a string.
 *
 * @param s Input string.
 *
 * @return String containing only alphabetic characters.
 */
static std::string alpha_only(const std::string& s) {
    std::string out;
    out.reserve(s.size());

    for (char c : s) {
        if (is_alpha(c)) {
            out.push_back(c);
        }
    }

    return out;
}

/**
 * @brief Looks up a pronunciation override for a word.
 *
 * @param word Uppercase word.
 *
 * @return Override phoneme string, or empty string if not present.
 */
std::string pronunciation_override(const std::string& word) {
    static const std::vector<std::pair<std::string, std::string>> overrides = {
        // Test phrase words
        {"QUICK",     "K W IH1 K"},
        {"BROWN",     "B R AW1 N"},
        {"FOX",       "F AA1 K S"},
        {"JUMPS",     "JH AH1 M P S"},
        {"LAZY",      "L EY1 Z IY0"},
        {"DOG",       "D AO1 G"},

        {"VEXINGLY",  "V EH1 K S IH0 NG L IY0"},
        {"DAFT",      "D AE1 F T"},
        {"ZEBRAS",    "Z EH1 B R AH0 S"},
        {"JUMP",      "JH AH1 M P"},

        {"PACK",      "P AE1 K"},
        {"BOX",       "B AA1 K S"},
        {"DOZEN",     "D OW1 Z AH0 N"},
        {"LIQUOR",    "L IH1 K W ER0"},
        {"JUGS",      "JH AH1 G S"},

        {"SPHINX",    "S F IH1 N K S"},
        {"BLACK",     "B L AE1 K"},
        {"QUARTZ",    "K W AO1 R T S"},
        {"JUDGE",     "JH AH1 JH"},
        {"VOW",       "V AW1"},

        // Calendar / domain
        {"LAPLAND",   "L AA1 P L AH0 N D"},
        {"DENTIST",   "D EH1 N T IH0 S T"},
        {"APPOINTMENT","AH0 P OY1 N T M AH0 N T"},
        {"NINE",      "N AY1 N"},
        {"FIFTEEN",   "F IH2 F T IY1 N"},
        {"AM",        "EY1 M"},
        {"PM",        "P IY1 M"},

        // Special cases
        {"WASABI",    "W AH0 S AE1 B IY0"},
        {"CHAI",      "CH AY1"},
        {"SMITH",     "S M IH1 TH"},
        {"CHRISTMAS", "K R IH1 S M AH0 S"},
        {"XMAS",      "EKS M AH0 S"}
    };

    for (const auto& pair : overrides) {
        if (word == pair.first) {
            return pair.second;
        }
    }

    return "";
}

/**
 * @brief Converts a word to phonemes using the G2P fallback engine.
 *
 * @param input_word Input word.
 *
 * @return Whitespace-separated phoneme string.
 */
std::string g2p_fallback(const std::string& input_word) {
    std::string w = to_upper(alpha_only(input_word));

    if (w.empty()) {
        return "";
    }

    std::string forced = pronunciation_override(w);

    if (!forced.empty()) {
        return forced;
    }

    // Final -le: little -> L IH1 T AH0 L
    if (w.size() > 2 && w.compare(w.size() - 2, 2, "LE") == 0) {
        std::vector<std::string> tokens = g2p_base_tokens(w.substr(0, w.size() - 2));
        tokens.push_back("AH0");
        tokens.push_back("L");
        return join_tokens(finalize_g2p_tokens(tokens, w));
    }

    // Magic e / silent e: make -> M EY1 K, cute -> K UW1 T
    if (w.size() >= 3 &&
        w.back() == 'E' &&
        is_consonant_letter(w[w.size() - 2]) &&
        is_vowel_letter(w[w.size() - 3])) {

        std::vector<std::string> tokens = magic_e_tokens(w);
    return join_tokens(finalize_g2p_tokens(tokens, w));
        }

        // Generic final silent e removal for longer words.
        if (w.size() > 3 && w.back() == 'E') {
            w.pop_back();
        }

        std::vector<std::string> tokens = g2p_base_tokens(w);
        return join_tokens(finalize_g2p_tokens(tokens, w));
}

/**
 * @brief Normalizes raw input text.
 *
 * @param input Raw user text.
 *
 * @return Normalized uppercase text.
 */
std::string normalize_text(const std::string& input) {
    std::string s = to_upper(input);

    s = normalize_emails(s);
    s = normalize_times(s);
    s = normalize_numbers(s);
    s = normalize_common_rules(s);

    return collapse_spaces(s);
}

/**
 * @brief Returns the base name of the last phoneme token.
 *
 * @param phoneme_string Phoneme string.
 *
 * @return Last phoneme base without stress digit.
 *
 * @details
 * Used by pluralization heuristics to decide the correct plural suffix.
 */
static std::string last_phoneme_base(const std::string& phoneme_string) {
    std::size_t end = phoneme_string.find_last_not_of(" \t\r\n");
    if (end == std::string::npos) {
        return "";
    }

    std::size_t begin = end;
    while (begin > 0 && !is_space(phoneme_string[begin - 1])) {
        --begin;
    }

    std::string token = phoneme_string.substr(begin, end - begin + 1);

    if (!token.empty()) {
        char last = token.back();
        if (last == '0' || last == '1' || last == '2') {
            token.pop_back();
        }
    }

    return token;
}


/**
 * @brief Converts an input phrase into a phoneme stream.
 *
 * @param input_phrase Raw text phrase or sentence.
 *
 * @return Whitespace-separated phoneme stream.
 *
 * @details
 * This is the main text-to-phoneme entry point used by the scheduler.
 */
std::string text_to_phonemes(const std::string& input_phrase) {
    std::string normalized = normalize_text(input_phrase);

    std::string out;

    auto append_token = [&out](const std::string& token) {
        if (!out.empty()) {
            out.push_back(' ');
        }
        out += token;
    };

    auto append_view = [&out](std::string_view token) {
        if (!out.empty()) {
            out.push_back(' ');
        }
        out.append(token.data(), token.size());
    };

    auto pause_token_for_punctuation = [](char c) -> const char* {
        switch (c) {
            case '.':
            case '?':
            case '!':
                return "SIL_LONG";

            case ',':
                return "SIL_SHORT";

            case ';':
            case ':':
                return "SIL_MEDIUM";

            case '\'':
            case '(':
            case ')':
            case '-':
            case '"':
            case '/':
            case '`':
            case '~':
                return nullptr;

            default:
                return "SIL_SHORT";
        }
    };

    auto is_word_char_extended = [](char c) {
        return is_alnum(c) || c == '\'';
    };

    std::size_t i = 0;
    const std::size_t n = normalized.size();

    while (i < n) {
        if (is_space(normalized[i])) {
            ++i;
            continue;
        }

        if (is_word_char_extended(normalized[i])) {
            std::size_t j = i;

            while (j < n && is_word_char_extended(normalized[j])) {
                ++j;
            }

            std::string token = normalized.substr(i, j - i);
            std::string clean = alpha_only(token);

            if (!clean.empty()) {
                bool all_digits = true;
                for (char c : token) {
                    if (!is_digit(c)) {
                        all_digits = false;
                        break;
                    }
                }

                if (all_digits) {
                    dbg("NUMBER", token);

                    append_token(number_to_words(parse_number(token, 0, token.size())));
                    append_token("WBD");

                    i = j;
                    continue;
                }

                bool emitted = false;

                // 1. Exact lexicon match.
                const PhoneticEntry* entry = find_dictionary_entry(clean);

                if (entry) {
                    dbg("LEXICON", clean);

                    append_view(entry->phoneme);
                    append_token("WBD");

                    emitted = true;
                }

                // 2. Cleaned / fuzzy plural lexicon match.
                if (!emitted) {
                    std::size_t strip = 0;

                    if (clean.size() > 3 &&
                        clean.back() == 'S' &&
                        !(clean.size() > 2 && clean[clean.size() - 2] == 'S')) {
                        strip = 1;
                        } else if (clean.size() > 4 &&
                            clean.compare(clean.size() - 2, 2, "ES") == 0) {
                            strip = 2;
                            }

                            if (strip > 0) {
                                std::string singular = clean.substr(0, clean.size() - strip);
                                const PhoneticEntry* singular_entry = find_dictionary_entry(singular);

                                if (singular_entry) {
                                    dbg("LEXICON", clean, singular);

                                    append_view(singular_entry->phoneme);

                                    std::string last =
                                    last_phoneme_base(std::string(singular_entry->phoneme));

                                    const char* suffix = "Z";

                                    if (last == "S" || last == "Z" || last == "SH" ||
                                        last == "ZH" || last == "CH" || last == "JH") {
                                        suffix = "IY0 Z";
                                        } else if (last == "P" || last == "T" || last == "K" ||
                                            last == "F" || last == "TH") {
                                            suffix = "S";
                                            }

                                            append_token(suffix);
                                        append_token("WBD");

                                    emitted = true;
                                }
                            }
                }


                // 3. Pronunciation override map.
                if (!emitted) {
                    std::string override_phonemes = pronunciation_override(clean);

                    if (!override_phonemes.empty()) {
                        dbg("OVERRIDE", clean);

                        append_token(override_phonemes);
                        append_token("WBD");

                        emitted = true;
                    }
                }

                // 4. G2P fallback.
                if (!emitted) {
                    std::string fallback = g2p_fallback(clean);

                    if (!fallback.empty()) {
                        dbg("G2P", clean);

                        append_token(fallback);
                        append_token("WBD");
                    }
                }
            }

            i = j;
        } else {
            const char* pause = pause_token_for_punctuation(normalized[i]);

            if (pause) {
                append_token(pause);
            }

            ++i;
        }
    }

    return collapse_spaces(out);
}
