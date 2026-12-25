# NEXUSWAVE-AUDIO-DSP host tests: the hardware-independent core, built with any C++17 compiler.
# Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
cmake_minimum_required(VERSION 3.16)
project(nexuswave_audio_dsp_host_tests CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
if(MSVC)
  add_compile_options(/W3)
else()
  add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../core)

enable_testing()
foreach(name core chain rds rate limiter chain_status chain_status_limits processor modulation rds_station rds_live rds_alerts fir)
  add_executable(test_${name} test_${name}.cpp)
  add_test(NAME ${name} COMMAND test_${name})
endforeach()

# Writes synthetic composite signals; tests/test_measurements.py measures them.
add_executable(render_mpx render_mpx.cpp)

# The RDS of a station on a PC, with the TCP inputs; tests/test_rds_live.py drives it.
if(UNIX)
  add_executable(rds_live ../host/rds_live.cpp)
  add_executable(test_rds_sockets test_rds_sockets.cpp)
  add_test(NAME rds_sockets COMMAND test_rds_sockets)
endif()
