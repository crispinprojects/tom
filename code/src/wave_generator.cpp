
/**
 * @file wave_generator.cpp
 * @ingroup tom
 * @brief Implementation of the TOM source-filter waveform renderer.
 *
 * @details
 * This file implements the audio rendering stage of TOM.
 *
 * The acoustic chain is:
 *
 * 1. Glottal pulse train for voiced phonemes.
 * 2. Deterministic white noise for unvoiced phonemes, fricatives,
 *    plosive bursts, and aspiration.
 * 3. Six second-order formant resonators.
 * 4. Simple high-pass filtering.
 * 5. Soft clipping via `tanh`.
 * 6. Quantization to 16-bit PCM.
 *
 * The implementation is intentionally compact and portable.
 *
 * @copyright 2026 <Alan Crispin>
 * @note License: GPL-3.0-or-later
 */

#include "wave_generator.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

static constexpr float TOM_PI = 3.14159265358979323846f;
static constexpr float SAMPLE_RATE_HZ = 22050.0f;


//Tuning parameters
// static constexpr float MASTER_GAIN = 0.55f;
// constexpr float TARGET_GAIN_SUM = 1.25f;
// const float THRESHOLD = 0.75f;
// const int TARGET_PEAK = 24000;


static constexpr float MASTER_GAIN = 0.50f;
constexpr float TARGET_GAIN_SUM = 1.20f;
const float THRESHOLD = 0.70f;
const float CEILING   = 0.90f;


// Full scale for signed 16-bit PCM.
static constexpr float FULL_SCALE = 32767.0f;

/**
 * @brief Soft limit
 */
static float soft_limit(float x)
{
    if (!std::isfinite(x)) {
        return 0.0f;
    }

    // Linear up to THRESHOLD, then gently compress toward CEILING.
    //
    // This is gentler than applying tanh() to the whole signal.
    //
    // If it still sounds harsh, lower THRESHOLD to 0.65f.
    // If it sounds too soft/dynamic, raise THRESHOLD to 0.85f.

    float ax = std::fabs(x);

    if (ax <= THRESHOLD) {
        return x;
    }

    float over = ax - THRESHOLD;
    float ramp = CEILING - THRESHOLD;

    float limited = THRESHOLD + ramp * std::tanh(over / ramp);

    if (x < 0.0f) {
        return -limited;
    }

    return limited;
}


/**
 * @brief Sets biquad coefficients from center frequency and bandwidth.
 *
 * @param fc_hz            Center frequency in Hz.
 * @param bw_hz            Bandwidth in Hz.
 * @param sample_rate_hz   Sample rate in Hz.
 */
void WaveGenerator::Biquad::set(float fc_hz, float bw_hz, float sample_rate_hz) {
    if (fc_hz <= 0.0f || bw_hz <= 0.0f || sample_rate_hz <= 0.0f) {
        b0 = 0.0f;
        a1 = 0.0f;
        a2 = 0.0f;
        y1 = 0.0f;
        y2 = 0.0f;
        return;
    }

    if (bw_hz < 1.0f) {
        bw_hz = 1.0f;
    }

    float w = 2.0f * TOM_PI * fc_hz / sample_rate_hz;

    float r = std::exp(-TOM_PI * bw_hz / sample_rate_hz);
    float c = std::cos(w);

    b0 = (1.0f - r) * (1.0f - r);
    a1 = 2.0f * r * c;
    a2 = -r * r;
}

/**
 * @brief Resets the biquad filter state.
 */
void WaveGenerator::Biquad::reset() {
    y1 = 0.0f;
    y2 = 0.0f;
}

/**
 * @brief Processes one input sample through the biquad.
 *
 * @param x Input sample.
 *
 * @return Filtered output sample.
 */
float WaveGenerator::Biquad::process(float x) {
    float y = b0 * x + a1 * y1 + a2 * y2;

    y2 = y1;
    y1 = y;

    return y;
}

/**
 * @brief Initializes generator state and precomputes the glottal table.
 */
void WaveGenerator::init() {
    glottal_phase = 0.0f;
    hp_state = 0.0f;
    noise_lp_state = 0.0f;
    rng = 0x12345678u;

    have_prev_params = false;
    prev_params = RenderParams();

    reset_resonators();

    float alpha = 18.0f;

    for (int i = 0; i < 256; ++i) {
        float x = static_cast<float>(i) / 255.0f;

        float positive_lobe = std::exp(-alpha * x);
        float negative_lobe = std::exp(-alpha * (1.0f - x));

        glottal_table[i] = positive_lobe - negative_lobe;
    }
}

/**
 * @brief Returns the next deterministic pseudo-random noise sample.
 *
 * @return Noise sample in approximately [-1, 1].
 */
float WaveGenerator::next_noise() {
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;

    float n = static_cast<float>(rng) / 4294967295.0f;
    return n * 2.0f - 1.0f;
}

/**
 * @brief Applies a simple high-pass filter to a sample.
 *
 * @param x Input sample.
 *
 * @return High-pass filtered sample.
 */
float WaveGenerator::highpass(float x) {
    hp_state += 0.12f * (x - hp_state);
    return x - hp_state;
}

/**
 * @brief Resets all six formant resonators.
 */
void WaveGenerator::reset_resonators() {
    for (int i = 0; i < 6; ++i) {
        resonators[i].reset();
    }
}

/**
 * @brief Converts a `SpeechFrame` into rendering parameters.
 *
 * @param frame           Input speech frame.
 * @param sample_rate_hz  Sample rate in Hz.
 *
 * @return Rendering parameters for the waveform generator.
 */
WaveGenerator::RenderParams WaveGenerator::make_render_params(
    const SpeechFrame& frame,
    float sample_rate_hz) const
    {
        RenderParams p;

        const Formant* forms[6] = {
            &frame.f1,
            &frame.f2,
            &frame.f3,
            &frame.f4,
            &frame.f5,
            &frame.f6
        };

        for (int i = 0; i < 6; ++i) {
            float fc = static_cast<float>(forms[i]->frequency);
            float bw = static_cast<float>(forms[i]->bandwidth);

            if (fc <= 0.0f) {
                p.fc[i] = 0.0f;
                p.bw[i] = 0.0f;
            } else {
                if (bw < 1.0f) {
                    bw = 1.0f;
                }

                // But do not change the Biquad::set() angular frequency.
                if (bw < 140.0f) {
                    bw = 140.0f + fc * 0.03f;
                }

                if (bw > sample_rate_hz * 0.45f) {
                    bw = sample_rate_hz * 0.45f;
                }

                p.fc[i] = fc;
                p.bw[i] = bw;
            }

            p.gain[i] = static_cast<float>(forms[i]->amplitude) / 15.0f;
        }

        float gain_sum = 0.0f;
        for (int i = 0; i < 6; ++i) {
            gain_sum += p.gain[i];
        }

        // This is the important part.
        //
        // Instead of allowing the six formant gains to sum to a large value,
        // normalize them to a controlled total.
        //
        // The benefit is that the signal is less likely to be driven into the
        // soft limiter, which reduces harsh peak clipping.        ;

        if (gain_sum > 0.0f) {
            float scale = TARGET_GAIN_SUM / gain_sum;

            if (scale > 4.0f) {
                scale = 4.0f;
            }

            if (scale < 0.25f) {
                scale = 0.25f;
            }

            for (int i = 0; i < 6; ++i) {
                p.gain[i] *= scale;
            }
        }

        bool voiced = frame.voiced || (frame.type == PhonemeType::Voiced);

        p.voiced_gain = voiced ? 1.0f : 0.0f;

        p.noise_gain = frame.noise_gain;
        p.aspiration = frame.aspiration;

        if (p.noise_gain <= 0.0f) {
            if (frame.type == PhonemeType::Noise) {
                p.noise_gain = 0.45f;
            } else if (voiced) {
                p.noise_gain = 0.035f;
            }
        }

        if (p.aspiration <= 0.0f && frame.type == PhonemeType::Noise) {
            p.aspiration = 0.12f;
        }

        if (frame.fricative && p.noise_gain <= 0.0f) {
            p.noise_gain = 0.45f;
        }

        return p;
    }

/**
 * @brief Applies rendering parameters to the resonator chain.
 *
 * @param params           Rendering parameters.
 * @param sample_rate_hz   Sample rate in Hz.
 */
void WaveGenerator::apply_render_params(
    const RenderParams& params,
    float sample_rate_hz)
{
    for (int i = 0; i < 6; ++i) {
        resonators[i].set(params.fc[i], params.bw[i], sample_rate_hz);
    }
}

/**
 * @brief Renders scheduled speech frames into 16-bit PCM samples.
 *
 * @param input_frames   Scheduled speech frames.
 * @param volume_factor  Global volume/amplitude scaling factor.
 *
 * @return Rendered mono 16-bit PCM samples.
 */
std::vector<std::int16_t> WaveGenerator::generate_speech_wave(const std::vector<SpeechFrame>& input_frames)
{
    std::vector<SpeechFrame> frames = input_frames;

    if (frames.empty()) {
        return {};
    }

    std::vector<std::int16_t> output;
    output.reserve(std::min<std::size_t>(65536, frames.size() * 256));

    init();

    // Resonator coefficients are updated every 8 samples.
    // This reduces the cost of exp()/cos() while still producing smooth
    // formant transitions.
    //static constexpr int PARAM_UPDATE_INTERVAL = 8;
    static constexpr int PARAM_UPDATE_INTERVAL = 4;


    for (std::size_t f = 0; f < frames.size(); ++f) {
        const SpeechFrame& cur = frames[f];

        // Reset filter state at the start of an utterance or after silence.
        if (f == 0 || frames[f - 1].type == PhonemeType::Silence) {
            reset_resonators();
            hp_state = 0.0f;
            noise_lp_state = 0.0f;
            have_prev_params = false;
        }

        float pitch = static_cast<float>(cur.pitch);
        if (pitch <= 0.0f) {
            pitch = 64.0f;
        }

        // The scheduler now owns the sentence-level contour.
        // Do not force a global downward intonation curve here.
        if (pitch < 30.0f) {
            pitch = 30.0f;
        }
        if (pitch > 500.0f) {
            pitch = 500.0f;
        }

        int samples_to_render = static_cast<int>(SAMPLE_RATE_HZ / pitch);

        if (samples_to_render < 8) {
            samples_to_render = 8;
        }
        if (samples_to_render > 1024) {
            samples_to_render = 1024;
        }

        if (cur.type == PhonemeType::Silence) {
            reset_resonators();
            hp_state = 0.0f;
            noise_lp_state = 0.0f;
            have_prev_params = false;

            for (int s = 0; s < samples_to_render; ++s) {
                output.push_back(0);
            }

            continue;
        }

        RenderParams target = make_render_params(cur, SAMPLE_RATE_HZ);

        // If we are starting fresh, fade the source in from zero rather than
        // snapping directly to full voicing/noise.
        if (!have_prev_params) {
            prev_params = target;
            prev_params.voiced_gain = 0.0f;
            prev_params.noise_gain = 0.0f;
            prev_params.aspiration = 0.0f;
            have_prev_params = true;
        }

        bool plosive = cur.plosive;

        for (int s = 0; s < samples_to_render; ++s) {
            float white_raw = next_noise();
            //float white = 0.65f * white_raw + 0.35f * noise_lp_state;
            //float white = 0.65f * white_raw + 0.35f * noise_lp_state; //less muffle
            float white = 0.75f * white_raw + 0.25f * noise_lp_state; //less agreesive

            noise_lp_state = white;


            // Smoothstep interpolation between previous and target parameters.
            float t = 1.0f;
            if (samples_to_render > 1) {
                t = static_cast<float>(s) / static_cast<float>(samples_to_render - 1);
            }

            float alpha = t * t * (3.0f - 2.0f * t);

            RenderParams params;

            for (int i = 0; i < 6; ++i) {
                params.fc[i] =
                prev_params.fc[i] +
                (target.fc[i] - prev_params.fc[i]) * alpha;

                params.bw[i] =
                prev_params.bw[i] +
                (target.bw[i] - prev_params.bw[i]) * alpha;

                params.gain[i] =
                prev_params.gain[i] +
                (target.gain[i] - prev_params.gain[i]) * alpha;
            }

            params.noise_gain =
            prev_params.noise_gain +
            (target.noise_gain - prev_params.noise_gain) * alpha;

            params.aspiration =
            prev_params.aspiration +
            (target.aspiration - prev_params.aspiration) * alpha;

            params.voiced_gain =
            prev_params.voiced_gain +
            (target.voiced_gain - prev_params.voiced_gain) * alpha;

            // Update resonator coefficients periodically rather than every
            // single sample.
            if ((s % PARAM_UPDATE_INTERVAL == 0) ||
                (s == samples_to_render - 1)) {
                apply_render_params(params, SAMPLE_RATE_HZ);
                }

                float noise = 0.0f;

            if (params.noise_gain > 0.0f) {
                noise += white * params.noise_gain;
            }

            if (params.aspiration > 0.0f) {
                noise += white * params.aspiration * 0.35f;
            }

            if (plosive) {
                if (s < 24) {
                    float burst = std::exp(-s * 0.65f);
                    noise += white * 0.85f * burst;
                }
            }


            if (noise != 0.0f) {
                noise = highpass(noise);
            }

            float source = 0.0f;

            if (params.voiced_gain > 0.0f) {
                int idx = static_cast<int>(glottal_phase * 255.0f);
                if (idx > 255) {
                    idx = 255;
                }

                source += params.voiced_gain * glottal_table[idx];
            }

            source += noise;

            float y = 0.0f;

            for (int i = 0; i < 6; ++i) {
                y += params.gain[i] * resonators[i].process(source);
            }

            //float out = std::tanh(y);

            float driven = y * MASTER_GAIN;
            float out = soft_limit(driven);


            if (!std::isfinite(out)) {
                out = 0.0f;
            }

            long scaled = std::lround(out * FULL_SCALE);

            if (scaled > 32767) {
                scaled = 32767;
            }
            if (scaled < -32768) {
                scaled = -32768;
            }

            output.push_back(static_cast<std::int16_t>(scaled));

            glottal_phase += pitch / SAMPLE_RATE_HZ;

            if (glottal_phase >= 1.0f) {
                glottal_phase -= 1.0f;
            }
        }

        prev_params = target;
        have_prev_params = true;
    }

    return output;
}
