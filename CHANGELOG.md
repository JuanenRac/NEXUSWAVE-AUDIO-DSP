# Changelog

## [Unreleased]

### Added

- First generation prototype: a stereo MPX generator with 50 or 75 microsecond pre-emphasis, a 15 kHz audio low-pass, the 19 kHz pilot and the 38 kHz side band, at a configurable composite rate (192 kHz by default).
- Basic RDS: groups 0A (programme name) and 2A (RadioText), differential coding, shaped biphase symbols and the 57 kHz subcarrier locked to the pilot.
- `AudioSource`, the interface through which a later network receiver will feed the generator.
- A test program that renders synthetic tones and an independent Python analyser that measures pilot, separation, levels and reads the RDS back.
- Notes on the pipeline, the signal budget, the interfaces and the simulated measurements (`docs/`).

### Changed

- The project manifest states its level of evidence (`evidence`: `simulator`, the signal has been measured only in simulation on a PC; nothing has been tried on real hardware) and whether the repository depends on hardware (`hardware_bound`: `false`).
- The shared validator requires `evidence` and `hardware_bound` in the project manifest.
- The workflows use the newer pinned versions of the actions they call.

## [0.0.1]

- Repository skeleton: manifest, documentation in eight languages, shared checks and CI.
- Reusable DSP algorithms, MPX and RDS engines: first minimal structure with its tests.
