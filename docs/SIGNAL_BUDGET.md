# Signal budget

An output of 1.0 stands for 75 kHz of peak deviation.

| Component | Default | Accepted range | Source of the range |
|---|---|---|---|
| Pilot, 19 kHz | 0.09 | 0.08 to 0.10 | ITU-R BS.450 |
| RDS on 57 kHz, peak | 2/75 (2 kHz) | 1/75 to 7.5/75 | IEC 62106 (2 kHz is the recommended value) |
| Audio (M and S together) | what is left: 0.8833 | follows from the two above | |

Without stereo there is no pilot; with RDS turned off its share goes to the audio. With RDS turned on but no programme identification yet, nothing is sent on 57 kHz and the share stays reserved, so the audio level does not jump.

The composite sample rate is 192000 Hz by default; 128000 to 768000 Hz are accepted. This default, the 9 % pilot and the 50 microseconds of pre-emphasis are working values of the prototype, not a product decision.

The RDS signal is scaled to the highest peak that any sequence of bits can produce, so it never goes over its share.

The audio that reaches full scale after the pre-emphasis is clipped, and the filter after it can overshoot. A loud high tone with pre-emphasis is limited heavily: see `MEASUREMENTS.md`. The treble limiter (`PIPELINE.md`, off by default) takes away pre-emphasis instead, and the peak limiter lowers the gain of the audio part ahead of the peak; the pilot and the RDS keep their share either way.
