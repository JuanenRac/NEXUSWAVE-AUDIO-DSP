# Measurements

Evidence level: **simulation on a PC**. No DAC, no analogue path, no transmitter and no third-party receiver was involved.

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
| RDS read back by the analyser, 2.6 s | 29 groups, 0 with errors |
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

## Limits of these figures

- The converter is measured between nominal rates. The drift between two real clocks is not part of this library: the buffer of the receiving node handles it.

- The separation is that of the arithmetic. An analogue output will be far lower and must be measured.
- The receiver is ideal: it knows the exact sample rate and takes the pilot phase from the whole record.
- The RDS analyser reads only what the generator writes (groups 0A and 2A). Nobody else has decoded this signal yet, and no receiver has shown these characters.
- Spurious products, noise and distortion over the whole band have not been measured, only at chosen frequencies.
- Occupied bandwidth and multiplex power limits of any regulation have not been checked.
