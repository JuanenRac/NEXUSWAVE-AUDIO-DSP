# Changelog

## [Unreleased]

### Added

- First generation prototype: a stereo MPX generator with 50 or 75 microsecond pre-emphasis, a 15 kHz audio low-pass, the 19 kHz pilot and the 38 kHz side band, at a configurable composite rate (192 kHz by default).
- Basic RDS: groups 0A (programme name) and 2A (RadioText), differential coding, shaped biphase symbols and the 57 kHz subcarrier locked to the pilot.
- The whole basic RDS character set (IEC 62106, table E.1) in PS and RadioText, with accented letters and ñ, from UTF-8 text. A refused text says why (`RdsTextError`).
- Sample rate conversion of 44.1 and 48 kHz sources to the composite rate (`RateConvertingSource`): polyphase filter flat up to 15 kHz and designed for 96 dB against images, exact ratios counted with integers, the same result for any block size.
- Tests and measurements of that conversion: response, images, separation, pilot, block boundaries and long runs, in simulation.
- `AudioSource`, the interface through which a later network receiver will feed the generator.
- A test program that renders synthetic tones and an independent Python analyser that measures pilot, separation, levels and reads the RDS back.
- Notes on the pipeline, the signal budget, the interfaces and the simulated measurements (`docs/`).

- Sample rate conversion of 88.2 and 96 kHz sources too, with the same quality tests; their ultrasonic content is removed from 24 kHz up. 32 kHz stays unsupported.
- Notes on where the drift of a source clock is corrected: in the buffer of the receiving node, while this library stays deterministic.

### Changed

- The banner has the same composition as in the sister ecosystem: the emblem on the left, the name, the group and the technologies.
- No RDS is sent until a programme identification is set, and the first group starts at the first sample generated after that. Taking the identification away stops the RDS.
- The name and e-mail of the author are now in the file headers and in an author section of the README in the eight languages.
- The project manifest states its level of evidence (`evidence`: `simulator`, the signal has been measured only in simulation on a PC; nothing has been tried on real hardware) and whether the repository depends on hardware (`hardware_bound`: `false`).
- The shared validator requires `evidence` and `hardware_bound` in the project manifest.
- The workflows use the newer pinned versions of the actions they call.

## [0.0.1]

- Repository skeleton: manifest, documentation in eight languages, shared checks and CI.
- Reusable DSP algorithms, MPX and RDS engines: first minimal structure with its tests.
