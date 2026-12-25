# Traffic messages (TMC) and emergency warnings (EWS)

Both belong to the RDS engine of the project (`core/rds_tmc.hpp`, `core/rds_ews.hpp`, `core/rds_scheduler.hpp`). Both are **off from the factory**, are switched by keys of the same settings text as the rest of RDS, and nothing here transmits.

Own implementation from the published standards: ISO 14819-1 (ALERT-C) and IEC 62106 (groups 1A, 3A, 8A, 9A, programme types 30 and 31). The words were checked against the field layout with host tests on a PC; no TMC receiver, no warning receiver and no certified decoder have been used, and no conformity is claimed.

Traffic messages are sent only by the full profile. So are groups 1A and 9A of the warnings; the alarm programme type goes out with every profile.

## Legal notice

TMC needs a location table and usually an agreement with whoever runs the service; warnings are issued by the competent authority of each country, which also sets what the bits of group 9A mean. This software includes no location table and no event list, and it does not decide what is a warning.

## TMC keys

| Key | Default | Meaning |
|---|---|---|
| `tmc` | 0 | 1 sends the service: group 3A (application `CD46`) and group 8A |
| `tmc_ltn` | 0 | location table number, 1 to 63; needed when `tmc=1` |
| `tmc_sid` | 0 | service identifier, 0 to 63 |
| `tmc_afi` | 0 | 1 says that the alternative frequencies carry the same service |
| `tmc_scope` | `N` | letters of `INRU`: international, national, regional, urban; at least one |
| `tmc_gap` | 5 | at least this many other groups between two TMC groups: 3, 5, 8 or 11 |
| `tmc_repeat` | 2 | times each message is sent in a row, 1 to 3 |
| `tmc_provider` | empty | name of the service provider, up to 8 characters |
| `tmc_message` | none | one line for each message, at most 16 |

A message is `LOCATION:EVENT:+EXTENT:DURATION:DIVERSION`, then any number of `:LABEL=VALUE`, all in decimal.

- `LOCATION` 1 to 65535 and `EVENT` 1 to 2047: codes of the tables of the service.
- `+EXTENT` or `-EXTENT`: direction and extent, 0 to 7.
- `DURATION` 0 to 7, `DIVERSION` 0 or 1.
- `LABEL=VALUE`: optional fields of ALERT-C, labels 0 to 11, 13 and 14 (bits of each: 3, 3, 5, 5, 5, 8, 8, 8, 8, 11, 16, 16, -, 16, 0). With fields the message takes several groups, at most 112 bits of fields; duration and diversion then travel as fields 0 and 1.

```
tmc=1
tmc_ltn=17
tmc_sid=5
tmc_provider=ROADS
tmc_message=12345:101:+1:0:0
tmc_message=2000:201:-2:3:1:3=17
```

A message stays on air while it is in the settings. Every 16 turns of TMC, between two messages, goes a group 3A (variants 0 and 1 in turn) and, after variant 1, the provider name. Not made: encrypted service (`CD47`), enhanced timing mode, tuning information other than the provider name, message expiry by date, and TMC data through UECP.

## EWS keys

| Key | Default | Meaning |
|---|---|---|
| `ews` | 0 | 1 allows everything below |
| `ews_id` | empty | warning channel identification, three hexadecimal digits, sent in group 1A variant 7 |
| `ews_alarm` | `off` | `test` sends programme type 30, `alarm` sends 31, and both send the warnings |
| `ews_max_min` | 30 | minutes an alarm or a test lasts before it ends by itself, 1 to 1440; `0` sets no limit |
| `ews_message` | none | `BB:CCCC:DDDD` in hexadecimal: five bits of block B and blocks C and D of a group 9A; at most 8 |

While an alarm or a test is on, its programme type replaces the one of the settings, the timetable and UECP. Group 9A goes at once and then one in every four groups. An alarm or a test ends by itself after `ews_max_min` minutes, or earlier when whoever started it sends `ews_alarm=off`. The time is counted in groups on air (about 11.4 a second), so it needs no clock and stands still while the RDS output is off. Settings that only repeat the alarm while it is on (the timetable, another RadioText) do not add time; after it has run out, new settings of the station with the alarm start it again. A restart through `RdsOrders` never brings a warning back: the kept settings are restored with the alarm off.

While `tmc=1` the station cannot use 8A as a free group or open data application, nor 9A while `ews=1`, nor 1A while there is an `ews_id`.

## Contract for the nodes, the server, the Studio and the screens

- **Settings:** the keys above travel inside `arguments.settings` of the order `rds.apply`; there is no new order. Errors added to the `nack` reason: `tmc_invalid`, `tmc_message_invalid`, `ews_invalid`. A settings text is at most 8192 bytes.
- **Older engines** refuse a whole text that has any of these keys. Do not send them to a node that has not the new engine.
- **Nodes with a locked copy of `core/rds_*.hpp`:** copy `rds_tmc.hpp` and `rds_ews.hpp` too and add them to the lock; `rds_block_b` moved from `rds_encoder.hpp` to `rds_group.hpp`.
- **Server:** validate with the same ranges before sending; ask for an explicit confirmation and a specific permission to set `ews_alarm` to `alarm` or `test`, record who did it, and end it at its time limit too.
- **Studio, screens and apps:** one switch for TMC and one for EWS, both off; the alarm as a separate action with confirmation, showing clearly while it is on, with its time limit; texts in the eight languages; say that no receiver has been tried.
