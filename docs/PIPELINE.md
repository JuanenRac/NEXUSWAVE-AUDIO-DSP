# Pipeline

One composite sample is built from one stereo frame, at the composite sample rate:

1. Input. Values that are not finite numbers are taken as silence and counted.
2. Pre-emphasis, 50 or 75 microseconds (ITU-R BS.450), or off for measurements.
3. Limit of each channel to full scale, counted.
4. Low-pass: flat up to 15 kHz, about 70 dB down from 19 kHz, linear phase (`core/lowpass.hpp`).
5. Stereo matrix: M = (L+R)/2 in the base band and S = (L-R)/2 on a suppressed 38 kHz carrier.
6. Limit of the audio part to its share of the deviation, counted. The pilot and the RDS are added after it, so it never distorts them.
7. 19 kHz pilot, and the RDS signal on 57 kHz.

The pilot, the 38 kHz and 57 kHz carriers and the RDS bit clock come from one integer counter (`core/pilot_clock.hpp`), so their relation does not drift.

The 38 kHz carrier crosses zero going up each time the pilot crosses zero. The 57 kHz subcarrier is in quadrature with the third harmonic of the pilot, or in phase with it (IEC 62106 allows both).

## RDS

- Groups 0A (programme name, no alternative frequencies) and 2A (RadioText), in turn when there is a text.
- Programme identification, programme type, traffic flags, music/speech and the stereo bit.
- Check words, differential coding and shaped biphase symbols at 1187.5 bit/s.
- Text is limited to the part of ASCII that means the same in the basic RDS character set. Anything else is refused.

## Not written yet

- Sample rate conversion: a source must deliver frames at the composite rate.
- A look-ahead peak limiter or any other dynamic processing. The two limits above are plain clipping and add distortion and out-of-band products.
- Composite output filter and everything analogue.
- The rest of RDS: clock time, alternative frequencies, ECC, traffic announcements from data, the extended character set, more profiles.

No conformity with any standard is claimed: the figures come from a simulation on a PC.
