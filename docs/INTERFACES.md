# Interfaces

For the programs that use the engines, among them the future IP-to-MPX node. The library is header-only C++17 in `core/`, namespace `nexuswave::dsp`, with no platform dependency.

## Audio in

Implement `AudioSource` (`core/audio_source.hpp`):

- `sample_rate()` must be the rate of the generator. There is no rate conversion yet.
- `read(frames, count)` returns how many stereo frames it wrote, full scale -1 to 1, and must not block.
- Decoding, jitter buffer, source supervision and redundancy stay inside the source.

`MpxGenerator::render(source, composite, count)` fills the missing frames with silence and counts them, so the pilot and the RDS stay on air when the audio stops. It returns false if the rates differ.

## Composite out

32-bit floats from -1 to 1, one per sample, where 1.0 is 75 kHz of deviation. Driving a converter, its level and its filter are the job of the node.

## Settings and data

- `MpxGenerator::configure(MpxConfig)` refuses an invalid configuration and keeps the previous one. It restarts the signal.
- `MpxGenerator::rds()` gives the `RdsEncoder`: `set_identity`, `set_ps`, `set_radiotext`. A refused value keeps the previous one. Changes apply from the next group.
- `MpxGenerator::counters()` reports samples, limits reached, invalid input and missing frames.

The objects are not thread safe: change settings from the thread that generates, or between calls. `configure` and `set_radiotext` may allocate memory; generating samples does not.
