# Pipeline

One composite sample is built from one stereo frame, at the composite sample rate. A source at 44.1, 48, 88.2 or 96 kHz is brought to that rate first (see below).

1. Input. Values that are not finite numbers are taken as silence and counted.
2. Pre-emphasis, 50 or 75 microseconds (ITU-R BS.450), or off for measurements. With the treble limiter on (optional), only as much of it as there is room for.
3. Limit of each channel to full scale, counted.
4. Low-pass: flat up to 15 kHz, about 70 dB down from 19 kHz, linear phase (`core/lowpass.hpp`).
5. Stereo matrix: M = (L+R)/2 in the base band and S = (L-R)/2 on a suppressed 38 kHz carrier.
6. Composite clipper of the audio part (optional, off by default, see below).
7. Peak limiter of the audio part (optional, off by default, see below).
8. Limit of the audio part to its share of the deviation, counted. The pilot and the RDS are added after it, so it never distorts them.
9. Multiplex power limiter of the audio part (optional, off by default, see below).
10. 19 kHz pilot, and the RDS signal on 57 kHz.

The pilot, the 38 kHz and 57 kHz carriers and the RDS bit clock come from one integer counter (`core/pilot_clock.hpp`), so their relation does not drift.

The 38 kHz carrier crosses zero going up each time the pilot crosses zero. The 57 kHz subcarrier is in quadrature with the third harmonic of the pilot, or in phase with it (IEC 62106 allows both).

## Sample rate conversion

`core/rate_converter.hpp` takes a source at 44.1, 48, 88.2 or 96 kHz up to the composite rate, before the steps above. A source already at the composite rate is not touched. No other rate is accepted; 32 kHz is left out on purpose.

- A polyphase low-pass interpolator with linear phase: windowed sinc with a Kaiser window, designed for 96 dB.
- Flat up to 15 kHz. It rolls off above that and is fully attenuated from half the source rate up, where the images of the source start, or from 24 kHz if that is lower: the ultrasonic content of an 88.2 or 96 kHz source would otherwise be raised by the pre-emphasis and clip.
- 40 taps at 44.1 kHz, 34 at 48 kHz, 62 at 88.2 kHz and 66 at 96 kHz. 512 sets of them are tabulated between two input samples, and the ones in between are interpolated in a straight line.
- The position of each output sample is counted with integers (input rate over output rate), so ratios such as 640/147 keep their exact value however long it runs.
- Delay: 20 input samples at 44.1 kHz (0.45 ms), 17 at 48 kHz (0.35 ms), 31 at 88.2 kHz (0.35 ms) and 33 at 96 kHz (0.34 ms).
- The result does not depend on the size of the blocks asked or delivered. A source that runs out leaves the converter where it was.
- Peaks between two input samples can go a little over full scale; the generator counts and limits them as any other.

## Peak limiter

`core/peak_limiter.hpp`, set in `MpxConfig::limiter` and, for the programs of the project, in `config/mpx.conf` (`limiter`, `limiter_ceiling`, `limiter_attack_ms`, `limiter_release_ms`; the ranges are in that file). It is off by default: the audio part is then only clipped to its share, as before.

- It acts on the audio part of the composite (sum, 38 kHz side band) and on nothing else. The pilot and the RDS are added after it and never get a gain, so they keep their level and their frequency.
- Look-ahead: the smallest gain needed in the last attack time (1 ms by default, 192 samples at 192 kHz), averaged over the same time, so the gain comes down in a ramp and is already at its value when the peak arrives. A one-pole release (50 ms by default) lets it come back. Every sample is multiplied by a gain at most equal to the one it needs, so the ceiling holds by construction; the clip of step 8 stays behind it as a safety net and a counter (`limiter_clipped`) says if it was ever needed.
- The ceiling is a fraction of the share left to the audio (1 by default: the composite never passes 75 kHz). Under it the gain is exactly 1 and the signal is the same one, bit for bit, delayed.
- Delay: the attack time. The whole composite, with the pilot and the RDS, is delayed by it, so the 38 kHz carrier, the pilot and the RDS keep their phase relation. `audio_delay()` includes it.
- Counters: `limiter_reduced` (samples with a gain below 1), `limiter_lowest_gain`, `limiter_clipped`.
- The shorter the attack, the faster the gain moves and the more products it adds on the audio; the longer, the more delay.

## Treble limiter

`core/hf_limiter.hpp` (`hf_limiter`, `hf_limiter_attack_ms`, `hf_limiter_release_ms`). The pre-emphasis raises the treble by up to 17 dB, so a signal within full scale can pass it afterwards. With this stage on, the output is the input plus a share of what the pre-emphasis added: the share comes down ahead of a peak, is the same for both channels and comes back with the release. Nothing is taken from what the pre-emphasis does not raise, so a treble peak does not move the bass. Input over full scale is clipped first. The 15 kHz filter behind it can still overshoot a little: the peak limiter is for that. Only the audio is delayed, by the attack time.

## Composite clipper

`core/composite_clipper.hpp` (`composite_clipper`, `clipper_drive_db`). The audio part is pushed by the drive into a clipper at its share of the deviation. What the clipper takes away goes through a low-pass at 53 kHz with a gap from 17 to 21 kHz before it is taken from the signal, so it does not fall on the pilot nor on the RDS; the pass is made twice, because the filter brings part of the peaks back. What is left over the ceiling is for the peak limiter: with the peak limiter off it is plain clipping (step 8) and reaches the pilot band. It distorts on purpose, to have more level for the same deviation; it has not been listened to. The composite is delayed by the two filters.

## Multiplex power

`core/mpx_power.hpp`. The meter gives the power of the composite over the last 60 s in dBr as ITU-R BS.412 defines it (0 dBr is a sine of 19 kHz of deviation), in steps of 100 ms: `MpxGenerator::power()`. The limiter (`power_limit`, `power_limit_dbr`) works one block of 100 ms ahead and turns down the audio part only: a gain that follows a slow reading of the audio power, and a harder one for a block that would take the last 60 s over the limit. The pilot and the RDS keep their level. The composite comes out 100 ms later.

## Clocks that drift

The converter works between the nominal rates, and so does the rest of this library: the same input gives the same output. A source whose clock runs apart from the clock of the output is corrected in front of it, in the buffer of the node that receives the audio (NEXUSWAVE-NODE-IP-MPX), not here. That buffer hands out audio at the nominal rate of the source, paced by the clock of the output.

## RDS

- No RDS is sent until a programme identification (PI) is set: there is no default and 0 means not set. The first group starts at the first sample generated after that; with the shaped symbols it reaches its level about four bit periods (3.4 ms) later. `rds().clear()` stops it at the next bit period. The share of the RDS in the deviation stays reserved meanwhile.

- One engine (`core/rds_scheduler.hpp`) keeps the settings of the station and says which group goes next: 0A, 2A, 0A, 14A in turn; without other networks the slot of 14A carries RadioText too, and a slot with nothing to say becomes 0A. NEXUSWAVE-NODE-RDS uses a locked copy of it.
- Group 0A: programme name (static or scrolling), alternative frequencies (method A, up to 25 between 87.6 and 107.9 MHz), traffic flags, music/speech and the decoder identification. A mono composite never announces the stereo bit.
- Group 2A: RadioText, with the A/B flag flipped when the text changes.
- Group 4A: date, time and local offset when a minute begins, only if the caller gives the time.
- Groups 14A and 14B: other networks, with an urgent 14B when their traffic announcement changes.
- Check words, differential coding and shaped biphase symbols at 1187.5 bit/s.
- Texts use the whole basic character set of the standard (`core/rds_charset.hpp`), with accented letters and ñ. A character that is not in it is refused, never replaced.

## Not written yet

- Other source rates, such as 176.4 kHz.
- Compression inside the composite chain: the AGC and the multiband compressor are a separate stage in front of it ([PROCESSOR.md](PROCESSOR.md)). Without the peak limiter on, the two limits above are plain clipping and add distortion and out-of-band products.
- Composite output filter and everything analogue.
- The rest of RDS: ECC, traffic announcements from data, the other code tables and enhanced RadioText, more profiles.

No conformity with any standard is claimed: the figures come from a simulation on a PC.
