# The module

The screen is built on the Guition JC8012P4A1C module:

| Part | What it is |
|---|---|
| Processor | ESP32-P4 with 16 MB of flash and 32 MB of external RAM |
| Wireless | ESP32-C6 for Wi-Fi and Bluetooth, reached through ESP-Hosted (see "The network") |
| Display | 10.1 inch, 800 x 1280, JD9365 controller on MIPI-DSI, capacitive touch |
| Sound | ES8311 codec, NS4150 speaker amplifier, ES7210 microphone input with echo cancellation |
| Storage | a card slot and a battery connector |

The unit this firmware is meant for has the **new** panel variant (the maker ships two firmware demos, one for each).

## Pins the maker's demo uses

| Function | Pins |
|---|---|
| I2C (codec, touch) | SDA 7, SCL 8 |
| I2S (codec) | MCLK 13, SCLK 12, LRCK 10, DOUT 9, DIN 11 |
| Display reset | 27 |
| Touch reset and interrupt | 22 and 21 (new panel) |

These come from the board support code of the maker's demo and are to be checked against the schematic of the unit before anything is connected. The backlight (GPIO 23 by default, `HMI_BACKLIGHT_GPIO`) is taken from the demos of the maker for this family of modules; the amplifier is enabled by GPIO 20 in the maker's schematic (`HMI_AMP_GPIO`, not measured on a unit; `-1`: not driven). The stop input is not one of them: `hw_stop_gpio` in `hmi.cfg` names the pin (a free one of the module: 2 to 5, 28 to 33 or 46 to 53, to be checked against the schematic of the unit), or else `HMI_HW_STOP_GPIO` in menuconfig; with `-1` in both no stop is wired, which the screen treats as "do not control the machine" while `hw_stop_required` is on.

## The drivers

`main/module_p4.c` starts each part with its own driver from the component registry: JD9365 (display, with the default timing and initialisation commands of the driver), GT911 (touch, if one answers), ES8311 through `esp_codec_dev` (sound) and the SD card of SDMMC slot 0. No board package is used: the one for Espressif's own board drives other panels and brings camera code whose licence allows Espressif chips only. The module is reported to carry a GSL3680 touch controller instead of a GT911; this is to be checked on the unit.

## The table of a GSL3680

A GSL3680 keeps no program: it is given a table at each start. That table comes from the maker of the panel and has no licence that lets this project pass it on, so it is **not in this repository nor in its releases**: you provide it.

1. Get `gsl3680_firmware.h` from the maker of your module (for the JC8012P4A1C, Guition's component `guition/esp_lcd_touch_gsl3680` of the ESP-IDF component registry carries it).
2. `python tools/gsl3680_table.py gsl3680_firmware.h -o gsl3680.fw`
3. Put `gsl3680.fw` in the root of the microSD card, or in the settings partition next to `hmi.cfg` (looked at first). `HMI_TOUCH_TABLE_FROM_CARD` switches the card off.

Without the file the screen starts without touch and says so in its log. A table made for another panel gives wrong positions: use the one of your module.

## The network

The module has **no Ethernet port**: the maker's schematic (PWR, LCD, P4, connectors, C6, USB, codec) has no PHY and no RJ45, so there is nothing to drive for a cable. The only link is the Wi-Fi of the ESP32-C6, reached over SDIO with ESP-Hosted. The rule of the screen is in `core/screen_net.hpp`: a wired port wins while its cable is in, else Wi-Fi; on this module only Wi-Fi exists.

| Image (board) | Network |
|---|---|
| `p4` | `net/hosted`: Wi-Fi station through the C6 (`esp_hosted` 2.11.7, `esp_wifi_remote` 1.2) |

A build with `sdkconfig.defaults` alone takes `net/off`: no network, and no pin towards the C6 is driven.

`p4` uses these pins of the ESP32-P4, taken from the maker's schematic and demo, **not measured on a unit**: SDIO slot 1, 4 bits, 40 MHz: CLK 18, CMD 19, D0 14, D1 15, D2 16, D3 17; reset of the C6 54 (active high). The C6 needs a firmware of ESP-Hosted of the same major version; what the module comes with has not been checked, and it is re-flashed through the 6-pin connector of the C6 (its UART, IO9 and EN). The microSD card (slot 0) and the C6 (slot 1) share the SDMMC controller: both at once is the first thing to check on the bench.

The network is given on the screen (Settings, Wi-Fi) or on the UART console: `wifi set "name" "password"`, `wifi status`, `wifi forget`. It is kept in NVS, **not encrypted**, never in `hmi.cfg`, the repository or the log. Bench test before use: set a network, check the address in Settings, ask the server, take the access point away and give it back, and repeat with a card in the slot.

## The stop

The emergency stop of a machine is a hardware button wired to cut the drive on its own. This screen is not part of that chain: it reads one input to show the state and to refuse moves, and nothing it does can clear a stop. See the README for the rules of the gate.

From the factory the input expects a **normally closed (NC) contact to ground** (the pin has its pull-up): while the loop is closed the stop is released; a press or a cut wire opens it and counts as pressed. With a normally open (NO) button set `hw_stop_normally_open = on` in `hmi.cfg`; a cut wire then reads as a released button and is not seen, so use it only when the button has no normally closed contact. No single contact detects a wire shorted to ground, and `wired` only says that a pin is named: the button that cuts the drive does not depend on the screen, and this input must not be the only stop. A pin that cannot be set up counts as pressed. (`HMI_HW_STOP_ACTIVE_LOW` in menuconfig only says whether the contact closes to ground, the default, or to 3V3 with the pull-down.) Bench test before use, with the pin named and the loop wired: close the loop and acknowledge on the screen; pull one wire off the button (the screen must show the stop at once and refuse every move); restart with the wire off (it must stay stopped); refit the wire and acknowledge. A stop asked on the screen, by voice or by this input latches the gate: no move by hand, no spindle order and no start passes until the operator acknowledges the stop on the screen, and a move by hand that is on its way sends no more requests after it.

## Standing up and lying down

The panel is a portrait panel (800 x 1280). Lying down the picture is turned 90 degrees by the display driver (`board::set_rotation`) and the touch is turned with it (`touch_to_screen`, tested). `orientation = auto` follows the way the module is mounted as the application tells it; there is no tilt sensor read yet, so `auto` means lying down until one is.

## The microSD card

The card is mounted at `/sdcard` by `main/module_p4.c` and the screen never leaves it. It lists the drilling, routing, Gerber, DXF and ZIP files, reads the chosen one (at most 512 KB) and the tool table of the same name when there is one, and writes the answer of the server for each job as a report that does not replace an older one.

## Not done yet

The link to the node of the machine for the direct moves of the screen, the speech recogniser and the speaker path, the viewer tab, and a tilt sensor for `orientation = auto`.
