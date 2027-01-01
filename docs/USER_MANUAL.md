# EH3D-NODE-HMI-GUI: user manual

**English** · [Español](USER_MANUAL_spa.md) · [Deutsch](USER_MANUAL_deu.md) · [Français](USER_MANUAL_fra.md) · [Italiano](USER_MANUAL_ita.md) · [日本語](USER_MANUAL_jpn.md) · [中文](USER_MANUAL_zho.md) · [Português](USER_MANUAL_por.md)

**[Wiring and flashing guide](WIRING_AND_FLASHING.md)**

The generic 10.1 inch touch screen (Guition JC8012P4A1C, ESP32-P4) for a CNC machine, a laser or a pick and place machine. It is a client of EH3D-SERVER and runs on the same code as the Bungard screen; `machine_kind` and settings profiles choose what it shows. Only a CNC machine gets the spindle and the visual check; the screen never fires a laser or starts a pick and place head.

Status: rules tested on a computer against a simulated server; images are built. **It has never been flashed or run on a module, nor talked to a real server or a machine.**

## Wiring

**All pins and connections below are the ones the code defines. None has been checked on a real board: treat every one as unconfirmed and verify it against the schematic of your board and with a meter.**

Pins taken from the maker's demo of the module (new panel variant). The screen wires to nothing of the machine except an optional stop input.

| Signal | GPIO |
|---|---|
| I2C SDA / SCL | 7 / 8 |
| I2S MCLK / SCLK / LRCK / DOUT / DIN | 13 / 12 / 10 / 9 / 11 |
| LCD reset | 27 |
| Touch reset / INT | 22 / 21 |
| Backlight (HMI_BACKLIGHT_GPIO) | 23 |
| Amplifier (HMI_AMP_GPIO) | 20 |
| Stop (HMI_HW_STOP_GPIO) | -1 |

- Stop input: from the factory a **normally closed** contact to ground (pull-up): a press or a cut wire is a stop. With a normally open button set `hw_stop_normally_open = on`; a cut wire is then not seen. Releases up to 0.2.1 read it as normally open; from 0.2.2 on it is read as normally closed. The button that cuts the drive must be a separate circuit that does not depend on the screen.
- A module with a GSL3680 touch controller needs a table you provide: convert it with `python tools/gsl3680_table.py` to `gsl3680.fw` and put it on the card or in the config partition. It is not distributed.

## First setup

1. Take the release image or build with `idf.py set-target esp32p4` and `idf.py build`.
2. In menuconfig set `HMI_HW_STOP_GPIO`. With `hw_stop_required = on` (default) and no pin, the screen refuses to control the machine.
3. Copy `hmi.cfg.example` to `hmi.cfg` and write it to the `config` partition. Put comments on their own lines. The repository has no tool that writes this partition.
4. Set `server_host`, and `token` or `server_user` and `server_password`; for HTTPS set `server_tls = on` and `server_pin`. A name ending in `.local` needs HTTPS: see [the certificate](WIRING_AND_FLASHING.md).
5. A microSD card carries job files (and optional voices).
6. Set `machine_kind` (`cnc`, `laser` or `pnp`) and append a profile such as `profiles/bungard.cfg` if it fits.

**Network.** The module has no Ethernet port (the maker's schematic shows none), so the only link is Wi-Fi through its ESP32-C6. The image of the board `p4` joins the Wi-Fi network you give on the screen (Settings, `Wi-Fi: Set up`) or on the serial console (`wifi set "name" "password"`, `wifi status`, `wifi forget`). That image compiles but has never run on a module. The password is kept unencrypted in the flash of the screen, never in `hmi.cfg`.

## Screens

| Page | Meaning |
|---|---|
| Machines and stations | The fleet read from the server every `poll_s` seconds. |
| Job | Files of the card, the chosen one, size against the table, sending it as a waiting job. |
| Machine | Start, pause, stop, progress; on CNC also the card of the work, the tool bar and moves by hand. On pick and place, also the head node, the dispenser and the actuators, read only. |
| Settings | Language, voice, brightness, `hmi.cfg` values and the settings of the server (read only unless enabled). |
| Viewer | Still an empty card. |

The top bar shows the link and marks old data. A move or spindle order opens a confirmation with a countdown. A line of `hmi.cfg` that cannot be used is shown under the top bar.

## Interfaces

The screen offers no API. It calls EH3D-SERVER (port 18200) for the fleet, jobs and stops; among its requests:

```text
POST /auth/login
POST /work/machines/{id}/jog
GET  /api/v1/settings/contract
GET  /api/v1/settings/values
```

## Settings

One `key = value` per line in `hmi.cfg`; a wrong value is reported and the safe default stays. `hmi.cfg.example` lists all keys and ranges.

| Key | Default | Meaning |
|---|---|---|
| `machine_kind` | `cnc` | `cnc`, `laser` or `pnp`. |
| `language / theme` | `en / forge` | Language and theme. |
| `orientation` | `auto` | `auto`, `landscape`, `portrait` (`auto` is landscape until a tilt sensor exists). |
| `brightness_percent / idle_dim_s` | `80 / 120` | Brightness and dimming. |
| `server_host / server_port` | `— / 18200` | The server; empty: nothing is controlled. Without TLS only a private address; a `.local` name needs TLS. |
| `server_tls / server_pin` | `off / —` | HTTPS with a pinned public key. |
| `server_plain_local` | `off` | On: plain HTTP to a `.local` name (the token travels in the clear). |
| `server_machine` | — | Machine of the server. |
| `token` | — | Token, write-only. |
| `server_user / server_password` | — | Login as application `hmi`. With the second step on, the screen asks for the six-digit code on a pad (not at a station with `login_without_code`; a recovery code cannot be typed there). |
| `server_station_key` | — | Station key, so a start counts as made at the machine. |
| `confirm_moves / confirm_timeout_ms` | `on / 8000` | Confirmation of moves and spindle. |
| `jog_max_mm` | `20` | Longest jog, mm. |
| `jog_send` | `off` | Send moves by hand to the server. |
| `spindle_max_rpm / spindle_rpm / spindle_over` | `24000 / 12000 / clip` | Top speed (0: never), asked speed, `clip` or `refuse`. |
| `drill_format` | `ask` | Format of drilling files that declare none. |
| `hw_stop_required` | `on` | Require the wired stop input. |
| `hw_stop_gpio` | `-1` | GPIO of the stop button (2..5, 28..33, 46..53); `-1`: the pin the image was built with. The list of pins has not been confirmed: check it against the schematic of the module, on a board. |
| `hw_stop_normally_open` | `off` | Stop button contact normally open instead of normally closed. |
| `link_idle_ms / stale_after_s` | `3000 / 15` | Idle link and age of data. |
| `stop_retries / stop_retry_ms` | `10 / 1000` | Retries of a stop that did not arrive. |
| `settings_write / settings_write_keys` | `off / —` | Allow changing server settings (administrator). |
| `voice_alerts / voice_orders / voice_confirm` | `on / off / off` | Spoken alerts, orders, spoken yes. |
| `jog_block_running / jog_limits / jog_safe_z` | `on / on / on` | No move during a job, limits, raise Z first. |
| `jog_board_z_mm` | `0` | Depth of the board below home; 0: Z does not move by hand. |
| `rack_places / rack_check` | `1-14 / on` | Places of the tool changer and their check. |
| `table_width_mm / table_depth_mm` | `0 / 0` | Size of the table; 0: the server's. |
| `server_timeout_s / server_retries` | `15 / 2` | Time of one try and tries after a network failure. |
| `tool_bar / rack_chain / stage_window` | `on / on / on` | Card of the work, chaining of the bar, window between the programs. |
| `clock_utc_offset_min` | `0` | Minutes from UTC of the hour a job ends. |
| `volume_percent` | `60` | Volume of the notices. |
| `sound_finish / sound_tool_change / sound_stage` | `off / off / off` | Notices: end of a job, tool asked, end of the drilling. |
| `sound_check_ok / sound_check_bad` | `off / off` | Notices of the visual check. |
| `jog_steps / jog_step / jog_continuous` | `0.01, 0.1, 1, 10, 50 / 1 / off` | Steps of the moves by hand, the first one, held arrows. |
| `jog_speed_slow / jog_speed_medium / jog_speed_fast / jog_speed` | `300 / 1200 / 3000 / medium` | Speeds of the moves by hand, mm/min. |
| `jog_chunk_mm / jog_clearance_mm / jog_below_board_mm` | `2 / 5 / 0` | Stretch of a held arrow, height to cross the board, depth below it (mm). |
| `settings_contract / settings_poll_s` | `on / 600` | Read the settings of the server. |
| `settings_values / settings_values_poll_s / settings_block_running` | `on / 30 / on` | Light view of those settings; no change while a job runs. |
| `theme`, `idle_dim_s`, `link_idle_ms`, `voice_alerts`, `mic_gain_percent`, `server_mdns` | — | Read, but **without effect yet**: the screen does not dim. |

## Safety and stop behaviour

- Stop, pause and information always pass the gate. A stop from screen, voice or input latches it until you acknowledge on the screen with the button released.
- A stop has its own task and is retried (`stop_retries`); if it cannot be delivered the screen says so. **A stop over the network can fail: use the hardware button.**
- What the screen says of a stop is what the server answered: sent, nothing to stop, refused, or not delivered. An accepted request is not proof that the machine stopped. A red line stays while no stop is known to have arrived.
- A stop also ends the orders that were waiting in the screen: a start, a resume or a "tool changed" given before it and not yet sent (the link was busy) is not sent, and the screen says so. When one of them was already on its way, the stop is sent again behind it.
- A link without TLS (`server_tls = off`, the default) carries one fixed mark at the top, an eye and `HTTP`: the token and the password travel in the clear on the local network.
- Settings shows, under the version, the memory the screen has free; it is read again each time the page is opened.
- A machine that the server says is only a model (nothing real moves) puts one mark in the top bar, an `S`, while it is the machine of the screen.
- Moves and spindle orders need confirmation; a spoken order always does, and spoken orders are off.
- Without a wired stop input (and `hw_stop_required`) nothing controls the machine.
- A held arrow is never sent; a move that fails part-way makes the screen forget the head position.
- Server settings are changed only with `settings_write`, a listed key and an administrator; never by voice.
- **This screen is not a safety system.**

## Error codes

Reasons the screen refuses an order (shown translated):

| Code | Meaning |
|---|---|
| `HardwareStop` | Stop pressed or not acknowledged. |
| `NoHardwareStop` | No stop input wired. |
| `NotArmed` | Machine not armed. |
| `VoiceOrdersOff` | Spoken orders are off. |
| `SpindleDisabled` | `spindle_max_rpm = 0`. |
| `NoSpindleHere` | This kind of machine has no spindle. |
| `SpindleTooFast` | Above the spindle's limit and `spindle_over = refuse`. |
| `JobRunning` | A job runs: no move by hand. |

A refusal of the server is shown with its text in your language when the screen knows the code; a `hmi.cfg` problem names the line, the key and the reason.

## Troubleshooting

| Symptom | What to check or do |
|---|---|
| Screen lit but no touch. | GSL3680 module without `gsl3680.fw`; see the log. A table of another panel gives wrong positions. |
| No connection. | Check what the Wi-Fi line of Settings says (see First setup); then `server_host`, port, local address rule, pin. |
| Every move is refused. | Read the reason: usually no stop pin or not armed. |
| A setting seems ignored. | Read the line under the top bar; no `#` comment after a value. |
| Server settings are read only. | Needs administrator login with `admin:policy`, `settings_write` here and on the server. |
| A drilling file is refused. | Set `drill_format`; the file declares no number format. |
| Data marked old. | The server has not updated for `stale_after_s`; check it. |

## Limits

- Files of at most 512 KB from the card.
- Voice recognition and speaker path are not in the firmware.
- The direct link to the node of the machine and spindle orders are not written.
- No tilt sensor; viewer tab empty.
- The Wi-Fi of the image was never tried on a module, and there is no Ethernet.
- That this screen with `profiles/bungard.cfg` can replace the Bungard screen has not been tried on a panel.

## Not tried on hardware

Display, touch, sound, card, stop input, network, server connection, update and rollback: nothing has run on a module.

Follow HARDWARE_CHECKLIST.md; `python tools/selftest.py` checks `hmi.cfg` without any hardware.
