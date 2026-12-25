# Interfaces

For the programs that use the engines, among them the future IP-to-MPX node. The library is header-only C++17 in `core/`, namespace `nexuswave::dsp`, with no platform dependency.

## Audio in

Implement `AudioSource` (`core/audio_source.hpp`):

- `sample_rate()` must be the rate of the generator. For 44.1, 48, 88.2 and 96 kHz, wrap the source (below).
- `read(frames, count)` returns how many stereo frames it wrote, full scale -1 to 1, and must not block.
- Decoding, jitter buffer, source supervision and redundancy stay inside the source.

`RateConvertingSource converted(source, rate_of_the_generator)` (`core/rate_converter.hpp`) is an `AudioSource` that converts a 44.1, 48, 88.2 or 96 kHz source. It follows the nominal rates only: a source with its own clock needs a buffer in front that absorbs the drift.

- Keep the object for as long as the stream lasts: it holds the state that joins one block to the next.
- `valid()` is false, and `sample_rate()` 0, for a pair of rates that is not supported.
- It asks the source only for the frames it needs, in small pieces. If the source changes its rate, it reads nothing more.
- `delay()` is the delay it adds, in output samples; `invalid_input()` counts the samples that were not finite numbers.
- Building it allocates memory; `read` does not. It is not thread safe.

`RateConverter` is the same filter on blocks of frames, for programs that do not use `AudioSource`.

`MpxGenerator::render(source, composite, count)` fills the missing frames with silence and counts them, so the pilot and the RDS stay on air when the audio stops. It returns false if the rates differ.

## Audio processor

`AudioProcessor` (`core/audio_processor.hpp`) takes and gives `StereoFrame` blocks and can stand between a source and the generator. Settings, profiles and meters are in [PROCESSOR.md](PROCESSOR.md).

## Composite out

32-bit floats from -1 to 1, one per sample, where 1.0 is 75 kHz of deviation. Driving a converter, its level and its filter are the job of the node.

## Settings and data

- `MpxGenerator::configure(MpxConfig)` refuses an invalid configuration and keeps the previous one. It restarts the signal.
- `MpxGenerator::rds()` gives the RDS engine (`RdsScheduler`, `core/rds_scheduler.hpp`). `set_config(RdsConfig)` takes all the settings of the station at once and returns the rules they break (empty when accepted); refused settings leave the ones in use. Changes apply from the next group, a new programme name from the next cycle of its four segments. `clear()` stops the RDS.
- The same settings as text, and the order `rds.apply` that carries them, are read by `rds_parse` and `RdsOrders` (`core/rds_order.hpp`). Besides the basic settings it takes `ptyn`, `ecc` and `lic` (two hexadecimal digits), `long_ps`, `rtplus_title`, `rtplus_artist` and `sequence` (`0A,2A,0A,11A`). `ps_mode=frames` with one `ps_frame=REPEAT:TEXT` line for each name (at most 40, repeat 2 to 99 complete transmissions) sends those names in turn. `rt_ab=keep` leaves the A/B flag as it is when the RadioText changes. The format is in `docs/RDS.md` of NEXUSWAVE-NODE-RDS, which uses a locked copy of these `core/rds_*.hpp` files. Traffic messages (`tmc*`) and emergency warnings (`ews*`), their keys and what nodes and clients must add are in [TMC_EWS.md](TMC_EWS.md).
- No RDS is sent until valid settings with a programme identification are accepted. It starts at the first sample generated after that.
- `MpxGenerator::set_utc_time(seconds)` gives the time of the next sample; the samples move it on. With `clock` on, a 4A group goes out when a minute begins. The library has no clock: without a time there is no 4A group.
- PS and RadioText are given as UTF-8. The limits, 8 and 64, count characters, not bytes. Accented letters must be composed (NFC): a letter followed by a combining accent is refused. `rds_encode_text` says which character was refused, and `rds_text_error_message` puts it into words.
- The table is the basic one (G0) of IEC 62106. The dollar is in it; `^`, `` ` `` and `~` are not. Many cheap receivers show only capitals, digits, the space and a few signs.
- `MpxConfig::limiter` is the peak limiter: `enabled` (off by default), `ceiling`, `attack_ms`, `release_ms`. The values to tune live in `config/mpx.conf`, which `render_mpx --config` reads; a program of the project reads the same file and fills `MpxConfig`. An out-of-range value makes `configure` refuse the whole configuration. With the limiter on, `audio_delay()` grows by the attack time and the whole composite is that much later.
- `MpxGenerator::counters()` reports samples, limits reached, invalid input, missing frames and what the peak limiter did.

The objects are not thread safe: change settings from the thread that generates, or between calls. `configure` and `set_config` allocate memory; building an urgent group 14B (when the traffic announcement of another network changes) copies its settings, so it may too.
