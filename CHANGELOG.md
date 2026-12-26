# Changelog

## [Unreleased]

## [0.0.6] - Less processor time for the filters and safer inputs

- Project manifest: maturity `functional`, shown by the README files and the banner. Tried with automated tests and simulation, not on real hardware.
- Less processor time for the composite: the two audio low-pass filters, and the two stages of the composite clipper, work out their sums side by side. The output is the same, bit for bit (checked on a PC, with every stage on: about 13 % less per sample at 192 kHz, 9 % at 128 kHz and no change at 228 kHz; no change with the optional stages off; not measured on a board).
- Shared project tool: `ctest` runs with `--no-tests=error`, and the changelog is no longer merged with `merge=union`.
- Less processor time for the audio low-pass filter and for the composite clipper: each now reads its history in one piece. The output is the same, bit for bit (checked on a PC).
- `rds_live` sleeps until the next group is due or something arrives, instead of waking every 2 ms, and after a computer has slept it goes on at its pace instead of sending the missed groups at once.
- The TCP inputs refuse a socket that `select()` cannot watch (a program that holds very many files), which would have written outside its set.
- More host tests: the two filters against the plain sum of their taps, and the TCP inputs with no socket number left.

## [0.0.5] - Traffic messages and emergency warnings of RDS

- RDS: an emergency alarm or test (EWS) now ends by itself, after 30 minutes from the factory; `ews_max_min` changes the limit (1 to 1440) or removes it (`0`). Checked with host tests only; no receiver has been tried.
- RDS: traffic message channel (TMC, ALERT-C): group 3A announces the service and groups 8A carry single and multiple group messages and the provider name. New keys `tmc*` of the settings text, off by default; own implementation from the public standards, without location table or event list; full profile only. No receiver has decoded it.
- RDS: emergency warnings (EWS): warning channel identification in group 1A variant 7, warnings in group 9A and programme types 31 (alarm) and 30 (test). New keys `ews*`, off by default; a restart never restores an alarm. No receiver has decoded it.
- RDS: `rds_block_b` moved to `core/rds_group.hpp`; new `core/rds_tmc.hpp` and `core/rds_ews.hpp`, which a locked copy of the engine needs too. An older engine refuses a settings text with the new keys. Contract in `docs/TMC_EWS.md`.

## [0.0.4] - UECP, now playing and scheduled RDS

- The UECP and "now playing" inputs (ports 5401 and 5402) take connections only from private, link-local or loopback addresses. Giving an allowed address stays optional: empty means any host of the local network.
- README (eight languages): the UECP, now playing and timetable inputs, the free groups and the number of automated tests.
- RDS: inputs that change what is on air, all off by default and switched by keys of the settings text: UECP over TCP (`uecp`, own implementation of a part of EBU SPB 490), "now playing" lines over TCP or from a file (`now_playing`, with optional RadioText Plus) and a timetable of programmes (`schedule`, `slot.*`). New `core/rds_live.hpp`, `rds_uecp.hpp`, `rds_now_playing.hpp` and `rds_sockets.hpp`; host program `rds_live` on Linux; `docs/LIVE.md`.
- RDS: free format groups (`free_group`) and open data applications announced by group 3A (`oda`). Settings without the new keys send the same groups as before; an older engine refuses a text that has them. NEXUSWAVE-STUDIO does not edit them yet. Tried with host tests on a PC only.
- README (eight languages): the sections on what the repository does today and the number of automated tests are up to date.
- CI: a push starts the workflows only on `main`, so a pull request is no longer checked twice.
- RDS: a list of programme service names, each with the number of times it is sent (`ps_mode=frames` and `ps_frame=REPEAT:TEXT`, at most 40). Used for names that change word by word, in pages or by turns; an older engine refuses a text that has them.
- RDS: `rt_ab=keep` changes the RadioText without flipping its A/B flag.

## [0.0.3] - One RDS engine, audio processor and new FM stages

- RDS of a station (`core/rds_config.hpp`, `rds_encoder.hpp`, `rds_scheduler.hpp`): programme type name (group 10A), extended country code and language (1A), long programme name (15A), RadioText Plus with title and artist (3A and 11A) and a sequence of groups chosen by the station. New keys of the settings text: `ptyn`, `ecc`, `lic`, `long_ps`, `rtplus_title`, `rtplus_artist`, `sequence`. Settings without them send the same groups as before. NEXUSWAVE-STUDIO does not edit these keys yet, and an engine older than this one refuses a text that has them.
- Treble limiter that knows the pre-emphasis (`core/hf_limiter.hpp`, `hf_limiter`): a channel that would pass full scale after it gets less pre-emphasis for that moment instead of being clipped. Off by default.
- Composite clipper (`core/composite_clipper.hpp`, `composite_clipper`, `clipper_drive_db`): more level for the same deviation; what it takes away is filtered so that it stays off the 19 kHz pilot and the RDS. Off by default; to be used with the peak limiter.
- Multiplex power of ITU-R BS.412 (`core/mpx_power.hpp`): `MpxGenerator::power()` reads the last 60 s in dBr, and an optional limiter (`power_limit`, `power_limit_dbr`) turns down the audio part so that no 60 s goes over the limit; it delays the composite by 100 ms. Off by default.
- True peak in the audio processor (`true_peak`, `core/true_peak.hpp`): the limiter holds the peaks between samples too. Off by default; a node with an older copy of the library refuses a profile that names it.
- `render_mpx` takes `--set KEY VALUE` and `--add HZ AMPLITUDE`. Host and measurement tests of the four stages (`tests/test_modulation.cpp`, `ModulationTest`), figures in `docs/MEASUREMENTS.md`. Simulation on a PC only; nothing has been listened to or run on a chip.
- RadioText also takes the slot of the enhanced other networks when there is no other network to announce, so it goes in one group of every two and 64 characters take about 2.8 s instead of 5.6 s. With other networks it stays one of every four.
- `MpxGenerator::clear_utc_time` takes the time away: no more clock time groups until it is given again, and then the next one waits for a new minute.
- One RDS engine for the project: the settings, validation, group builders and scheduler of NEXUSWAVE-NODE-RDS now live here (`core/rds_config.hpp`, `rds_group.hpp`, `rds_encoder.hpp`, `rds_scheduler.hpp`, `rds_order.hpp`) and feed the modulator, which adds groups 14A and 14B, scrolling name and the order `rds.apply`. The old encoder of groups 0A, 2A and 4A (`core/rds_groups.hpp`) is gone: `MpxGenerator::rds()` takes an `RdsConfig` with `set_config`, and `set_utc_time` replaces `set_clock_time`. RadioText now goes in one group of every four, not one of two.
- Test of the whole chain (`tests/test_rds_chain.py`): the settings text, as the order `rds.apply`, is modulated and read back from the composite by the Python analyser, which now reads group 14 and the offset C' of version B groups. `render_mpx` takes `--settings`, `--then`, `--utc` and `--clock-offset` (in place of `--ct`). Simulation on a PC only.
- Fixed in the engine: a programme name changed and changed back before its cycle began could still go on air; turning the clock time off and on again could send it in the middle of a minute.
- CodeQL workflow: newer pinned version of the CodeQL action.
- The project manifest and the texts of the README files (eight languages) describe what the repository does today in place of calling it a skeleton.
- README (eight languages): the quick facts give the number of automated tests. The list of repositories includes NEXUSWAVE-IOS.
- README (eight languages): describe the broadcast audio processor, which is software tried with made-up signals only.
- Audio processor in software (`core/audio_processor.hpp`): input gain, gated AGC, three-band compressor (Linkwitz-Riley crossover, linked in stereo), output gain and a look-ahead peak limiter that no sample passes, with meters and their JSON text. Named profiles as strict text (`core/processor_profile.hpp`, with `safe`, `speech` and `music`) and as files (`core/profile_file.hpp`). By default only the limiter is on. Host tests with made-up signals (`tests/test_processor.cpp`), notes in `docs/PROCESSOR.md`. Checked in simulation on a PC only.
- The gain computation of the peak limiter moved to `core/gain_window.hpp`, shared with the processor; the limiter behaves as before.
- Documentation of installation, configuration and tests (`docs/`), with a test that the documented settings are the ones of `config/mpx.conf`.

- RDS alternative frequencies (method A, up to 25) in the 0A groups and clock time in a 4A group (`core/rds_groups.hpp`, `RdsEncoder::set_alternative_frequencies` and `set_clock_time`). None is sent unless given. The Python analyser reads both back and `render_mpx` takes `--af` and `--ct`. Checked in simulation on a PC only.
- Screenshots in the eight READMEs, taken from the running software (`docs/screenshots/`); the captions say where the data comes from. The `Screenshots` workflow of NEXUSWAVE-DOCS takes them again.

## [0.0.2] - First release

- The repository structure figure lists the folders the repository has now.
### Added

- READMEs regenerated from the shared source: the description now also mentions the model of the audio chain status that a node publishes.
- Status of the audio chain that a node would publish (`core/chain_status.hpp`): a model with the fields of the chain status of the server contract (level in dBFS, clock drift in ppm, RTP received, lost and reordered, peak limiter enabled and active, RDS programme identification and name), a check that refuses what the contract would refuse (a limiter that is active without being enabled, a name longer than eight characters, a level above full scale) and its JSON text, written without the locale. Checked on a PC against a copy of the server schema kept in `tests/contract` with its digest (`tests/test_chain_status.cpp`, `tests/test_chain_contract.py`). No message is sent yet: the model is not connected to MQTT.
- Look-ahead peak limiter of the audio part of the composite (`core/peak_limiter.hpp`, `MpxConfig::limiter`): the gain comes down ahead of a peak and back with a release, so the audio never passes its ceiling (by default the 75 kHz of deviation) without clipping it. The pilot and the RDS are not touched and keep their level; the whole composite is delayed by the attack time so they stay aligned. Off by default; below the ceiling the signal is the same, bit for bit, delayed.
- `config/mpx.conf`: the limiter settings (`limiter`, `limiter_ceiling`, `limiter_attack_ms`, `limiter_release_ms`) live in the project configuration file, with their ranges, and `render_mpx` reads it with `--config` (and takes the same settings as options). An out-of-range value is refused.
- Counters of the limiter (`limiter_reduced`, `limiter_lowest_gain`, `limiter_clipped`) in `MpxCounters` and in the output of `render_mpx`.
- Tests of the limiter: ceiling at several rates, ceilings and attack times, noise and bursts, gain that comes back, a signal below the ceiling identical to the unlimited one delayed, pilot and RDS identical with loud audio (`tests/test_limiter.cpp`), and measurements on synthetic signals of the pilot, the stereo separation, the RDS read back and the products of the limiter (`LimiterTest`, `ConfigFileTest`).
- More edge-case host tests: the inclusive limits of the limiter settings and not-a-number values, the delay for several attack times and rates, silence, negative peaks, a single spike, the ceiling given as a share, the side signal while the gain is down and a fresh start after a new configuration; the UTF-8 reader at the edges of each length and with invalid sequences, text length limits and a refused text leaving the codes alone; the Kaiser window and filter order; the pilot clock at other rates; and the level measures on empty, negative and constant input.
- Limit and failure tests of the audio chain status (`tests/test_chain_status_limits.cpp`): the exact edges of the node name, the level, the clock drift and the four counters, values that are not numbers or are infinite, negative zero and rounding to two decimals, the edges of the printable range in the name and the characters around the hexadecimal digits in the programme identification, quotes and backslashes in the name, zero bytes and line ends inside a text, a refused status leaving the text alone, the shape of the text with no line end, and every level conversion being accepted by the status.
- Notes on the limiter in `docs/` (pipeline, interfaces, measurements, signal budget).
- READMEs in sync with the project description: sources at 44.1, 48, 88.2 and 96 kHz or the composite rate, RDS sent only with a programme identification, and the optional peak limiter that is off by default.

- First generation prototype: a stereo MPX generator with 50 or 75 microsecond pre-emphasis, a 15 kHz audio low-pass, the 19 kHz pilot and the 38 kHz side band, at a configurable composite rate (192 kHz by default).
- Basic RDS: groups 0A (programme name) and 2A (RadioText), differential coding, shaped biphase symbols and the 57 kHz subcarrier locked to the pilot.
- The whole basic RDS character set (IEC 62106, table E.1) in PS and RadioText, with accented letters and Ã±, from UTF-8 text. A refused text says why (`RdsTextError`).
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
