# Configuration

The values that are tuned are in `config/mpx.conf`, lines `key = value` (`#` starts a comment). `tests/render_mpx --config` and programs that use the library read it.

| Key | Default | Range | Meaning |
|---|---|---|---|
| `limiter` | off | on, off | peak limiter of the audio part; the pilot and the RDS are never touched by it |
| `limiter_ceiling` | 1.0 | 0.5 to 1 | highest audio peak as a fraction of the share left to the audio |
| `limiter_attack_ms` | 1.0 | 0.2 to 5 | look-ahead and fall time; the composite comes out this much later |
| `limiter_release_ms` | 50.0 | 10 to 1000 | time the gain takes to come back |

What each stage does is in [PIPELINE.md](PIPELINE.md).
