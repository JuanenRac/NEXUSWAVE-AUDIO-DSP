# What changes while on air

Traffic messages and emergency warnings are in [TMC_EWS.md](TMC_EWS.md).

The RDS engine sends what the settings of the station say. Over them, three things can change what is on air. Each one is **off** until the settings switch it on, and nothing here transmits.

Order of precedence, from the lowest: settings of the station, timetable, now playing, UECP. New settings of the station drop what the two inputs had given. Settings that break a rule are never put on air: the ones in use stay.

The code is `core/rds_live.hpp` (the layers), `core/rds_uecp.hpp`, `core/rds_now_playing.hpp` and `core/rds_sockets.hpp` (TCP over BSD sockets, for Linux and lwIP).

## Keys of the settings text

| Key | Default | Meaning |
|---|---|---|
| `uecp` | 0 | 1 takes UECP messages |
| `uecp_port` | 5401 | TCP port |
| `uecp_allow` | empty | optional: the only IPv4 address that may connect; empty: any host of the local network |
| `uecp_pi` | 0 | 1 lets UECP change the programme identification |
| `uecp_site`, `uecp_encoder` | 0 | addresses of this encoder; 0 accepts every one (0 to 1023, 0 to 63) |
| `uecp_psn` | 0 | programme service number used, besides 0 |
| `now_playing` | 0 | 1 takes "now playing" lines |
| `now_playing_port` | 5402 | TCP port |
| `now_playing_allow` | empty | optional: the only IPv4 address that may connect; empty: any host of the local network |
| `now_playing_format` | `{artist} - {title}` | the RadioText made from an item |
| `now_playing_rtplus` | 0 | 1 tags the title and the artist (RadioText Plus) |
| `now_playing_hold` | 600 | seconds an item stays; 0 keeps it until the next one |
| `schedule` | 0 | 1 follows the timetable |

The protocols have no password. A connection is taken only from an address of a local network: private (10/8, 172.16/12, 192.168/16), link-local (169.254/16) or loopback; a public address is refused, also when it is the one written in `*_allow`. Giving the allowed address is optional. Keep the ports inside a trusted network. Each input takes one connection; a new one from an allowed address replaces the old one.

## Now playing

One item is one line of UTF-8, over TCP or in a file: `artist<TAB>title`, `artist - title` or only a title. An empty line goes back to the text of the station. Control characters are dropped, a character that RDS does not have becomes `?` and the text is cut at 64 characters. A line of more than 512 bytes is refused.

## Timetable

Up to 16 entries. `slot.days` starts one (1 Monday to 7 Sunday, for example `12345`); the first entry that is on and holds is used.

```
schedule=1
clock_offset=2
slot.days=12345
slot.from=07:00
slot.to=10:00
slot.ps=MORNING
slot.radiotext=The morning programme
slot.pty=10
```

The other keys of an entry are `slot.on`, `slot.ptyn`, `slot.long_ps`, `slot.tp`, `slot.ta` and `slot.music`. `from` after `to` goes past midnight and counts for the day it started; equal times are the whole day. The local time is UTC plus `clock_offset` (half hours): summer time is **not** applied by itself. While the time is not known no entry holds.

## Free groups and open data applications

Sent only by the full profile, in turn with the other groups.

- `free_group=TTV:BB:CCCC:DDDD`, up to 16: group type and version (`8A`), the five free bits of block B and blocks C and D in hexadecimal. Version B has no C (`9B:00:3333`): block C carries the PI. Allowed types: 5 to 9, 12, 13, 1B, 11 (not 11A while RadioText Plus uses it) and 1A while there is no `ecc` or `lic`.
- `oda=TTV:AAAA:MMMM`, up to 4: announces with group 3A an application that travels in that group, with its identification and message bits. Its data go as free groups of that type.

## UECP

Own implementation of a part of the Universal Encoder Communication Protocol (EBU SPB 490), over TCP: framing, byte stuffing, addresses and CRC, and these message elements.

| Code | Element | Note |
|---|---|---|
| 01 | PI | only with `uecp_pi=1` |
| 02, 3E | programme name, programme type name | |
| 03, 04, 05, 07 | TA/TP, decoder identification, music/speech, PTY | |
| 0A | RadioText | the A/B flag and repetitions are decided by the engine |
| 13 | alternative frequencies | one list, method A |
| 16 | group sequence | version A groups |
| 19, 1E | clock time on/off, RDS on/off | |
| 0D | clock | only the local offset is taken |
| 1A | slow labelling | country code (variant 0) and language (variant 3) |
| 24 | free format group | sent once; up to 64 wait |

A frame whose elements would break a rule is not used at all. An element of another code ends the reading of its frame, because its length is not known. Not implemented: answers to the source, serial ports, UDP, several data sets, enhanced other networks, the open data elements (40 to 46) and programme item number (parsed, not sent).

## On a PC

`tests/CMakeLists.txt` builds `rds_live` on Linux: it takes a settings file, opens the inputs on `127.0.0.1` (`--bind` changes it), follows a file with `--now-playing-file` and writes the groups it would send. `tests/test_rds_live.py` drives it over real connections and reads the groups back with the Python analyser.

```
rds_live station.rds --now-playing-file playing.txt
```

## What has been tried

Tests on a PC only (`tests/test_rds_live.cpp`, `tests/test_rds_live.py`). No UECP source other than the tests, no automation software, no encoder and no receiver have been used.
