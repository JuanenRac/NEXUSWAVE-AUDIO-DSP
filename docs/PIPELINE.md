# Pipeline

One composite sample is built from one stereo frame, at the composite sample rate. A source at 44.1 or 48 kHz is brought to that rate first (see below).

1. Input. Values that are not finite numbers are taken as silence and counted.
2. Pre-emphasis, 50 or 75 microseconds (ITU-R BS.450), or off for measurements.
3. Limit of each channel to full scale, counted.
4. Low-pass: flat up to 15 kHz, about 70 dB down from 19 kHz, linear phase (`core/lowpass.hpp`).
5. Stereo matrix: M = (L+R)/2 in the base band and S = (L-R)/2 on a suppressed 38 kHz carrier.
6. Limit of the audio part to its share of the deviation, counted. The pilot and the RDS are added after it, so it never distorts them.
7. 19 kHz pilot, and the RDS signal on 57 kHz.

The pilot, the 38 kHz and 57 kHz carriers and the RDS bit clock come from one integer counter (`core/pilot_clock.hpp`), so their relation does not drift.

The 38 kHz carrier crosses zero going up each time the pilot crosses zero. The 57 kHz subcarrier is in quadrature with the third harmonic of the pilot, or in phase with it (IEC 62106 allows both).

## Sample rate conversion

`core/rate_converter.hpp` takes a source at 44.1 or 48 kHz up to the composite rate, before the steps above. A source already at the composite rate is not touched.

- A polyphase low-pass interpolator with linear phase: windowed sinc with a Kaiser window, designed for 96 dB.
- Flat up to 15 kHz. It rolls off above that and is fully attenuated from half the source rate up, where the images of the source start.
- 40 taps at 44.1 kHz and 34 at 48 kHz. 512 sets of them are tabulated between two input samples, and the ones in between are interpolated in a straight line.
- The position of each output sample is counted with integers (input rate over output rate), so ratios such as 640/147 keep their exact value however long it runs.
- Delay: 20 input samples at 44.1 kHz (0.45 ms) and 17 at 48 kHz (0.35 ms).
- The result does not depend on the size of the blocks asked or delivered. A source that runs out leaves the converter where it was.
- Peaks between two input samples can go a little over full scale; the generator counts and limits them as any other.

It converts between the nominal rates. A source whose clock runs apart from the clock of the output needs a buffer and a rate follower in front, which are not written.

## RDS

- Groups 0A (programme name, no alternative frequencies) and 2A (RadioText), in turn when there is a text.
- Programme identification, programme type, traffic flags, music/speech and the stereo bit.
- Check words, differential coding and shaped biphase symbols at 1187.5 bit/s.
- Texts use the whole basic character set of the standard (`core/rds_charset.hpp`), with accented letters and ñ. A character that is not in it is refused, never replaced.

## Not written yet

- Other source rates, such as 32 or 96 kHz, and following a source clock that drifts from the output clock.
- A look-ahead peak limiter or any other dynamic processing. The two limits above are plain clipping and add distortion and out-of-band products.
- Composite output filter and everything analogue.
- The rest of RDS: clock time, alternative frequencies, ECC, traffic announcements from data, the other code tables and enhanced RadioText, more profiles.

No conformity with any standard is claimed: the figures come from a simulation on a PC.
