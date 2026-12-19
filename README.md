<p align="center">
  <img src="images/NEXUSWAVE_BANNER.svg" alt="NEXUSWAVE-AUDIO-DSP banner" width="100%">
</p>

# NEXUSWAVE-AUDIO-DSP

<p align="center">
  <b>English</b> |
  <a href="README_spa.md">Español</a> |
  <a href="README_deu.md">Deutsch</a> |
  <a href="README_fra.md">Français</a> |
  <a href="README_ita.md">Italiano</a> |
  <a href="README_jpn.md">日本語</a> |
  <a href="README_zho.md">简体中文</a> |
  <a href="README_por.md">Português</a>
</p>

### Reusable DSP algorithms and the MPX and RDS engines

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-0284c7.svg" alt="License">
  <img src="https://img.shields.io/badge/Version-0.0.1-1d4ed8.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-scaffolding-94a3b8.svg" alt="Maturity">
</p>

---

**Where it stands:** version 0.0.1. There is a first generation prototype, stereo MPX with pilot and basic RDS, measured only in simulation on a PC. Nothing has been tried on real hardware.

## Overview

NEXUSWAVE is a modular platform of nodes, subsystems and tools to generate, process, distribute, monitor and control analog FM broadcast. It works with MPX baseband; it does not generate or amplify RF.

The signal processing shared by the nodes, separate from the integration of any product. It holds the MPX engine and the RDS engine as libraries, with a Python reference model and analyser that measures the signal. A first prototype generates stereo MPX with basic RDS, tried only in simulation.

## Project status

🟢 Done and verified · 🟡 Works, with known limits · 🟠 Partly done or not verified yet · 🔴 Not done

| Area | State | What it means here |
|---|---|---|
| Software | 🟠 | Prototype: stereo MPX with pilot and basic RDS, from sources at 44.1, 48 kHz or the composite rate. No peak limiter or full RDS yet. |
| Tests | 🟠 | Unit tests and automatic measurements on synthetic signals; no third-party receiver or instrument. |
| Hardware | 🔴 | Nothing has run on real hardware. |
| Documentation | 🟠 | Eight READMEs and notes on the pipeline, the levels, the interfaces and the simulated measurements. |

## What it does

- Portable C++17 core without platform dependencies
- Stereo MPX with 19 kHz pilot and basic RDS (groups 0A and 2A), with an interface for the audio source
- Python analyser that measures pilot and separation and reads the RDS back
- Sample rate conversion of 44.1 and 48 kHz sources to the composite rate
- PS and RadioText with the whole basic RDS character set, accented letters and ñ included

## Architecture

<p align="center">
  <img src="images/architecture.svg" alt="NEXUSWAVE-AUDIO-DSP - Architecture" width="100%">
</p>

Main parts: Level meter, Pre-emphasis and audio low-pass, Stereo MPX generator, RDS groups and modulator, Reference model and analyser.

## Repository structure

<p align="center">
  <img src="images/repository-structure.svg" alt="NEXUSWAVE-AUDIO-DSP - Repository structure" width="100%">
</p>

## Getting started

Clone the repository and run the check and the tests (Python 3.11 or newer; the other tools depend on the language of the repository):

```bash
git clone https://github.com/JuanenRac/NEXUSWAVE-AUDIO-DSP.git
cd NEXUSWAVE-AUDIO-DSP
python tools/nexuswave_ci_validate.py
python tools/nexuswave_project_tool.py build-test .
```

## Ground rules

- Nothing here is validated on real hardware; results come from documents, tests or simulators.
- Critical protections are physical or in an independent controller; no role or command overrides them, and every node keeps local autonomy.
- Use a dummy load or no RF stage on the bench and follow the law of your country.

## Related repositories

[NEXUSWAVE-CORE](https://github.com/JuanenRac/NEXUSWAVE-CORE) · [NEXUSWAVE-API](https://github.com/JuanenRac/NEXUSWAVE-API) · [NEXUSWAVE-SDK](https://github.com/JuanenRac/NEXUSWAVE-SDK) · [NEXUSWAVE-FIRMWARE](https://github.com/JuanenRac/NEXUSWAVE-FIRMWARE) · [NEXUSWAVE-DOCS](https://github.com/JuanenRac/NEXUSWAVE-DOCS)

## License

GPL-3.0-or-later. See [LICENSE](LICENSE). Check the licences of third-party code before reusing it.
