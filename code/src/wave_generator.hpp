/**
 * @file wave_generator.hpp
 * @brief Defines the TOM source-filter speech waveform generator.
 *
 * @details
 * This header declares the acoustic renderer used by TOM. It converts a
 * sequence of scheduled `SpeechFrame` objects into PCM audio samples.
 *
 * The synthesis model is a simplified source-filter model:
 *
 * 1. A Rosenberg-style glottal pulse train provides the voiced source signal.
 * 2. A pseudo-random noise source provides unvoiced, fricative, plosive, and
 *    aspiration energy.
 * 3. The source signal is passed through six second-order IIR resonators.
 * 4. The resonator outputs are mixed, soft-clipped, and quantized to PCM.
 *
 * This is a major improvement over directly summing six pure sine waves at
 * formant frequencies. The glottal source contains a rich harmonic spectrum,
 * and the resonators shape that spectrum in a way that is closer to real
 * vocal-tract behaviour.
 *
 * @note
 * The renderer is still computed in the time domain, sample by sample. The
 * "frequency-domain" aspect refers to the fact that the resonators are designed
 * from formant center frequencies and bandwidths, so they act as frequency-
 * selective filters.
 */

#pragma once

#include "lookup_tables.hpp"

#include <cstdint>
#include <vector>

/**
 * @struct Formant
 * @brief A single formant/resonator slot.
 */
struct Formant {
    std::uint16_t frequency = 0;
    std::uint16_t amplitude = 0;
    std::uint16_t bandwidth = 0;
};

/**
 * @struct SpeechFrame
 * @brief A scheduled acoustic state for one short speech segment.
 */
struct SpeechFrame {
    Formant f1;
    Formant f2;
    Formant f3;
    Formant f4;
    Formant f5;
    Formant f6;

    std::uint16_t pitch = 0;
    PhonemeType type = PhonemeType::Silence;

    bool voiced = false;
    bool plosive = false;
    bool fricative = false;

    float noise_gain = 0.0f;
    float aspiration = 0.0f;
};

/**
 * @class WaveGenerator
 * @brief Renders scheduled speech frames into signed 16-bit PCM audio.
 *
 * @details
 * This version smoothly interpolates formant frequencies, bandwidths,
 * formant gains, noise gain, aspiration, and voicing between frames.
 *
 * That reduces abrupt clicks and makes consonant-vowel transitions more
 * continuous.
 */
class WaveGenerator {
public:
    WaveGenerator() {
        init();
    }

    void init();

    /**
     * @brief Generates signed 16-bit PCM audio from speech frames.
     *
     * @param frames        Scheduled speech frames.
     * @param volume_factor Additional linear gain applied to the output.
     *
     * @return A vector of signed 16-bit PCM samples.
     */

    std::vector<std::int16_t> generate_speech_wave(const std::vector<SpeechFrame>& frames);


private:
    /**
     * @struct Biquad
     * @brief A second-order IIR resonator used as a formant filter.
     */
    struct Biquad {
        float b0 = 0.0f;
        float a1 = 0.0f;
        float a2 = 0.0f;

        float y1 = 0.0f;
        float y2 = 0.0f;

        void set(float fc_hz, float bw_hz, float sample_rate_hz);
        void reset();
        float process(float x);
    };

    /**
     * @struct RenderParams
     * @brief Smoothable rendering parameters for one speech frame.
     *
     * @details
     * These are the parameters that are interpolated between frames:
     *
     * - formant frequencies
     * - formant bandwidths
     * - formant gains
     * - noise gain
     * - aspiration
     * - voiced source gain
     */
    struct RenderParams {
        float fc[6] = {0.0f};
        float bw[6] = {0.0f};
        float gain[6] = {0.0f};

        float noise_gain = 0.0f;
        float aspiration = 0.0f;
        float voiced_gain = 0.0f;
    };

    Biquad resonators[6];

    float glottal_table[256];
    float glottal_phase = 0.0f;

    std::uint32_t rng = 0x12345678u;
    float hp_state = 0.0f;

    bool have_prev_params = false;
    RenderParams prev_params;

    float next_noise();
    float highpass(float x);

    void reset_resonators();

    RenderParams make_render_params(
        const SpeechFrame& frame,
        float sample_rate_hz) const;

        void apply_render_params(
            const RenderParams& params,
            float sample_rate_hz);

    float noise_lp_state = 0.0f;


};
