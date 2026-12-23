/**
 * @file dictionary.hpp
 * @ingroup tom
 * @brief Static lexicon and pronunciation data for TOM.
 *
 * @details
 * This header defines the static phonetic dictionary used by the
 * text frontend. The data is grouped by domain to make the file easier
 * to maintain as the lexicon grows.
 *
 * The lexicon maps normalized uppercase text to ARPAbet-style phoneme
 * sequences. Stress is encoded using the usual `0`, `1`, and `2` suffixes.
 *
 * Examples:
 * - `TOMORROW` -> `T AH0 M AO1 R OW1`
 * - `QUICK` -> `K W IH1 K`
 * - `SATURDAY` -> `S AE1 T ER0 D EY0`
 *
 * @copyright 2026 <Alan Crispin>
 * @note License: GPL-3.0-or-later
 * @see text_frontend.hpp, scheduler.hpp
 */

#pragma once

#include <string>
#include <string_view>
#include <cstddef>
#include <cctype>

/**
 * @brief One static lexicon entry.
 *
 * @details
 * Maps a normalized text string to its corresponding phoneme string.
 *
 * The text side is expected to be uppercase and normalized.
 * The phoneme side uses whitespace-separated ARPAbet-style tokens with
 * stress suffixes.
 */
struct PhoneticEntry {
    std::string_view text;
    std::string_view phoneme;
};

/**
 * @brief Static lexicon (dictionary of pre-transcribed words their phonetic pronunciations) for TOM
 *
 * @details
 * The lexicon is intentionally static and compile-time.
 * This keeps TOM lightweight and avoids runtime dictionary loading,
 * which is useful for embedded and constrained targets.
 *
 * The layout is intentionally grouped by domain so the file remains
 * easier to maintain as the lexicon grows.
 */
inline constexpr PhoneticEntry dictionary[] = {
    // ============================================================
    // Calendar / days
    // ============================================================
    {"MONDAY",    "M AA1 N D EY0"},
    {"TUESDAY",   "T UW1 Z D EY0"},
    {"WEDNESDAY", "W EH1 N Z D EY0"},
    {"THURSDAY",  "TH ER1 Z D EY0"},
    {"FRIDAY",    "F R AY1 D EY0"},
    {"SATURDAY",  "S AE1 T ER0 D EY0"},
    {"SUNDAY",    "S AH1 N D EY0"},

    // ============================================================
    // Calendar / months
    // ============================================================
    {"JANUARY",   "JH AE1 N Y UX0 EH0 R IY0"},
    {"FEBRUARY",  "F EH1 B R UX0 EH0 R IY0"},
    {"MARCH",     "M AA1 R CH"},
    {"APRIL",     "EY1 P R IH0 L"},
    {"MAY",       "M EY1"},
    {"JUNE",      "JH UX1 N"},
    {"JULY",      "JH UX0 L AY1"},
    {"AUGUST",    "AO1 G AH0 S T"},
    {"SEPTEMBER", "S EH0 P T EH1 M B ER0"},
    {"OCTOBER",   "AA0 K T OW1 B ER0"},
    {"NOVEMBER",  "N OW0 V EH1 M B ER0"},
    {"DECEMBER",  "D IH0 S EH1 M B ER0"},

    // ============================================================
    // Numbers / ordinal digit forms
    // ============================================================
    {"1ST",       "F ER1 S T"},
    {"2ND",       "S EH1 K AH0 N D"},
    {"3RD",       "TH ER1 D"},
    {"4TH",       "F AO1 R TH"},
    {"5TH",       "F IH1 F TH"},
    {"6TH",       "S IH1 K S TH"},
    {"7TH",       "S EH1 V AH0 N TH"},
    {"8TH",       "EY1 T HH"},
    {"9TH",       "N AY1 N TH"},
    {"10TH",      "T EH1 N TH"},
    {"11TH",      "EH1 L EH2 V AH0 N TH"},
    {"12TH",      "T W EH1 L F TH"},
    {"13TH",      "TH ER1 T IY0 N TH"},
    {"14TH",      "F AO1 R T IY0 N TH"},
    {"15TH",      "F IH1 F T IY0 N TH"},
    {"16TH",      "S IH1 K S T IY0 N TH"},
    {"17TH",      "S EH1 V AH0 N T IY0 N TH"},
    {"18TH",      "EY1 T IY0 N TH"},
    {"19TH",      "N AY1 N T IY0 N TH"},
    {"20TH",      "T W EH1 N T IY0 TH"},
    {"21ST",      "T W EH1 N T IY0 W AH1 N TH"},
    {"22ND",      "T W EH1 N T IY0 T UW1 N D"},
    {"23RD",      "T W EH1 N T IY0 TH ER1 D"},
    {"24TH",      "T W EH1 N T IY0 F AO1 R TH"},
    {"25TH",      "T W EH1 N T IY0 F IH1 F TH"},
    {"26TH",      "T W EH1 N T IY0 S IH1 K S TH"},
    {"27TH",      "T W EH1 N T IY0 S EH1 V AH0 N TH"},
    {"28TH",      "T W EH1 N T IY0 EY1 T HH"},
    {"29TH",      "T W EH1 N T IY0 N AY1 N TH"},
    {"30TH",      "TH ER1 T IY0 TH"},
    {"31ST",      "TH ER1 T IY0 W AH1 N TH"},

    // ============================================================
    // Numbers / cardinal digit forms
    // ============================================================
    {"1",  "W AH1 N"},
    {"2",  "T UW1"},
    {"3",  "TH R IY1"},
    {"4",  "F AO1 R"},
    {"5",  "F AY1 V"},
    {"6",  "S IH1 K S"},
    {"7",  "S EH1 V AH0 N"},
    {"8",  "EY1 T"},
    {"9",  "N AY1 N"},
    {"10", "T EH1 N"},
    {"11", "IH0 L EH1 V AH0 N"},
    {"12", "T W EH1 L V"},
    {"13", "TH ER2 T IY1 N"},
    {"14", "F AO2 R T IY1 N"},
    {"15", "F IH2 F T IY1 N"},
    {"16", "S IH2 K S T IY1 N"},
    {"17", "S EH2 V AH0 N T IY1 N"},
    {"18", "EY2 T IY1 N"},
    {"19", "N AY2 N T IY1 N"},
    {"20", "T W EH1 N T IY0"},
    {"21", "T W EH1 N T IY0 W AH1 N"},
    {"22", "T W EH1 N T IY0 T UW1"},
    {"23", "T W EH1 N T IY0 TH R IY1"},
    {"24", "T W EH1 N T IY0 F AO1 R"},
    {"25", "T W EH1 N T IY0 F AY1 V"},
    {"26", "T W EH1 N T IY0 S IH1 K S"},
    {"27", "T W EH1 N T IY0 S EH1 V AH0 N"},
    {"28", "T W EH1 N T IY0 EY1 T"},
    {"29", "T W EH1 N T IY0 N AY1 N"},
    {"30", "TH ER1 D IY0"},
    {"31", "TH ER1 D IY0 W AH1 N"},
    {"32", "TH ER1 D IY0 T UW1"},
    {"33", "TH ER1 D IY0 TH R IY1"},
    {"34", "TH ER1 D IY0 F AO1 R"},
    {"35", "TH ER1 D IY0 F AY1 V"},
    {"36", "TH ER1 D IY0 S IH1 K S"},
    {"37", "TH ER1 D IY0 S EH1 V AH0 N"},
    {"38", "TH ER1 D IY0 EY1 T"},
    {"39", "TH ER1 D IY0 N AY1 N"},
    {"40", "F AO1 R T IY0"},
    {"41", "F AO1 R T IY0 W AH1 N"},
    {"42", "F AO1 R T IY0 T UW1"},
    {"43", "F AO1 R T IY0 TH R IY1"},
    {"44", "F AO1 R T IY0 F AO1 R"},
    {"45", "F AO1 R T IY0 F AY1 V"},
    {"46", "F AO1 R T IY0 S IH1 K S"},
    {"47", "F AO1 R T IY0 S EH1 V AH0 N"},
    {"48", "F AO1 R T IY0 EY1 T"},
    {"49", "F AO1 R T IY0 N AY1 N"},
    {"50", "F IH1 F T IY0"},
    {"51", "F IH1 F T IY0 W AH1 N"},
    {"52", "F IH1 F T IY0 T UW1"},
    {"53", "F IH1 F T IY0 TH R IY1"},
    {"54", "F IH1 F T IY0 F AO1 R"},
    {"55", "F IH1 F T IY0 F AY1 V"},
    {"56", "F IH1 F T IY0 S IH1 K S"},
    {"57", "F IH1 F T IY0 S EH1 V AH0 N"},
    {"58", "F IH1 F T IY0 EY1 T"},
    {"59", "F IH1 F T IY0 N AY1 N"},

    // ============================================================
    // Numbers / ordinal words
    // ============================================================
    {"FIRST",     "F ER1 S T"},
    {"SECOND",    "S EH1 K AH0 N D"},
    {"THIRD",     "TH ER1 D"},
    {"FOURTH",    "F AO1 R TH"},
    {"FIFTH",     "F IH1 F TH"},
    {"SIXTH",     "S IH1 K S TH"},
    {"SEVENTH",   "S EH1 V AH0 N TH"},
    {"EIGHTH",    "EY1 T HH"},
    {"NINTH",     "N AY1 N TH"},
    {"TENTH",     "T EH1 N TH"},
    {"ELEVENTH",  "EH1 L EH2 V AH0 N TH"},
    {"TWELFTH",   "T W EH1 L F TH"},
    {"THIRTEENTH","TH ER1 T IY0 N TH"},
    {"FOURTEENTH","F AO1 R T IY0 N TH"},
    {"FIFTEENTH", "F IH1 F T IY0 N TH"},
    {"SIXTEENTH", "S IH1 K S T IY0 N TH"},
    {"SEVENTEENTH","S EH1 V AH0 N T IY0 N TH"},
    {"EIGHTEENTH","EY1 T IY0 N TH"},
    {"NINETEENTH","N AY1 N T IY0 N TH"},
    {"TWENTIETH", "T W EH1 N T IY0 TH"},
    {"THIRTIETH", "TH ER1 T IY0 TH"},
    {"FORTIETH",  "F AO1 R T IY0 TH"},
    {"FIFTIETH",  "F IH1 F T IY0 TH"},
    {"SIXTIETH",  "S IH1 K S T IY0 TH"},
    {"SEVENTIETH","S EH1 V AH0 N T IY0 TH"},
    {"EIGHTIETH", "EY1 T IY0 TH"},
    {"NINETIETH", "N AY1 N T IY0 TH"},

    // ============================================================
    // Numbers / cardinal words
    // ============================================================
    {"ZERO",      "Z IH1 R OW0"},
    {"OH",        "OW1"},
    {"O",         "OW1"},
    {"ONE",       "W AH1 N"},
    {"TWO",       "T UW1"},
    {"THREE",     "T R IY1"},
    {"FOUR",      "F AO1 R"},
    {"FIVE",      "F AY1 V"},
    {"SIX",       "S IH1 K S"},
    {"SEVEN",     "S EH1 V AH0 N"},
    {"EIGHT",     "EY1 T"},
    {"NINE",      "N AY1 N"},
    {"TEN",       "T EH1 N"},
    {"ELEVEN",    "IH0 L EH1 V AH0 N"},
    {"TWELVE",    "T W EH1 L V"},
    {"THIRTEEN",  "TH ER2 T IY1 N"},
    {"FOURTEEN",  "F AO2 R T IY1 N"},
    {"FIFTEEN",   "F IH2 F T IY1 N"},
    {"SIXTEEN",   "S IH2 K S T IY1 N"},
    {"SEVENTEEN", "S EH2 V AH0 N T IY1 N"},
    {"EIGHTEEN",  "EY2 T IY1 N"},
    {"NINETEEN",  "N AY2 N T IY1 N"},
    {"TWENTY",    "T W EH1 N T IY0"},
    {"THIRTY",    "TH ER1 D IY0"},
    {"FORTY",     "F AO1 R T IY0"},
    {"FIFTY",     "F IH1 F T IY0"},
    {"SIXTY",     "S IH1 K S T IY0"},
    {"SEVENTY",   "S EH1 V AH0 N T IY0"},
    {"EIGHTY",    "EY1 T IY0"},
    {"NINETY",    "N AY1 N T IY0"},

    // ============================================================
    // Numbers / scale words
    // ============================================================
    {"HUNDRED",   "HH AH1 N D R AH0 D"},
    {"THOUSAND",  "TH AW1 Z AH0 N D"},
    {"MILLION",   "M IH1 L Y AH0 N"},
    {"BILLION",   "B IH1 L Y AH0 N"},
    {"MINUS",     "M AY1 N AH0 S"},
    {"PLUS",      "P L AH1 S"},

    // ============================================================
    // Time / date helpers
    // ============================================================
    {"AM",        "EY1 EH0 M"},
    {"PM",        "P IY1 EH0 M"},
    {"CLOCK",     "K L AA1 K"},
    {"POINT",     "P OY1 N T"},
    {"PERCENT",   "P ER1 S AH0 N T"},
    {"DOLLAR",    "D AA1 L ER0"},
    {"DOLLARS",   "D AA1 L ER0 Z"},
    {"DOT",       "D AA1 T"},

    // ============================================================
    // Articles / pronouns / auxiliaries
    // ============================================================
    {"A",         "AH0"},
    {"AN",        "AH0 N"},
    {"I",         "AY1"},
    {"YOU",       "Y UW1"},
    {"HE",        "HH IY1"},
    {"SHE",       "SH IY1"},
    {"IT",        "IH1 T"},
    {"WE",        "W IY1"},
    {"THEY",      "DH EH1 Z"},
    {"ME",        "M IY1"},
    {"HIM",       "HH IH1 M"},
    {"HER",       "HH ER1"},
    {"US",        "AH1 S"},
    {"THEM",      "DH EH1 M"},
    {"MY",        "M AY1"},
    {"YOUR",      "Y AO1 R"},
    {"HIS",       "HH IH1 Z"},
    {"OUR",       "AW1 ER"},
    {"THEIR",     "DH EH1 R"},
    {"ITS",       "IH1 T S"},

    {"IS",        "IH1 Z"},
    {"ARE",       "AA1 R"},
    {"WAS",       "W AA1 Z"},
    {"WERE",      "W EH1 R"},
    {"BE",        "B IY1"},
    {"AM",        "EY1 EH0 M"},
    {"DO",        "D UW1"},
    {"DOES",      "D UW1 Z"},
    {"DID",       "D IH1 D"},
    {"HAVE",      "HH AE1 V"},
    {"HAS",       "HH AE1 Z"},
    {"HAD",       "HH AE1 D"},
    {"WILL",      "W IH1 L"},
    {"WOULD",     "W UH1 D"},
    {"CAN",       "K AE1 N"},
    {"COULD",     "K UH1 D"},
    {"MAY",       "M EY1"},
    {"MIGHT",     "M AY1 T"},
    {"MUST",      "M AH1 S T"},
    {"SHALL",     "SH AE1 L"},
    {"SHOULD",    "SH UH1 D"},

    // ============================================================
    // Conjunctions / prepositions
    // ============================================================
    {"AND",       "AE1 N D"},
    {"OR",        "AO1 R"},
    {"BUT",       "B AH1 T"},
    {"AT",        "AE1 T"},
    {"IN",        "IH0 N"},
    {"ON",        "AA1 N"},
    {"OF",        "AH0 V"},
    {"TO",        "T UW1"},
    {"FOR",       "F AO1 R"},
    {"WITH",      "W IH1 TH"},
    {"FROM",      "F R AA1 M"},
    {"BY",        "B AY1"},
    {"UP",        "AH1 P"},
    {"OUT",       "AW1 T"},
    {"ABOUT",     "AH0 B AW1 T"},
    {"INTO",      "IH1 N T UW1"},
    {"OVER",      "OW1 V ER0"},
    {"UNDER",     "AH1 N D ER0"},
    {"BEFORE",    "B IH1 F AO1 R"},
    {"AFTER",     "AE1 F T ER"},
    {"BEHIND",    "B IH1 HH AY1 N D"},
    {"BETWEEN",   "B IH1 T W IY0 N"},
    {"THROUGH",   "TH R UW1"},
    {"DURING",    "D HH ER1 IY0 NG"},
    {"WITHOUT",   "W IH1 TH OW1 T"},

    // ============================================================
    // Common verbs
    // ============================================================
    {"GO",        "G OW1"},
    {"GOING",     "G OW1 IY0 NG"},
    {"WENT",      "W EH1 N T"},
    {"GONE",      "G OW1 N"},
    {"COME",      "K AH1 M"},
    {"SAY",       "S EY1"},
    {"SAID",      "S EH1 D"},
    {"TOLD",      "T OW1 L D"},
    {"TELL",      "T EH1 L"},
    {"ASK",       "AE1 S K"},
    {"CALL",      "K AO1 L"},
    {"MAKE",      "M EY1 K"},
    {"MADE",      "M EY1 D"},
    {"TAKE",      "T EY1 K"},
    {"TOOK",      "T UW1 K"},
    {"GOT",       "G AA1 T"},
    {"GET",       "G EH1 T"},
    {"SEE",       "S IY1"},
    {"SAW",       "S AO1"},
    {"LOOK",      "L UW1 K"},
    {"WANT",      "W AA1 N T"},
    {"NEED",      "N IY1 D"},
    {"LIKE",      "L AY1 K"},
    {"LOVE",      "L AH1 V"},
    {"HELP",      "HH EH1 L P"},
    {"WORK",      "W ER1 K"},
    {"PLAY",      "P L EY1"},
    {"RUN",       "R AH1 N"},
    {"WALK",      "W AO1 K"},
    {"TALK",      "T AO1 K"},
    {"SPEAK",     "S P IY1 K"},
    {"LISTEN",    "L IH1 S AH0 N"},
    {"HEAR",      "HH IY1 R"},
    {"KNOW",      "N OW1"},
    {"KNEW",      "N Y UW1"},
    {"THINK",     "TH IH1 NG K"},
    {"UNDERSTAND","AH0 N D ER1 S T AE1 N D"},
    {"BELIEVE",   "B IH1 L IY1 V"},

    // ============================================================
    // Time / day words
    // ============================================================
    {"TODAY",     "T AH0 D EY1"},
    {"TOMORROW",  "T AH0 M AO1 R OW1"},
    {"YESTERDAY", "Y EH1 S T ER0 D EY0"},
    {"NOW",       "N AW1"},
    {"LATER",     "L EY1 T ER"},
    {"EARLY",     "ER1 L IY0"},
    {"LATE",      "L EY1 T"},
    {"GOOD",      "G UW1 D"},
    {"MORNING",   "M AO1 R N IH0 N G"},
    {"AFTERNOON", "AE1 F T ER N UW1 N"},
    {"EVENING",   "IY1 V AH0 N IH0 N G"},
    {"NIGHT",     "N AY1 T"},
    {"WEEK",      "W IY1 K"},
    {"MONTH",     "M AH1 N TH"},
    {"YEAR",      "Y IY1 R"},
    {"DATE",      "D EY1 T"},
    {"TIME",      "T AY1 M"},
    {"SCHEDULE",  "S CH EH1 D Y AH0 L"},
    {"APPOINTMENT","AH0 P OY1 N T M AH0 N T"},
    {"REMINDER",  "R IH1 M AY0 N D ER0"},
    {"MEETING",   "M IY1 T IH0 N G"},
    {"NEW",       "N Y UW1"},

    // ============================================================
    // Social / common phrases
    // ============================================================
    {"PLEASE",    "P L IY1 Z"},
    {"THANK",     "TH AE1 NG K"},
    {"WELCOME",   "W EH1 L K M AH0 M"},
    {"GOODBYE",   "G UW1 D B AY1"},
    {"HELLO",     "HH AH0 L OW1"},
    {"NAME",      "N EY1 M"},
    {"EMAIL",     "IY1 M EY1 L"},
    {"MESSAGE",   "M EH1 S AH0 JH"},
    {"PHONE",     "F OW1 N"},
    {"NUMBER",    "N AH1 M B ER0"},
    {"PRICE",     "P R AY1 S"},

    // ============================================================
    // Abbreviations / honorifics
    // ============================================================
    {"DR",        "D AA1 K T ER0"},
    {"DOCTOR",    "D AA1 K T ER0"},
    {"DENTIST",   "D EH1 N T IH0 S T"},
    {"MR",        "M IH1 S T ER0"},
    {"MISTER",    "M IH1 S T ER0"},
    {"MRS",       "M IH1 S AH0 S"},
    {"MISSUS",    "M IH1 S AH0 S"},
    {"MS",        "M IH1 S"},
    {"MISS",      "M IH1 S"},
    {"ST",        "S T"},
    {"SAINT",     "S EY1 N T"},
    {"VS",        "V ER1 S AH0 S"},
    {"VERSUS",    "V ER1 S AH0 S"},

    // ============================================================
    // High-frequency question / function words
    // ============================================================
    {"THE",       "DH IH0"},
    {"THIS",      "DH IH1 S"},
    {"THAT",      "DH AE1 T"},
    {"THESE",     "DH IY1 Z"},
    {"THOSE",     "DH OW1 Z"},
    {"WHAT",      "W AH1 T"},
    {"WHEN",      "W EH1 N"},
    {"WHERE",     "W EH1 R"},
    {"WHO",       "HH UW1"},
    {"WHOSE",     "HH UW1 Z"},
    {"WHICH",     "W IH1 CH"},
    {"WHY",       "W AY1"},
    {"HOW",       "HH OW1"},
    {"THEN",      "DH EH1 N"},
    {"THAN",      "DH AE1 N"},
    {"SO",        "S OW1"},
    {"NOT",       "N AA1 T"},
    {"NO",        "N OW1"},
    {"OK",        "OW1 K EY1"},
    {"OKAY",      "OW1 K EY1"},
    {"HI",        "HH AY1"},
    {"BYE",       "B AY1"},
    {"YES",       "Y EH1 S"},
    {"DAY",       "D EY1"},
    {"GONNA",     "G AH0 N AH0"},
    {"GOTTA",     "G AA1 T AH0"},
    {"WANNA",     "W AA1 N AH0"},

    // ============================================================
    // Common nouns / objects
    // ============================================================
    {"SMITH",     "S M IH1 TH"},
    {"JOHN",      "JH AA1 N"},
    {"DOE",       "D OW1"},
    {"CAT",       "K AE1 T"},
    {"DOG",       "D AO1 G"},
    {"HOUSE",     "HH AW1 S"},
    {"CAR",       "K AA1 R"},
    {"BOOK",      "B UW1 K"},
    {"PAPER",     "P EY1 P ER0"},
    {"WATER",     "W AO1 T ER0"},
    {"BANK",      "B AE1 NG K"},
    {"MONEY",     "M AH1 N IY0"},

    // ============================================================
    // Test phrase words
    // ============================================================
    {"QUICK",     "K W IH1 K"},
    {"BROWN",     "B R AW1 N"},
    {"FOX",       "F AA1 K S"},
    {"JUMPS",     "JH AH1 M P S"},
    {"JUMP",      "JH AH1 M P"},
    {"LAZY",      "L EY1 Z IY0"},
    {"VEXINGLY",  "V EH1 K S IH0 NG L IY0"},
    {"DAFT",      "D AE1 F T"},
    {"ZEBRAS",    "Z EH1 B R AH0 S"},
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

    // ============================================================
    // Holiday / special
    // ============================================================
    {"MERRY",     "M EH1 R IY0"},
    {"CHRISTMAS", "K R IH1 S M AH0 S"},
    {"HAPPY",     "HH AE1 P IY0"},
    {"BIRTHDAY",  "B ER1 TH D EY0"},
    {"HOLIDAY",   "HH AA1 L IH0 D EY0"},
    {"WORLD",     "W ER1 L D"},

    // ============================================================
    // Extra high-value entries for calendar / office / tech use
    // ============================================================

    // Calendar / scheduling
    {"NEXT",        "N EH1 K S T"},
    {"LAST",        "L AE1 S T"},
    {"EVERY",       "EH1 V ER0 IY0"},
    {"WEEKLY",      "W IY1 K L IY0"},
    {"DAILY",       "D EY1 L IY0"},
    {"MONTHLY",     "M AH1 N TH L IY0"},
    {"ANNUALLY",    "AE1 N Y UW0 AH0 L IY0"},
    {"RECURRING",   "R IH0 K ER1 IH0 NG"},
    {"REPEAT",      "R IH0 P IY1 T"},
    {"RESCHEDULE",  "R IH0 S CH EH1 D Y AH0 L"},
    {"CANCEL",      "K AE1 N S AH0 L"},
    {"CONFIRM",     "K AH0 N F ER1 M"},
    {"CONFIRMED",   "K AH0 N F ER1 M D"},
    {"CONFIRMATION","K AH0 N F ER1 M AE1 SH AH0 N"},
    {"ALARM",       "AH0 L AA1 R M"},
    {"ALERT",       "AH1 L ER0 T"},
    {"NOTIFY",      "N OW1 T IH0 F AY1"},
    {"NOTIFICATION","N OW1 T IH0 F IH0 K EY1 SH AH0 N"},
    {"REMIND",      "R IH0 M AY1 N D"},
    {"APPOINTMENTS","AH0 P OY1 N T M AH0 N T S"},
    {"MEETINGS",    "M IY1 T IH0 N G Z"},
    {"CALLS",       "K AO1 L Z"},
    {"CONFERENCE",  "K AH0 N F ER0 AH0 N S"},
    {"EVENT",       "IH1 V AH0 N T"},
    {"EVENTS",      "IH1 V AH0 N T S"},
    {"INVITATION",  "IH0 N V IH1 T EY1 SH AH0 N"},
    {"INVITATIONS", "IH0 N V IH1 T EY1 SH AH0 N Z"},
    {"ATTENDEES",   "AH1 T EH0 N D IY0 Z"},
    {"AGENDA",      "AH1 JH EH0 N D AH0"},
    {"AGENDAS",     "AH1 JH EH0 N D AH0 Z"},

    // Office / location
    {"OFFICE",      "AA1 F IH0 S"},
    {"OFFICES",     "AA1 F IH0 S IY0 Z"},
    {"ROOM",        "R UW1 M"},
    {"ROOMS",       "R UW1 M Z"},
    {"BUILDING",    "B IH1 L D IH0 NG"},
    {"FLOOR",       "F L AO1 R"},
    {"LEVEL",       "L EH1 V AH0 L"},
    {"SUITE",       "S W AY1 T"},
    {"DESK",        "D EH1 S K"},
    {"ADDRESS",     "AH0 D R EH1 S"},
    {"CITY",        "S IH1 T IY0"},
    {"CITIES",      "S IH1 T IY0 Z"},
    {"STATE",       "S T EY1 T"},
    {"COUNTRY",     "K AW1 N T R IY0"},
    {"ZIP",         "Z IH1 P"},
    {"CODE",        "K OW1 D"},
    {"POSTAL",      "P OW1 S T AH0 L"},
    {"ZONE",        "Z OW1 N"},

    // Time zones / seasons
    {"TIMEZONE",    "T AY1 M Z OW1 N"},
    {"UTC",         "Y UW1 T IY0 S IY0"},
    {"GMT",         "JH IH1 M IY0 T IY0"},
    {"DST",         "D IH1 S T IY0"},
    {"SAVING",      "S EY1 V IH0 NG"},
    {"SUMMER",      "S AH1 M ER"},
    {"WINTER",      "W IH1 N T ER"},
    {"SPRING",      "S P R IH1 NG"},

    // Food / drink
    {"BREAKFAST",   "B R EH1 K F AH0 S T"},
    {"LUNCH",       "L AH1 N CH"},
    {"DINNER",      "D IH1 N ER"},
    {"COFFEE",      "K AO1 F IY0"},
    {"TEA",         "T IY1"},
    {"RESTAURANT",  "R EH1 S T AO1 R AH0 N T"},

    // Places
    {"SHOP",        "SH AA1 P"},
    {"STORE",       "S T AO1 R"},
    {"MALL",        "M AO1 L"},
    {"LIBRARY",     "L IH1 B R EH0 R IY0"},
    {"GYM",         "JH IH1 M"},
    {"HOSPITAL",    "HH AA1 S P IH0 T AH0 L"},
    {"CLINIC",      "K L IH1 N IH0 K"},
    {"SCHOOL",      "S K UW1 L"},
    {"COLLEGE",     "K AA1 L IH0 JH"},
    {"UNIVERSITY",  "Y UW1 V ER1 S AH0 T IY0"},

    // Technology / communication
    {"COMPUTER",    "K AH0 M P Y UW1 T ER"},
    {"LAPTOP",      "L AE1 P T AA0 P"},
    {"TABLET",      "T AE1 B AH0 L AH0 T"},
    {"SCREEN",      "S K R IY1 N"},
    {"SPEAKER",     "S P IY1 K ER"},
    {"KEYBOARD",    "K IY1 B AO1 R D"},
    {"PASSWORD",    "P AE1 S W ER0 D"},
    {"LOGIN",       "L AA1 G IH0 N"},
    {"ACCOUNT",     "AH0 K AW1 N T"},
    {"SETTINGS",    "S EH1 T IH0 NG Z"},
    {"UPDATE",      "AH0 P D EY1 T"},
    {"ERROR",       "EH1 R ER"},

    // Travel / transport
    {"FLIGHT",      "F L AY1 T"},
    {"TRAIN",       "T R EY1 N"},
    {"BUS",         "B AH1 S"},
    {"AIRPORT",     "EH1 R P AO1 R T"},
    {"GATE",        "G EY1 T"},
    {"TERMINAL",    "T ER1 M AH0 N AH0 L"},
    {"TICKET",      "T IH1 K IH0 T"},
    {"SEAT",        "S IY1 T"},
    {"DEPARTURE",   "D IH0 P AA1 R CH ER"},
    {"ARRIVAL",     "AH0 R AY1 V AH0 L"},

    // Common actions
    {"SEND",        "S EH1 N D"},
    {"RECEIVE",     "R IH0 S IY1 V"},
    {"REPLY",       "R IH0 P L AY1"},
    {"APPROVE",     "AH1 P R OW1 V"},
    {"SUBMIT",      "S AH0 B M IH1 T"},
    {"DOWNLOAD",    "D OW1 N L OW1 D"},

    // Common adjectives
    {"BIG",         "B IH1 G"},
    {"SMALL",       "S M AO1 L"},
    {"FAST",        "F AE1 S T"},
    {"QUIET",       "K W AY1 T"},
    {"BUSY",        "B IH1 Z IY0"},

    // ============================================================
    // Exception overrides
    // ============================================================
    {"WASABI",    "W AH0 S AE1 B IY0"},
    {"CHAI",      "CH AY1"}
};


inline constexpr std::size_t DICTIONARY_SIZE = sizeof(dictionary) / sizeof(dictionary[0]);

/**
 * @brief Returns `true` if the character is a whitespace separator.
 *
 * @param c Character to test.
 *
 * @return `true` for space, tab, carriage return, or newline.
 */
inline bool is_separator(char c) noexcept {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

inline bool is_word_char(char c) noexcept {
    unsigned char uc = static_cast<unsigned char>(c);
    return std::isalpha(uc) != 0 || std::isdigit(uc) != 0;
}

/**
 * @brief Legacy translator.
 *
 * Kept for backward compatibility. New code should prefer text_to_phonemes().
 */
inline std::string translate_word_phrase(const std::string& input_phrase) {
    std::string out;

    auto append_token = [&out](const char* token) {
        if (!out.empty()) {
            out.push_back(' ');
        }
        out.append(token);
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

    std::size_t i = 0;
    const std::size_t n = input_phrase.size();

    while (i < n) {
        if (is_separator(input_phrase[i])) {
            ++i;
            continue;
        }

        if (is_word_char(input_phrase[i])) {
            std::size_t j = i;
            while (j < n && is_word_char(input_phrase[j])) {
                ++j;
            }

            std::string_view word(input_phrase.data() + i, j - i);

            const PhoneticEntry* match = nullptr;
            for (const auto& entry : dictionary) {
                if (entry.text == word) {
                    match = &entry;
                    break;
                }
            }

            if (match) {
                append_view(match->phoneme);
                append_token("WBD");
            }

            i = j;
        } else {
            const char* pause = pause_token_for_punctuation(input_phrase[i]);
            if (pause) {
                append_token(pause);
            }
            ++i;
        }
    }

    return out;
}
