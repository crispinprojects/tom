# TOM C++ Speech Synthesizer

TOM is a compact English text-to-speech synthesizer written in C++.

It converts text into phonetic tokens, plans syllable-level prosody, schedules acoustic speech frames and renders 16-bit PCM WAV audio using a simplified source-filter speech model. This is the C++ version of TOM (earlier implementations were written in C). It is a significant improvement over the original time-domain six-sine formant synthesizer because it now uses a source-filter model rather than simply adding pure tones at formant frequencies. TOM is functional but still a work-in-progress prototype.

TOM is not a full Klatt-style engine like espeak/espeak-ng. It uses simplified G2P, prosody, and lexical handling rather than a full linguistic speech pipeline. It is intended as a learning project and a lightweight speech backend, not as a production-grade speech engine.

---

## Overview

TOM generates speech using a simplified source-filter model:

1. Text is normalized and converted into ARPAbet-style phoneme tokens.
2. A prosody planner builds syllables and assigns timing, amplitude, and pitch hints.
3. The scheduler converts phonemes and prosody into `SpeechFrame` objects.
4. A Rosenberg-style glottal source provides the voiced signal.
5. A noise source provides energy for fricatives, plosives, and aspiration.
6. The source and noise are filtered through six second-order IIR formant resonators.
7. The resonator outputs are mixed, soft-clipped, and quantized to 16-bit PCM.
8. The result can be written to a WAV file.

The overall model is:

```text
text
  ↓
phonemes
  ↓
prosody plan
  ↓
speech frames
  ↓
source-filter synthesis
  ↓
PCM / WAV
```

---

## Architecture

The pipeline is:

```text
Raw text
  ↓
Text normalization
  ↓
Lexicon / G2P phoneme translation
  ↓
Syllabification and prosody planning
  ↓
SpeechFrame scheduling
  ↓
WaveGenerator rendering
  ↓
16-bit PCM WAV output
```

### Project Files

```text
tom/
├── Makefile
└── src/
    ├── main.cpp
    ├── dictionary.hpp
    ├── lookup_tables.hpp
    ├── scheduler.hpp
    ├── scheduler.cpp
    ├── wave_generator.hpp
    ├── wave_generator.cpp
    ├── text_frontend.hpp
    └── text_frontend.cpp
```

### File Information

| File | Purpose |
|---|---|
| `main.cpp` | Command-line interface, WAV writing, console diagnostics |
| `text_frontend.hpp` | Text normalization and phoneme translation API |
| `text_frontend.cpp` | Text normalization, dictionary lookup, G2P fallback |
| `dictionary.hpp` | Lexicon of known words mapped to ARPAbet-style phonemes |
| `lookup_tables.hpp` | Phoneme descriptors: formants, amplitudes, bandwidths, phoneme type |
| `scheduler.hpp` | Prosody and scheduling API |
| `scheduler.cpp` | Syllabification, prosody planning, speech-frame scheduling |
| `wave_generator.hpp` | Audio renderer API |
| `wave_generator.cpp` | Glottal source, noise source, formant filters, PCM rendering |


---

## Pre-built Binary

A pre-built binary of the latest version of TOM for x86 Linux computers can be downloaded from the binary directory.  Once downloaded and unzipped make sure that TOM has executable permissions before running. To change permissions and run TOM from the terminal use the commands below.

```bash
chmod +x tom
./tom
```

Below is a text-to-speech example.

```bash
./tom "Hello, my name is Tom." -speed 112 -pitch 72 -wav tom.wav && aplay tom.wav

```

## Build

Use the Makefile:

```bash
make
```

Alternatively, compile directly:

```bash
g++ -std=c++20 -O2 -Wall -Wextra -pthread \
    -o tom \
    src/main.cpp \
    src/text_frontend.cpp \
    src/scheduler.cpp \
    src/wave_generator.cpp \
    -lm
```

If your toolchain targets C++17, you can use `-std=c++17` instead of `-std=c++20`.

---

## Basic Usage

Synthesize speech to a WAV file:

```bash
./tom "HELLO MY NAME IS TOM" -speed 96 -pitch 96  -wav hello.wav
```

Play the result:

```bash
aplay hello.wav
```

Enable debug diagnostics:

```bash
./tom "HELLO MY NAME IS TOM" -speed 96 -pitch 96 -av 1.8 -wav hello.wav -debug
```

### Command-Line Options

```text
tom "Phrase Text" [options]

options:
 -wav filename    Output to a 16-bit PCM WAV file
 -speed value     Speech speed parameter
 -pitch value     Base pitch parameter 
 -debug           Enable detailed console diagnostics
 -v               Print version information
```

By default, TOM does not print detailed diagnostics. Use `-debug` when you want to inspect normalization, phoneme lookup, prosody planning, and audio statistics.

---

## Text Front End

The text front end converts raw text into phoneme tokens before prosody and synthesis.

It performs:

- uppercasing
- space normalization
- email normalization
- time normalization
- number normalization
- ordinal normalization
- decimal normalization
- percentage normalization
- abbreviation normalization
- contraction expansion
- lexicon lookup
- rule-based G2P fallback for unknown words

Example normalization:

```text
9:30 AM
```

may become:

```text
NINE THIRTY AM
```

and then be converted into phoneme tokens using the dictionary or fallback rules.

Examples:

```
./tom  "Wednesday, 23rd December"  -speed 96  -pitch 96 -wav date.wav && aplay date.wav
```
```
./tom  "The time is 5:14 PM"  -speed 96  -pitch 96 -wav time.wav && aplay time.wav
```
### Pronunciation Lookup Order

For each word, TOM generally tries:

1. Exact dictionary match.
2. Fuzzy plural or related-form lookup, where appropriate.
3. Forced pronunciation override.
4. Rule-based G2P fallback.

The dictionary is the preferred pronunciation source because it gives controlled, stable pronunciations for known words.

### G2P Fallback

TOM includes a basic rule-based grapheme-to-phoneme fallback for unknown words.

It handles common patterns such as:

- common consonants
- common vowels
- `TION`
- `SION`
- `IC`
- `ITY`
- `ING`
- `ED`
- `LY`
- `ER`
- `OUS`
- `FUL`
- magic-e / silent-e patterns
- some suffix stress patterns

However, the G2P engine is still limited. It is not a full context-sensitive English pronouncer.

Words that may still be problematic include:

- rare words
- proper nouns
- irregular spellings
- homographs
- words whose pronunciation depends on context
- scientific or technical vocabulary
- brand names
- invented words

---

## Dictionary

The dictionary maps known words to ARPAbet-style phoneme sequences.

Examples:

```cpp
{"THE",       "DH IH0"},
{"QUICK",     "K W IH1 K"},
{"BROWN",     "B R AW1 N"},
{"FOX",       "F AA1 K S"},
```

The current dictionary is organised into semantic groups, including:

- calendar and days
- months
- ordinal and cardinal numbers
- time and date helpers
- articles, pronouns, and auxiliaries
- prepositions and conjunctions
- common verbs
- time and day words
- social phrases
- abbreviations
- common nouns
- calendar and scheduling vocabulary
- office and location vocabulary
- technology and communication vocabulary
- travel and transport vocabulary
- common adjectives
- exception overrides

This structure is intended to make the lexicon easier to maintain as it grows.

---

## Prosody and Intonation

TOM uses a rule-based prosody model to make speech less flat.

The scheduler builds a syllable-level prosody plan before generating acoustic frames.

It considers:

- syllable stress
- syllable nucleus
- onset and coda assignment
- phrase start
- phrase end
- final syllable
- sentence type
- punctuation pauses
- word boundaries
- relative duration
- relative amplitude
- relative pitch offset

This is intentionally lightweight. It is not a full linguistic prosody engine.

In speech, the coda is the consonant sound, or group of consonants, after the vowel at the end of a syllable. The vowel is the syllable’s centre, or nucleus.

For example, using  the ARPAbet for “cat”:

K AE1 T

```
    K = onset consonant
    AE1 = vowel nucleus (1 marks primary stress)
    T = coda consonant
```


### Sentence Type Detection

TOM uses sentence punctuation to choose a basic intonation contour.

| Sentence type | Trigger | Behaviour |
|---|---|---|
| Declarative | `.` | Falling final movement |
| Question | `?` | Rising final movement |
| Exclamation | `!` | Stronger emphatic final movement |
| Neutral | no sentence punctuation | Flat or mild contour |

Example:

```text
HELLO.
HELLO?
HELLO!
```

are scheduled with different final-syllable behaviour.

### Punctuation Pauses

Punctuation is converted into pause tokens.

| Punctuation | Pause token | Meaning |
|---|---|---|
| `,` | `SIL_SHORT` | Short phrase pause |
| `;` | `SIL_MEDIUM` | Medium phrase pause |
| `:` | `SIL_MEDIUM` | Medium phrase pause |
| `.` | `SIL_LONG` | Sentence-final pause |
| `?` | `SIL_LONG` | Sentence-final question pause |
| `!` | `SIL_LONG` | Sentence-final exclamation pause |

These pauses are scheduled as silence frames.

### Word Boundaries

The text front end emits a word boundary token:

```text
WBD
```

`WBD` is not a pause. It is used by the prosody planner to avoid assigning consonants across word boundaries.

Example:

```text
MY NAME IS TOM
```

is planned as separate words rather than one continuous phoneme string.

### Syllable Prosody

Each syllable receives:

- duration scale
- amplitude scale
- pitch offset
- phrase flags
- final-syllable flag

Stressed syllables are generally:

- longer
- louder
- more pitch-accented

than unstressed syllables.

---

## Scheduler

The scheduler converts phoneme strings into `SpeechFrame` objects.

It handles:

- syllabification
- stress parsing
- phrase boundaries
- sentence contours
- pause scheduling
- word-boundary-aware planning
- duration estimation
- amplitude scaling
- pitch offset application
- formant smoothing hints
- voicing and noise hints

The scheduler produces frames containing:

- formant frequencies
- formant amplitudes
- formant bandwidths
- pitch
- voicing state
- plosive hints
- fricative hints
- noise gain
- aspiration hints

These frames are then rendered by the waveform generator.

---

## Audio Model

TOM uses a simplified source-filter model.

```text
glottal source + noise source
    ↓
six biquad formant resonators
    ↓
mixing and soft clipping
    ↓
16-bit PCM output
```

### Glottal Source

The voiced source is generated from a Rosenberg-style glottal pulse table.

A pure sine wave contains only one frequency. A glottal pulse train contains a richer harmonic spectrum:

```text
f0, 2*f0, 3*f0, 4*f0, ...
```

This harmonic richness is important for vowel synthesis.

### Formant Resonators

The source signal is passed through six second-order IIR resonators.

Each resonator approximates one vocal-tract formant:

```text
f1, f2, f3, f4, f5, f6
```

Each resonator is configured using:

- center frequency
- bandwidth
- sample rate

The center frequency controls where the resonance peaks. The bandwidth controls how broad the resonance is.

### Biquad Resonators

In TOM, each formant is modeled as a biquad resonator.

A simple resonator form is:

```text
y[n] = b0 * x[n] + a1 * y[n-1] + a2 * y[n-2]
```

where:

- `x[n]` is the current input sample
- `y[n]` is the current output sample
- `y[n-1]` and `y[n-2]` are previous output samples

For a formant with center frequency `fc` and bandwidth `bw`, the coefficients are calculated using the sample rate.

This allows each formant to shape the full source spectrum rather than adding a single isolated sine wave.

### Noise, Fricatives, and Plosives

A noise source is used for:

- fricatives such as `F`, `S`, `SH`, `TH`
- plosive bursts such as `P`, `T`, `K`, `B`, `D`, `G`
- aspiration
- breathiness

This allows TOM to produce more realistic consonants than a pure additive sine-wave model.

### Output

The waveform renderer outputs:

- 16-bit signed PCM
- 22050 Hz
- mono
- WAV-compatible audio data

The renderer applies:

- glottal source generation
- noise source generation
- formant filtering
- smoothing
- soft clipping
- PCM quantization

---

## Debug Output

TOM prints detailed diagnostics only when `-debug` is used.

Example:

```bash
./tom  "Tom, wishes you a happy Christmas!" -debug  -speed 96  -pitch 96 -wav xmas.wav && aplay xmas.wav
Input: Tom, wishes you a happy Christmas!
Speed: 96, Pitch: 96
[G2P] TOM
[G2P] WISHES
[LEXICON] YOU
[LEXICON] A
[LEXICON] HAPPY
[LEXICON] CHRISTMAS
Sentence: Tom, wishes you a happy Christmas!
Normalized sentence: TOM, WISHES YOU A HAPPY CHRISTMAS!
Word-by-word phonetic output:
[Tom,] T AA1 M WBD SIL_SHORT
[wishes] W AY1 SH IH0 Z WBD
[you] Y UW1 WBD
[a] AH0 WBD
[happy] HH AE1 P IY0 WBD
[Christmas!] K R IH1 S M AH0 S WBD SIL_LONG
Prosody plan: 9 syllables
  [0] nucleus=AA stress=1 phrase_start phrase_end dur=1.49379 amp=1.1424 pitch_off=15 phones: T(onset) AA(nucleus) M(coda)
  [1] nucleus=AY stress=1 phrase_start dur=1.479 amp=1.1424 pitch_off=13.75 phones: W(onset) AY(nucleus)
  [2] nucleus=IH stress=0 dur=0.82 amp=0.9 pitch_off=3.5 phones: SH(onset) IH(nucleus) Z(coda)
  [3] nucleus=UW stress=1 dur=1.45 amp=1.12 pitch_off=9.25 phones: Y(onset) UW(nucleus)
  [4] nucleus=AH stress=0 dur=0.82 amp=0.9 pitch_off=1 phones: AH(nucleus)
  [5] nucleus=AE stress=1 dur=1.45 amp=1.12 pitch_off=6.75 phones: HH(onset) AE(nucleus)
  [6] nucleus=IY stress=0 dur=0.82 amp=0.9 pitch_off=-1.5 phones: P(onset) IY(nucleus)
  [7] nucleus=IH stress=1 dur=1.45 amp=1.12 pitch_off=4.25 phones: K(onset) R(onset) IH(nucleus) S(coda)
  [8] nucleus=AH stress=0 phrase_end final dur=0.8282 amp=0.9 pitch_off=-11 phones: M(onset) AH(nucleus) S(coda)
Phonetic output (raw): T AA1 M WBD SIL_SHORT W AY1 SH IH0 Z WBD Y UW1 WBD AH0 WBD HH AE1 P IY0 WBD K R IH1 S M AH0 S WBD SIL_LONG
Final phoneme stream: T AA1 M WBD SIL_SHORT W AY1 SH IH0 Z WBD Y UW1 WBD AH0 WBD HH AE1 P IY0 WBD K R IH1 S M AH0 S WBD SIL_LONG
Phoneme tokens: 22, SIL tokens: 2
Sentence type: exclamation | phonemes: T AA1 M WBD SIL_SHORT W AY1 SH IH0 Z WBD Y UW1 WBD AH0 WBD HH AE1 P IY0 WBD K R IH1 S M AH0 S WBD SIL_LONG
Audio samples: 101614, bytes: 203228 (legacy canvas: 524288)
Post amplifier gain: 75.71
Audio stats: output | samples=101614, duration=4.608s, peak=24000 (-2.70 dBFS), peak-to-peak=1.465, rms=3904.5 (-18.48 dBFS), crest=15.8 dB, full-scale=0.000%, hot>=30000=0.000%, low<16=17.692%
TOM: Synthesized 16-bit PCM audio written safely to 'xmas.wav'.
Playing WAVE 'xmas.wav' : Signed 16 bit Little Endian, Rate 22050 Hz, Mono
```

The debug output is meant to help diagnose:

- text normalization
- pronunciation source
- syllable planning
- prosody values
- pause behaviour
- audio level and stats

It is not a perceptual quality metric. A sentence can have a reasonable prosody plan and still sound imperfect because the acoustic model and G2P rules are simplified.

---

## Status & Known Limitations

TOM is not a full linguistic speech synthesis system.

## Status

| Area | Current state |
|---|---|
| Source-filter audio model | Working |
| Rosenberg-style glottal source | Working |
| Six biquad formant resonators | Working |
| Noise source for fricatives/plosives | Working |
| Dictionary-based pronunciation | Working |
| Text normalization | Basic |
| Rule-based G2P fallback | Working, but limited |
| Prosody and intonation | Rule-based and simplified |
| WAV output | 16-bit signed PCM |
| Debug diagnostics | Available with `-debug` |


Known limitations include:

- The G2P fallback is rule-based and not context-sensitive.
- Unknown words may still be mispronounced.
- Homographs and context-dependent pronunciations are not fully handled.
- The dictionary is finite and requires manual expansion.
- Text normalization covers common cases but is not a full text front end.
- Stress is supplied by dictionary entries or simple G2P rules, not a full stress parser.
- Syllabification is rule-based and approximate.
- Phrase structure is lightweight, not a full prosodic phrasing model.
- Word focus and emphasis are not modeled.
- Prosody is heuristic and may sound mechanical on complex sentences.
- The acoustic model is simplified and not intended to match natural speech closely.
- Long or complex sentences may still sound less natural than short ones.

The limitations become apparent when you try speaking longer phrases like the pangram “The quick brown fox jumps over the lazy dog”  as shown below. A pangram is a sentence that uses every letter in the alphabet at least once.

```
./tom "THE QUICK, BROWN FOX, JUMPS! OVER THE LAZY DOG." -speed 96 -pitch 96  -wav pangram.wav && aplay pangram.wav
```

Some Christmas test phrases are shown below.
```
./tom "Friday. 25th December. Christmas Day."  -speed 112 -pitch 96 -wav xmas.wav && aplay xmas.wav
```
and

```
./tom  "Tom, wishes you a happy Christmas!" -debug  -speed 96  -pitch 96 -wav xmas.wav && aplay xmas.wav
```
The debug console output for the phrase "Tom, wishes you a happy Christmas!" is shown below.
```
Input: Tom, wishes you a happy Christmas!
Speed: 96, Pitch: 96
[G2P] TOM
[G2P] WISHES
[LEXICON] YOU
[LEXICON] A
[LEXICON] HAPPY
[LEXICON] CHRISTMAS
Sentence: Tom, wishes you a happy Christmas!
Normalized sentence: TOM, WISHES YOU A HAPPY CHRISTMAS!
Word-by-word phonetic output:
[Tom,] T AA1 M WBD SIL_SHORT
[wishes] W AY1 SH IH0 Z WBD
[you] Y UW1 WBD
[a] AH0 WBD
[happy] HH AE1 P IY0 WBD
[Christmas!] K R IH1 S M AH0 S WBD SIL_LONG
Prosody plan: 9 syllables
  [0] nucleus=AA stress=1 phrase_start phrase_end dur=1.49379 amp=1.1424 pitch_off=15 phones: T(onset) AA(nucleus) M(coda)
  [1] nucleus=AY stress=1 phrase_start dur=1.479 amp=1.1424 pitch_off=13.75 phones: W(onset) AY(nucleus)
  [2] nucleus=IH stress=0 dur=0.82 amp=0.9 pitch_off=3.5 phones: SH(onset) IH(nucleus) Z(coda)
  [3] nucleus=UW stress=1 dur=1.45 amp=1.12 pitch_off=9.25 phones: Y(onset) UW(nucleus)
  [4] nucleus=AH stress=0 dur=0.82 amp=0.9 pitch_off=1 phones: AH(nucleus)
  [5] nucleus=AE stress=1 dur=1.45 amp=1.12 pitch_off=6.75 phones: HH(onset) AE(nucleus)
  [6] nucleus=IY stress=0 dur=0.82 amp=0.9 pitch_off=-1.5 phones: P(onset) IY(nucleus)
  [7] nucleus=IH stress=1 dur=1.45 amp=1.12 pitch_off=4.25 phones: K(onset) R(onset) IH(nucleus) S(coda)
  [8] nucleus=AH stress=0 phrase_end final dur=0.8282 amp=0.9 pitch_off=-11 phones: M(onset) AH(nucleus) S(coda)
Phonetic output (raw): T AA1 M WBD SIL_SHORT W AY1 SH IH0 Z WBD Y UW1 WBD AH0 WBD HH AE1 P IY0 WBD K R IH1 S M AH0 S WBD SIL_LONG
Final phoneme stream: T AA1 M WBD SIL_SHORT W AY1 SH IH0 Z WBD Y UW1 WBD AH0 WBD HH AE1 P IY0 WBD K R IH1 S M AH0 S WBD SIL_LONG
Phoneme tokens: 22, SIL tokens: 2
Sentence type: exclamation | phonemes: T AA1 M WBD SIL_SHORT W AY1 SH IH0 Z WBD Y UW1 WBD AH0 WBD HH AE1 P IY0 WBD K R IH1 S M AH0 S WBD SIL_LONG
Audio samples: 101614, bytes: 203228 (legacy canvas: 524288)
Post amplifier gain: 75.71
Audio stats: output | samples=101614, duration=4.608s, peak=24000 (-2.70 dBFS), peak-to-peak=1.465, rms=3904.5 (-18.48 dBFS), crest=15.8 dB, full-scale=0.000%, hot>=30000=0.000%, low<16=17.692%
TOM: Synthesized 16-bit PCM audio written safely to 'xmas.wav'.
Playing WAVE 'xmas.wav' : Signed 16 bit Little Endian, Rate 22050 Hz, Mono
```

---

## Summary

TOM is a compact C++ source-filter speech synthesizer.

Its main strengths are:

- simple architecture
- source-filter audio model
- dictionary-based pronunciation
- basic text normalization
- rule-based prosody
- 16-bit WAV output
- lightweight enough to study and extend

Its main limitations are:

- G2P quality
- dictionary coverage
- prosody naturalness
- full linguistic context handling
- acoustic realism

The new design is:

```text
source → filter → speech
```

rather than the older approach of:

```text
sum of six sine waves
```
---

## License

Distributed under the GPL-3.0-or-later.

## Author

- **Alan Crispin** — [GitHub](https://github.com/crispinprojects)

## Project Status

Under development.

## Acknowledgements

- [Peterson and Barney (1952) formant frequency database](https://www.cs.cmu.edu/Groups/AI/areas/speech/database/pb/0.html)
- [ARPAbet](https://en.wikipedia.org/wiki/ARPABET)
- [The CMU Pronouncing Dictionary](http://www.speech.cs.cmu.edu/cgi-bin/cmudict)
- [Speech Synthesis](https://en.wikipedia.org/wiki/Speech_synthesis)
- [Speech coding](https://en.wikipedia.org/wiki/Speech_coding)
- [Formant Synthesis Models](https://ccrma.stanford.edu/~jos/pasp/Formant_Synthesis_Models.html)
- [espeak](https://espeak.sourceforge.net/) by Jonathan Duddington
- [Klatt Software Speech Synthesizer](https://github.com/rhdunn/klatt) GPL re-implementation by Reece H. Dunn

