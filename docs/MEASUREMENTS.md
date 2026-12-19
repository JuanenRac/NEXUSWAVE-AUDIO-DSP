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
| Residue of the 57 kHz carrier | -70 dB below the RDS level |
| Audio attenuation at 18 kHz | 21 dB |
| Audio attenuation at 19 kHz | 72 dB |
| RDS read back by the analyser, 2.6 s | 29 groups, 0 with errors |
| Full scale at 15 kHz and 400 Hz, 50 microseconds: peak before the limit | 119 % of 75 kHz |
| Same signal: samples limited | 15 % |
| Same signal: pilot level | 9.07 % |

## Limits of these figures

- The separation is that of the arithmetic. An analogue output will be far lower and must be measured.
- The receiver is ideal: it knows the exact sample rate and takes the pilot phase from the whole record.
- The RDS analyser reads only what the generator writes (groups 0A and 2A). Nobody else has decoded this signal yet.
- Spurious products, noise and distortion over the whole band have not been measured, only at chosen frequencies.
- Occupied bandwidth and multiplex power limits of any regulation have not been checked.
