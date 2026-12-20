# NEXUSWAVE-AUDIO-DSP: header-only core.
# Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
cmake_minimum_required(VERSION 3.16)
project(nexuswave_audio_dsp CXX)
add_library(nexuswave_audio_dsp INTERFACE)
target_include_directories(nexuswave_audio_dsp INTERFACE core)
