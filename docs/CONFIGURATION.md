# Configuration

The values that are tuned are in `config/mpx.conf`, lines `key = value` (`#` starts a comment). `tests/render_mpx --config` and programs that use the library read it.

| Key | Default | Range | Meaning |
|---|---|---|---|
| `limiter` | off | on, off | peak limiter of the audio part; the pilot and the RDS are never touched by it |
| `limiter_ceiling` | 1.0 | 0.5 to 1 | highest audio peak as a fraction of the share left to the audio |
| `limiter_attack_ms` | 1.0 | 0.2 to 5 | look-ahead and fall time; the composite comes out this much later |
| `limiter_release_ms` | 50.0 | 10 to 1000 | time the gain takes to come back |
| `hf_limiter` | off | on, off | treble limiter that takes away pre-emphasis in place of clipping |
| `hf_limiter_attack_ms` | 2.0 | 0.2 to 5 | look-ahead and fall time; the audio comes out this much later |
| `hf_limiter_release_ms` | 20.0 | 5 to 500 | time the pre-emphasis takes to come back |
| `composite_clipper` | off | on, off | clipper of the audio part that keeps off the pilot and the RDS |
| `clipper_drive_db` | 2.0 | 0 to 6 | how far the audio is pushed into the clipper |
| `power_limit` | off | on, off | ITU-R BS.412 multiplex power limiter; the composite comes out 100 ms later |
| `power_limit_dbr` | 0.0 | -3 to 6 | highest power over any 60 s; 0 dBr is a sine of 19 kHz of deviation |

What each stage does is in [PIPELINE.md](PIPELINE.md).
