# Audio processor

`core/audio_processor.hpp` (class `AudioProcessor`) is a broadcast audio processor in software: stereo in, stereo out, 32 to 192 kHz, full scale -1 to 1. It comes before the pre-emphasis and the composite generator, which keep their own limits. It has been tried only with made-up signals on a PC.

## Chain

1. Input. A value that is not a finite number is taken as silence; one beyond 18 dB over full scale is held there. Both are counted.
2. Input gain.
3. AGC (optional): a slow gain that takes the RMS level towards a target, the same for both channels. Under its gate it holds the gain, so pauses and noise are not raised.
4. Three-band compressor (optional): a fourth-order Linkwitz-Riley crossover, then one peak compressor per band, linked in stereo, with make-up gain. The bands added together have a flat level response; their phase changes.
5. Output gain, the drive into the limiter.
6. Look-ahead peak limiter, linked in stereo: the gain is already down when the peak arrives, so no sample leaves above the ceiling. The output is the limiter attack time behind the input (`delay()`).

It works on sample values: peaks between two samples can be higher than the ceiling. With `true_peak` on, the limiter also reads the signal at eight points per sample (a 32 sample windowed sinc, `core/true_peak.hpp`) and holds those, at the cost of 16 samples more of delay and more work per sample. A node built with an older copy of this library refuses a profile that names `true_peak`. The pre-emphasis of the MPX generator raises the high frequencies after this processor: the limiter of the composite (see [PIPELINE.md](PIPELINE.md)) still has its job.

## Safe defaults

With the default settings only the limiter is on, at -1 dBFS: below that the audio comes out bit for bit, only 1.5 ms later. With the limiter switched off the output is only clipped to full scale.

## Settings

| Key | Default | Range | Meaning |
|---|---|---|---|
| `input_gain_db` | 0 | -24 to 24 | gain at the input |
| `agc` | off | on, off | automatic gain control |
| `agc_target_db` | -18 | -36 to -6 | RMS level it aims at, dBFS |
| `agc_max_boost_db` | 9 | 0 to 18 | most gain it adds |
| `agc_max_cut_db` | 12 | 0 to 24 | most gain it takes away |
| `agc_gate_db` | -45 | -70 to -30 | under this level the gain is held |
| `agc_attack_ms` | 500 | 50 to 5000 | time constant of the gain going down |
| `agc_release_ms` | 3000 | 200 to 20000 | time constant of the gain coming up |
| `multiband` | off | on, off | three-band compressor |
| `crossover_low_hz` | 150 | 60 to 500 | between low and middle |
| `crossover_high_hz` | 4000 | 1500 to 8000 | between middle and high |
| `low_threshold_db`, `mid_threshold_db`, `high_threshold_db` | -18 | -48 to 0 | peak level over which the band is turned down |
| `low_ratio`, `mid_ratio`, `high_ratio` | 2 | 1 to 10 | dB in for each dB out above the threshold |
| `low_attack_ms`, `mid_attack_ms`, `high_attack_ms` | 10 | 0.5 to 200 | attack of the compressor |
| `low_release_ms`, `mid_release_ms`, `high_release_ms` | 150 | 10 to 2000 | release of the compressor |
| `low_makeup_db`, `mid_makeup_db`, `high_makeup_db` | 0 | 0 to 12 | fixed gain after the compression |
| `output_gain_db` | 0 | -24 to 12 | drive into the limiter |
| `limiter` | on | on, off | look-ahead peak limiter |
| `ceiling_db` | -1 | -12 to 0 | highest sample that leaves the limiter, dBFS |
| `limiter_attack_ms` | 1.5 | 0.2 to 5 | look-ahead and fall time of the gain |
| `limiter_release_ms` | 100 | 10 to 1000 | time the gain takes to come back |
| `true_peak` | off | on, off | the limiter looks at the peaks between samples too |

`configure(settings, sample_rate)` refuses settings out of range or not a number and keeps the previous ones. An accepted call restarts the signal, so a change of profile empties the look-ahead: do it between programmes, or expect a very short gap.

## Profiles

`core/processor_profile.hpp`. A profile is a name (lower case letters, digits, hyphen and underscore, up to 32) and the settings, as text:

```
NXPROC 1
name = evening
agc = on
ceiling_db = -2
end
```

A setting that is not written keeps its safe default. An unknown or repeated key, a value that is not allowed or a missing `end` line refuses the whole text. `profile_to_text` writes numbers with two decimals.

Three profiles come with the library: `safe` (the defaults), `speech` and `music`. They are starting points, not tuned by ear on real programmes.

`core/profile_file.hpp` saves and loads them as `<name>.profile` files of a folder, for programs that run on a computer. A node keeps the same text in its own storage.

## Meters

`take_meters()` gives, since the previous call: peak and RMS level of input and output in dBFS, the gain of the AGC, the most each band and the limiter took away in dB, and the counters of bad input, held input and clipped output. `processor_meters_to_json` writes them as one JSON object.

Not thread safe. `configure` allocates memory; processing does not.
