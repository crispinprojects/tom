/**
 * @file lookup_tables.hpp
 * @ingroup tom
 * @brief Acoustic lookup tables for phoneme descriptors.
 *
 * @details
 * This header contains the phoneme rule tables used by the scheduler
 * and wave generator.
 *
 * Each phoneme descriptor provides:
 * - phoneme name
 * - phoneme class
 * - formant frequencies
 * - formant amplitudes
 * - formant bandwidths
 *
 * The table is intentionally static so that TOM remains lightweight
 * and suitable for embedded use.
 *
 * @copyright 2026 <Alan Crispin>
 * @note License: GPL-3.0-or-later
 */
#pragma once

#include <cstdint>
#include <cstddef>

enum class PhonemeType : std::uint8_t {
    Voiced = 0,   // Vowels, liquids, nasals
    Noise = 1,    // Fricatives, plosives, stops
    Silence = 2   // Pauses
};

/**
 * @struct PhonemeDescriptor
 * @brief Structure describing the acoustic characteristics of a phoneme.
 *
 * This structure defines all parameters needed to generate a specific phonetic sound,
 * including formant frequencies, amplitudes, bandwidths, and classification flags.
 */
struct PhonemeDescriptor {
    const char* name;

    std::uint16_t f1_hz;
    std::uint16_t f2_hz;
    std::uint16_t f3_hz;
    std::uint16_t f4_hz;
    std::uint16_t f5_hz;
    std::uint16_t f6_hz;

    std::uint8_t a1;
    std::uint8_t a2;
    std::uint8_t a3;
    std::uint8_t a4;
    std::uint8_t a5;
    std::uint8_t a6;

    std::uint16_t b1;
    std::uint16_t b2;
    std::uint16_t b3;
    std::uint16_t b4;
    std::uint16_t b5;
    std::uint16_t b6;

    PhonemeType type;
};

/**
 * @var tom_phoneme_rules
 * @brief Array of phonetic descriptors defining the complete TOM phoneme set.
 *
 * This lookup table contains detailed acoustic parameters for 67 standard ARPAbet phonemes,
 * including vowels, consonants (stops, fricatives, nasals, liquids), and special symbols.
 * Each entry defines six formant frequencies, amplitudes, bandwidths, and classification flags
 * needed for high-quality speech synthesis.
 */
inline constexpr PhonemeDescriptor tom_phoneme_rules[] = {
    // Vowels and diphthongs
    // { "IY",   270, 2290, 3010, 4000, 5000, 6000,
    //    14, 12, 10, 8, 6, 4,
    //    50, 200, 400, 198, 248, 298, PhonemeType::Voiced },
    { "IY",   270, 2290, 3010, 4000, 5000, 6000,
        14, 12, 10, 8, 6, 4,
        60, 220, 420, 198, 248, 298, PhonemeType::Voiced },


    // { "IH",   390, 1990, 2550, 3500, 4500, 5500,
    //    14, 13, 10, 8, 6, 4,
    //    50, 100, 140, 179, 229, 279, PhonemeType::Voiced },

        { "IH",   390, 1990, 2550, 3500, 4500, 5500,
            14, 13, 10, 8, 6, 4,
            65, 130, 180, 179, 229, 279, PhonemeType::Voiced },


    // { "EH",   530, 1760, 2820, 3800, 4800, 5800,
    //    14, 12, 10, 8, 6, 4,
    //    60, 90, 200, 175, 225, 275, PhonemeType::Voiced },

        { "EH",   530, 1760, 2820, 3800, 4800, 5800,
            14, 12, 10, 8, 6, 4,
            75, 120, 220, 175, 225, 275, PhonemeType::Voiced },


    // { "AE",   730, 1700, 2500, 3500, 4500, 5500,
    //    15, 11, 9, 8, 6, 4,
    //    70, 130, 300, 172, 217, 272, PhonemeType::Voiced },

        { "AE",   730, 1700, 2500, 3500, 4500, 5500,
            15, 11, 9, 8, 6, 4,
            85, 150, 320, 172, 217, 272, PhonemeType::Voiced },


    // { "AA",   700, 1100, 2500, 3500, 4500, 5500,
    //    15, 10, 8, 8, 6, 4,
    //    130, 70, 160, 168, 223, 278, PhonemeType::Voiced },

        { "AA",   700, 1100, 2500, 3500, 4500, 5500,
            15, 10, 8, 8, 6, 4,
            150, 95, 180, 168, 223, 278, PhonemeType::Voiced },


    // { "AH",   620, 1200, 2400, 3400, 4400, 5400,
    //    14, 11, 9, 8, 6, 4,
    //    80, 50, 140, 168, 223, 278, PhonemeType::Voiced },

       { "AH",   620, 1200, 2400, 3400, 4400, 5400,
           14, 11, 9, 8, 6, 4,
           100, 80, 160, 168, 223, 278, PhonemeType::Voiced },


    // { "AO",   570, 850, 2500, 3500, 4500, 5500,
    //    15, 10, 8, 8, 6, 4,
    //    90, 100, 80, 179, 224, 279, PhonemeType::Voiced },

       { "AO",   570, 850, 2500, 3500, 4500, 5500,
           15, 10, 8, 8, 6, 4,
           110, 120, 100, 179, 224, 279, PhonemeType::Voiced },


    // { "UH",   440, 960, 2300, 3300, 4300, 5300,
    //    14, 11, 8, 8, 6, 4,
    //    80, 100, 80, 168, 218, 268, PhonemeType::Voiced },

        { "UH",   440, 960, 2300, 3300, 4300, 5300,
            14, 11, 8, 8, 6, 4,
            100, 120, 100, 168, 218, 268, PhonemeType::Voiced },


    // { "UW",   300, 870, 2240, 3200, 4200, 5200,
    //    13, 10, 8, 8, 6, 4,
    //    65, 110, 140, 160, 210, 260, PhonemeType::Voiced },

        { "UW",   300, 870, 2240, 3200, 4200, 5200,
            13, 10, 8, 8, 6, 4,
            80, 130, 160, 160, 210, 260, PhonemeType::Voiced },


    // { "ER",   490, 1350, 1690, 2690, 3690, 4690,
    //    14, 12, 10, 8, 6, 4,
    //    100, 60, 110, 82, 87, 92, PhonemeType::Voiced },

        { "ER",   490, 1350, 1690, 2690, 3690, 4690,
            14, 12, 10, 8, 6, 4,
            120, 90, 130, 82, 87, 92, PhonemeType::Voiced },


    { "AX",   500, 1500, 2500, 3500, 4500, 5500,
       12, 10, 8, 8, 6, 4,
       80, 50, 140, 174, 224, 274, PhonemeType::Voiced },

    { "IX",   390, 1990, 2550, 3550, 4550, 5550,
       13, 11, 9, 8, 6, 4,
       50, 100, 140, 176, 226, 276, PhonemeType::Voiced },

    { "EY",   500, 2000, 2600, 3600, 4600, 5600,
       14, 12, 10, 8, 6, 4,
       70, 100, 200, 176, 226, 276, PhonemeType::Voiced },

    { "OW",   430, 850, 2300, 3300, 4300, 5300,
       14, 10, 8, 8, 6, 4,
       80, 70, 70, 165, 215, 265, PhonemeType::Voiced },

    { "AW",   520, 1000, 2350, 3350, 4350, 5350,
       12, 9, 7, 8, 6, 4,
       80, 70, 140, 178, 223, 278, PhonemeType::Voiced },

    { "AY",   500, 1500, 2550, 3550, 4550, 5550,
       12, 9, 8, 8, 6, 4,
       100, 70, 200, 168, 223, 278, PhonemeType::Voiced },

    { "OY",   450, 1400, 2500, 3500, 4500, 5500,
       12, 9, 8, 8, 6, 4,
       80, 50, 130, 170, 220, 270, PhonemeType::Voiced },

    // Stops
    { "B",    400, 1200, 2200, 3200, 4200, 5200,
       10, 7, 4, 8, 6, 4,
       65, 90, 125, 500, 600, 800, PhonemeType::Noise },

    { "P",    400, 1500, 3000, 4000, 5000, 6000,
       9, 7, 5, 8, 6, 4,
       300, 190, 185, 500, 600, 800, PhonemeType::Noise },

    { "D",    1800, 2800, 4000, 5000, 6000, 7000,
       10, 8, 5, 8, 6, 4,
       60, 100, 170, 500, 600, 800, PhonemeType::Noise },

    { "T",    3000, 4500, 6000, 7000, 8000, 9000,
       8, 9, 8, 8, 6, 4,
       300, 180, 220, 500, 600, 800, PhonemeType::Noise },

    { "G",    500, 1500, 2500, 3500, 4500, 5500,
       10, 7, 4, 8, 6, 4,
       70, 145, 190, 500, 600, 800, PhonemeType::Noise },

    { "K",    1800, 3000, 5000, 6000, 7000, 8000,
       8, 9, 7, 8, 6, 4,
       280, 220, 250, 500, 600, 800, PhonemeType::Noise },

    // Fricatives
    { "F",    300, 2500, 4000, 5000, 6000, 7000,
       8, 7, 5, 8, 6, 4,
       225, 120, 175, 500, 600, 800, PhonemeType::Noise },

    { "TH",   300, 2200, 3500, 4500, 5500, 6500,
       7, 6, 4, 8, 6, 4,
       200, 90, 200, 500, 600, 800, PhonemeType::Noise },

    { "DH",   300, 2200, 3500, 4500, 5500, 6500,
       7, 6, 4, 8, 6, 4,
       60, 95, 185, 500, 600, 800, PhonemeType::Noise },

    { "S",    500, 4500, 6500, 7500, 8500, 9500,
       2, 8, 12, 8, 6, 4,
       200, 95, 220, 500, 600, 800, PhonemeType::Noise },

    { "SH",   300, 2500, 4000, 5000, 6000, 7000,
       4, 9, 8, 8, 6, 4,
       200, 110, 280, 500, 600, 800, PhonemeType::Noise },

    { "ZH",   300, 2500, 4000, 5000, 6000, 7000,
       4, 9, 8, 8, 6, 4,
       200, 100, 300, 500, 600, 800, PhonemeType::Noise },

    { "CH",   1200, 3000, 5000, 6000, 7000, 8000,
       5, 9, 8, 8, 6, 4,
       200, 110, 270, 500, 600, 800, PhonemeType::Noise },

    { "JH",   1200, 3000, 5000, 6000, 7000, 8000,
       5, 9, 8, 8, 6, 4,
       50, 110, 270, 500, 600, 800, PhonemeType::Noise },

    // Voiced fricatives
    { "V",    300, 2500, 4000, 5000, 6000, 7000,
       8, 7, 5, 8, 6, 4,
       55, 95, 125, 500, 600, 800, PhonemeType::Voiced },

    { "Z",    500, 4500, 6500, 7500, 8500, 9500,
       2, 8, 12, 8, 6, 4,
       70, 60, 180, 500, 600, 800, PhonemeType::Voiced },

    // Glottal fricative
    { "HH",   500, 1500, 2500, 3500, 4500, 5500,
       5, 4, 3, 8, 6, 4,
       300, 160, 300, 500, 600, 800, PhonemeType::Voiced },

    // Nasals
    { "M",    280, 900, 2200, 3200, 4200, 5200,
       10, 5, 3, 8, 6, 4,
       70, 110, 450, 500, 600, 800, PhonemeType::Voiced },

    { "N",    280, 1700, 2600, 3600, 4600, 5600,
       10, 6, 4, 8, 6, 4,
       70, 110, 450, 500, 600, 800, PhonemeType::Voiced },

    { "NG",   300, 900, 2200, 3200, 4200, 5200,
       10, 5, 3, 8, 6, 4,
       160, 150, 100, 500, 600, 800, PhonemeType::Voiced },

    // Liquids and glides
    { "W",    300, 610, 2200, 3200, 4200, 5200,
       12, 9, 7, 8, 6, 4,
       50, 80, 60, 500, 600, 800, PhonemeType::Voiced },

    { "R",    490, 800, 1690, 2690, 3690, 4690,
       13, 11, 9, 8, 6, 4,
       70, 100, 120, 500, 600, 800, PhonemeType::Voiced },

    { "L",    360, 1030, 2880, 3880, 4880, 5880,
       13, 10, 5, 8, 6, 4,
       50, 100, 280, 500, 600, 800, PhonemeType::Voiced },

    { "Y",    280, 2250, 3100, 4100, 5100, 6100,
       12, 13, 10, 8, 6, 4,
       40, 250, 500, 500, 600, 800, PhonemeType::Voiced },

    // Others
    { "H",    700, 1200, 2500, 3500, 4500, 5500,
       5, 4, 3, 8, 6, 4,
       200, 120, 200, 500, 600, 800, PhonemeType::Noise },

    { "UX",   300, 870, 2240, 3240, 4240, 5240,
       13, 10, 8, 8, 6, 4,
       65, 110, 140, 160, 210, 260, PhonemeType::Voiced },

    { "OH",   570, 850, 2500, 3500, 4500, 5500,
       14, 10, 8, 8, 6, 4,
       90, 100, 80, 179, 224, 279, PhonemeType::Voiced },

    { "EL",   350, 1200, 2500, 3500, 4500, 5500,
       10, 7, 5, 8, 6, 4,
       65, 60, 80, 500, 600, 800, PhonemeType::Voiced },

    { "SIL",  0, 0, 0, 0, 0, 0,
       0, 0, 0, 0, 0, 0,
       0, 0, 0, 0, 0, 0, PhonemeType::Silence }
};

/**
 * @def TOTAL_TOM_PHONEMES
 * @brief Macro defining the total number of phonemes in the tom_phoneme_rules table.
 */
inline constexpr std::size_t TOTAL_TOM_PHONEMES =
    sizeof(tom_phoneme_rules) / sizeof(tom_phoneme_rules[0]);


