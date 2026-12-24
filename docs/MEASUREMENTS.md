# Measurements

Evidence level: **simulation on a PC**. No DAC, no analogue path, no transmitter and no radio receiver was involved.

Method: `tests/render_mpx.cpp` writes the composite of synthetic tones; `reference/mpx_analyzer.py`, written apart from the generator, measures it. `tests/test_measurements.py` runs both and prints each figure as `MEASURED ...`. Settings: 192000 Hz, pilot 9 %, RDS 2 kHz.

| Quantity | Result |
|---|---|
| Pilot level | 9.000 % of 75 kHz |
| Pilot frequency error | below 0.01 Hz |
| Stereo separation, digital composite, 400 Hz to 15 kHz | more than 100 dB |
| Separation with RDS and RadioText on air, 1 kHz | 109 dB |
| RDS peak deviation | 2.00 kHz |
| Residue of the 57 kHz carrier | -79 dB below the RDS level |
| Audio attenuation at 18 kHz | 21 dB |
| Audio attenuation at 19 kHz | 72 dB |
| RDS read back by the analyser, 4.6 s | 52 groups, 0 with errors |
| Settings text given as the order `rds.apply`, modulated and read back: PI, PTY, TP, TA, music/speech, decoder identification, name, RadioText, frequencies, clock time and another network | the same as the text |
| Characters of the RDS table sent in PS or RadioText and read back | 222 of 222 |
| Full scale at 15 kHz and 400 Hz, 50 microseconds: peak before the limit | 119 % of 75 kHz |
| Same signal: samples limited | 15 % |
| Same signal: pilot level | 9.07 % |

## Sample rate conversion, 44.1, 48, 88.2 and 96 kHz to 192 kHz

The converter alone (`render_mpx --converted`), tones at half of full scale:

| Quantity | 44.1 kHz | 48 kHz | 88.2 kHz | 96 kHz |
|---|---|---|---|---|
| Largest departure from flat, 40 Hz to 15 kHz | below 0.001 dB | below 0.001 dB | below 0.001 dB | below 0.001 dB |
| Strongest image of a 1 kHz and a 15 kHz tone | -109 dB | -103 dB | -114 dB | -113 dB |
| Everything but the tone, whole band, 15 kHz | -110 dB | -102 dB | -112 dB | -114 dB |
| Strongest leak of a 25, 30 or 40 kHz tone | not applicable | not applicable | -101 dB | -99 dB |

The composite made from a converted source:

| Quantity | 44.1 kHz | 48 kHz | 88.2 kHz | 96 kHz |
|---|---|---|---|---|
| Stereo separation, 400 Hz to 15 kHz | more than 108 dB | more than 108 dB | more than 108 dB | more than 108 dB |
| Level against a source at 192 kHz, 1 and 15 kHz | within 0.001 dB | within 0.001 dB | within 0.001 dB | within 0.001 dB |
| Everything but the tone, mono 15 kHz | -125 dB | -152 dB | -121 dB | -152 dB |
| Change of the pilot level with tones of 18 to 22 kHz at half scale | 0.003 % of 75 kHz | 0.007 % of 75 kHz | 0.007 % of 75 kHz | 0.003 % of 75 kHz |

The C++ test (`tests/test_rate.cpp`) compares the converted sine with the ideal one, sample by sample, from 100 Hz to 15 kHz at 192000, 228000, 128001 and 768000 Hz: the largest difference is below -93 dB of the tone for all four source rates. After 60 s it is below -100 dB at 1 kHz (44.1 and 88.2 kHz), and the number of input frames taken is exactly 60 times the input rate. Blocks of 1 to 20000 frames give the same bits.

## Peak limiter

Synthetic signals through `render_mpx --limiter on` (`LimiterTest` and `ConfigFileTest` in `tests/test_measurements.py`; the C++ checks are in `tests/test_limiter.cpp`). Each figure is printed as a `MEASURED limiter_...` line when the tests run. Results of the full-scale signal below: peak before the limiter 119 % of 75 kHz, lowest gain 0.79, pilot 8.999 %, 28 RDS groups read back with 0 errors, strongest product of the steady tone -112 dB, separation of a half-scale tone 112 dB (left) and 117 dB (right). They are checked against these limits:

| Quantity | Limit checked |
|---|---|
| Full scale at 15 kHz and 400 Hz in opposite phase, 50 microseconds: highest composite value | not over 75 kHz of deviation, with no sample clipped by the limiter or by the clip behind it |
| Same signal: pilot level | 9 % within 0.002 |
| Same signal: RDS read back by the analyser, 2.6 s | 24 groups or more, 0 with errors |
| Audio below the ceiling: composite | the same samples as with the limiter off, delayed by the attack time (192 samples) |
| Stereo separation of a half-scale tone with the limiter on, 1 kHz | more than 60 dB |
| Steady full-scale 15 kHz tone: strongest product on 19, 30, 38, 45 and 57 kHz | below -60 dB of the tone |

The C++ tests also check that the ceiling holds for noise and bursts at 128000, 192000, 228000 and 768000 Hz, with ceilings of 0.5, 0.8 and 1 and attack times of 0.2, 1 and 5 ms; that the pilot and the RDS are the same samples with or without loud audio; and that the gain comes back after a loud passage.

## Treble limiter, composite clipper, multiplex power and true peak

Made-up tones through the generator and the processor (`ModulationTest` in `tests/test_measurements.py`, `tests/test_modulation.cpp`), 50 microseconds of pre-emphasis. The comparison is with this library with the stage off; no other program has been run on the same signals.

| Quantity | Stage off | Stage on |
|---|---|---|
| Full scale 15 kHz and 400 Hz in opposite phase: channel samples clipped | 48 % | 0 |
| 400 Hz (0.55) and 10 kHz (0.45) on both channels: strongest product at 8.4 to 11.6 kHz, under the 10 kHz tone | -27 dB | -119 dB (-39 dB with an attack of 1 ms) |
| 997 Hz and 4513 Hz with 3 dB of clipper drive, both with the peak and treble limiters: RMS of the composite | reference | +1.57 dB, at the same peak of 75 kHz |
| Same, clipper on: pilot level, RDS groups with errors | | 9.000 %, 0 of 29 |
| Loud 997 Hz tone, multiplex power | +9.99 dBr | -0.04 dBr (limit 0, 20 s on air) |
| Sine at a quarter of 48 kHz through the processor, ceiling -1 dB: peak between samples | -0.00 dB | -1.00 dB |
| Loud noise under 15 kHz, same | +0.38 dB | -0.97 dB |

The treble limiter pays for the clipping it avoids with brightness: in the two-tone case, where the input already is at full scale, the 10 kHz tone keeps none of its pre-emphasis. The multiplex power limiter was also driven on its own for minutes with steady, stepped and silent passages: no window of 60 s, in steps of 100 ms, went over the limit. The reference for the peaks between samples is a 128 sample sinc at 64 points per sample written in the test.

## The RDS read by another decoder

Once, by hand and not in the tests: 12 s of composite with audio, made from `tests/vectors/station.rds` as the order `rds.apply`, were decoded by redsea 1.3.1 (an external decoder, used as it is and not part of this project). It read PI, PTY, TP, TA, music/speech, the decoder identification, the programme name, the accented RadioText, the alternative frequencies, the clock time with its offset and the other network (name, frequencies, mapped frequency, PTY and TA) as the text says.

Once more, the same way, for the station groups: 30 s of composite with audio made from `tests/vectors/station_extras.rds`, decoded by redsea 1.3.1. It read the country (from PI and the extended country code `E2`: Spain), the language (`0A`: Spanish), the programme type name, the long name with its accented letters, the RadioText Plus announcement and both tags (item title and item artist, with the text they point at).

## Limits of these figures

- The peak limiter is measured on a few synthetic signals. Its effect on how music sounds, and the products it adds on programme material, have not been measured or listened to.
- The converter is measured between nominal rates. The drift between two real clocks is not part of this library: the buffer of the receiving node handles it.

- The separation is that of the arithmetic. An analogue output will be far lower and must be measured.
- The receiver is ideal: it knows the exact sample rate and takes the pilot phase from the whole record.
- The RDS analyser reads only what the generator writes (groups 0A, 1A, 2A, 3A, 4A, 10A, 11A, 14A, 14B and 15A) and was written in this project; see above for the one comparison with another decoder. No receiver has shown these characters.
- Spurious products, noise and distortion over the whole band have not been measured, only at chosen frequencies.
- The multiplex power follows the definition of ITU-R BS.412 as arithmetic; no certified meter has read it. Occupied bandwidth has not been checked.
- The composite clipper and the treble limiter have not been listened to, and their cost on a node chip has not been measured.
