# EH3D-NODE-HMI-GUI: wiring and flashing guide

**English** · [Español](WIRING_AND_FLASHING_spa.md) · [Deutsch](WIRING_AND_FLASHING_deu.md) · [Français](WIRING_AND_FLASHING_fra.md) · [Italiano](WIRING_AND_FLASHING_ita.md) · [日本語](WIRING_AND_FLASHING_jpn.md) · [中文](WIRING_AND_FLASHING_zho.md) · [Português](WIRING_AND_FLASHING_por.md)

[User manual](USER_MANUAL.md)

> **Nothing described here has been tried on a board, a module or a machine.** Everything comes from the source code, its settings and the published files. Check every pin against the schematic of your board and with a meter, take the tool out and keep a hand on the mains switch. None of this is a safety system.

The generic 10.1 inch touch screen for a CNC, a laser or a pick and place machine; a client of EH3D-SERVER.

## 1. What you need

- The Guition JC8012P4A1C module (ESP32-P4, 10.1 inch, new panel variant).
- A USB data cable and a computer with Python. Optionally a microSD card.

## 2. Board and power

**Check the chip revision before anything else.** The published image declares ESP32-P4 revision **v3.1 to v3.99** in its header; a module with an older chip (v1.x) cannot run it. This command prints the revision:

```powershell
py -m esptool --chip esp32p4 -p COM5 flash_id
```

Power the module through its USB socket. The current it needs and the use of its battery connector have not been checked.

## 3. Wiring: inputs and outputs

The display, touch and sound are wired inside the module; you only add the optional stop input. The pins come from the maker's demo and are not verified:

| Signal | GPIO |
|---|---|
| I2C SDA / SCL | 7 / 8 |
| I2S MCLK / SCLK / LRCK / DOUT / DIN | 13 / 12 / 10 / 9 / 11 |
| Display reset | 27 |
| Touch reset / interrupt | 22 / 21 |
| Backlight (HMI_BACKLIGHT_GPIO) | 23 |
| Amplifier enable (HMI_AMP_GPIO) | 20 |
| Stop input (HMI_HW_STOP_GPIO) | -1 |

**Network.** The module has no Ethernet port (the maker's schematic shows none), so the only link is Wi-Fi through its ESP32-C6. The image of the board `p4` joins the Wi-Fi network you give on the screen (Settings, `Wi-Fi: Set up`) or on the serial console (`wifi set "name" "password"`, `wifi status`, `wifi forget`). That image compiles but has never run on a module. The password is kept unencrypted in the flash of the screen, never in `hmi.cfg`.

## 4. Physical stop

The published images are built with `HMI_HW_STOP_GPIO = -1`: **no stop is wired**, so with `hw_stop_required = on` (default) the screen refuses to control the machine. To read a button you have to build from the current source:

1. `idf.py set-target esp32p4`, then `idf.py menuconfig`, menu `EH3D HMI`: set `HMI_HW_STOP_GPIO`. Which header pin of the module is free is not known: check its schematic.
2. Wire a **normally closed (NC)** contact between that pin and ground (the pin has a pull-up).
3. `idf.py build`, then `idf.py -p COM5 flash`.
4. Test: acknowledge with the loop closed, pull a wire (stop at once, moves refused), restart with the wire off (still stopped).

- Releases up to 0.2.1 read the contact as normally **open**, where a cut wire is not seen. From 0.2.2 on it is read as normally closed.
- With a NO button set `hw_stop_normally_open = on`; a cut wire is then not detected.
- The screen is not part of the stop chain: the button must cut the drive by itself.

## 5. Flashing

Download `eh3d-node-hmi-gui-0.2.1-p4-complete.bin` and `eh3d-node-hmi-gui-0.2.1-p4-complete.bin.sha256` into one folder from the [latest release](https://github.com/JuanenRac/EH3D-NODE-HMI-GUI/releases/latest) (0.2.1 when this was written; use the newest names).

Check the download in PowerShell. The two values must be equal; if not, do not use the file.

```powershell
(Get-FileHash .\eh3d-node-hmi-gui-0.2.1-p4-complete.bin -Algorithm SHA256).Hash.ToLower()
Get-Content .\eh3d-node-hmi-gui-0.2.1-p4-complete.bin.sha256
```

Install esptool, connect the board with a USB data cable and find its port in Device Manager (`COM5` below is an example). If the port does not appear, hold BOOT, press RESET and release BOOT. `flash_id` must answer before you write anything.

```powershell
py -m pip install esptool
py -m esptool --chip esp32p4 -p COM5 flash_id
py -m esptool --chip esp32p4 -p COM5 write_flash 0x0 eh3d-node-hmi-gui-0.2.1-p4-complete.bin
```

The complete image is written at address `0x0`; it erases what the screen had stored (not the settings partition at `0xC20000`). The `-app.bin` file is meant for updates over a network, which this screen does not do yet.

The `.sig` files are the signatures of the release. The firmware has no update of its own and checks none of them, nor does flashing by cable, so check the SHA-256.

Settings: put `hmi.cfg` in the settings partition with the SPIFFS generator of ESP-IDF (needs ESP-IDF installed; this way has not been tried):

```powershell
mkdir cfg
Copy-Item hmi.cfg.example cfg\hmi.cfg
notepad cfg\hmi.cfg
py $env:IDF_PATH\components\spiffs\spiffsgen.py 0x100000 cfg config.bin
py -m esptool --chip esp32p4 -p COM5 write_flash 0xC20000 config.bin
```

Comments in `hmi.cfg` go on their own lines. `config.bin` holds your token or password: do not share it. A module with a GSL3680 touch controller also needs `gsl3680.fw` (made with `python tools/gsl3680_table.py`, from a table of the maker that is not distributed) on the card or in the `cfg` folder.

Set `machine_kind` to `cnc`, `laser` or `pnp`; for a Bungard machine add the lines of `profiles/bungard.cfg`.

### HTTPS: the certificate

**From the next version a `server_host` ending in `.local` needs HTTPS.** A screen set up with such a name and no TLS stops talking to the server after the update, its stop button included, until it has the pin (or a private address is written, or `server_plain_local = on`). Keep the hardware stop within reach. These steps have not been tried on a real module.

1. On the computer of the server, in the folder of EH3D-SERVER, make the certificate and put the HTTPS proxy in front (details in `docs/DEPLOY.md` of EH3D-SERVER; write your own name and address). Edit `/etc/caddy/Caddyfile` with the same name and address before reloading. The script prints the **pin of the key** (44 characters):

```bash
sudo apt install caddy
sudo sh deploy/eh3d-cert.sh cm5.local 192.0.2.10
sudo cp deploy/Caddyfile.example /etc/caddy/Caddyfile
sudo systemctl reload caddy
```

2. Write `tls_cert_file = /etc/eh3d-server/eh3d.crt` in `server.cfg` and restart the server. The security page of Studio (Keys) shows the pin too.
3. Write in `hmi.cfg` of the screen:

```text
server_host = cm5.local
server_port = 443
server_tls = on
server_pin = <pin>
```

4. Write `hmi.cfg` to the settings partition with the commands above (the image replaces the whole partition: put `gsl3680.fw` in the same folder if the module needs it) and restart the screen.

A line that cannot be used is shown under the top bar. A renewal of the certificate keeps the key, so the pin does not change.

## 6. First start

1. Power the module. The screen should light; without `hmi.cfg` it uses the safe defaults.
2. A line of `hmi.cfg` that cannot be used is shown under the top bar.
3. Touch a page to check the touch panel; choose the language in `hmi.cfg`.
4. Read the serial log for warnings (115200 baud). Which socket of the module carries it is not confirmed.

## 7. How to check it

- The screen lights, shows the firmware version and follows touch.
- With a microSD card, its job files are listed.
- The log has no `the display does not start` or `no sound` line.
- Without a wired stop every order to the machine is refused.
- The settings file can be checked on a computer, in a copy of the repository:

```powershell
python tools/selftest.py --cfg hmi.cfg
```

## 8. What is not known

- The free pins of the module's header, the amplifier pin and the console socket.
- Whether the backlight and touch pins match your unit, and which touch controller it carries.
- Whether the Wi-Fi of the `p4` image works: with the firmware the ESP32-C6 comes with, and with the microSD card in use at the same time.
