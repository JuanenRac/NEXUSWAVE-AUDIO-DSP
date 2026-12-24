# Tests

```bash
cmake -S tests -B build/tests
cmake --build build/tests
ctest --test-dir build/tests --output-on-failure
python -m unittest discover -s tests
```

The C++ tests cover the generator, the filters, the rate converter, the RDS groups, the limiter, the treble limiter, composite clipper, multiplex power and true peak, the audio processor with its profiles and the chain status. The Python tests measure signals written by `render_mpx` with the analyzer of `reference/`, compare them with the reference model and check the chain status against the server contract. Python tests that need the compiled program or numpy say so when they are skipped. The results are in [MEASUREMENTS.md](MEASUREMENTS.md): they are computed on a computer, nothing has been measured at an output of hardware.
