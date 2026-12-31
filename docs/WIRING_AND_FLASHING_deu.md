# EH3D-NODE-HMI-GUI: Anleitung zum Verdrahten und Flashen

[English](WIRING_AND_FLASHING.md) · [Español](WIRING_AND_FLASHING_spa.md) · **Deutsch** · [Français](WIRING_AND_FLASHING_fra.md) · [Italiano](WIRING_AND_FLASHING_ita.md) · [日本語](WIRING_AND_FLASHING_jpn.md) · [中文](WIRING_AND_FLASHING_zho.md) · [Português](WIRING_AND_FLASHING_por.md)

[Benutzerhandbuch](USER_MANUAL_deu.md)

> **Nichts, was hier beschrieben ist, wurde an einer Platine, einem Modul oder einer Maschine erprobt.** Alles stammt aus dem Quellcode, seinen Einstellungen und den veröffentlichten Dateien. Jeden Pin mit dem Schaltplan der Platine und einem Messgerät prüfen, das Werkzeug entfernen und eine Hand am Netzschalter halten. Nichts davon ist ein Sicherheitssystem.

*Ohne Prüfung durch Muttersprachler übersetzt; maßgeblich ist die englische Seite.*

Der allgemeine 10,1-Zoll-Touchscreen für CNC, Laser oder Bestückautomat; ein Client von EH3D-SERVER.

## 1. Was benötigt wird

- Das Modul Guition JC8012P4A1C (ESP32-P4, 10,1 Zoll, neue Panelvariante).
- Ein USB-Datenkabel und ein Rechner mit Python. Optional eine microSD-Karte.

## 2. Platine und Versorgung

**Zuerst die Chip-Revision prüfen.** Das veröffentlichte Image nennt in seinem Kopf ESP32-P4 Revision **v3.1 bis v3.99**; ein Modul mit älterem Chip (v1.x) kann es nicht ausführen. Dieser Befehl zeigt die Revision:

```powershell
py -m esptool --chip esp32p4 -p COM5 flash_id
```

Das Modul über seine USB-Buchse versorgen. Strombedarf und Batterieanschluss sind nicht geprüft.

## 3. Verdrahtung: Ein- und Ausgänge

Display, Touch und Ton sind im Modul verdrahtet; ergänzt wird nur der optionale Stoppeingang. Die Pins stammen aus der Demo des Herstellers und sind nicht verifiziert:

| Signal | GPIO |
|---|---|
| I2C SDA / SCL | 7 / 8 |
| I2S MCLK / SCLK / LRCK / DOUT / DIN | 13 / 12 / 10 / 9 / 11 |
| Display-Reset | 27 |
| Touch-Reset / Interrupt | 22 / 21 |
| Hintergrundbeleuchtung (HMI_BACKLIGHT_GPIO) | 23 |
| Verstärker-Freigabe (HMI_AMP_GPIO) | 20 |
| Stoppeingang (HMI_HW_STOP_GPIO) | -1 |

**Netzwerk.** Das Modul hat keinen Ethernet-Anschluss (der Schaltplan des Herstellers zeigt keinen), die einzige Verbindung ist daher das WLAN über seinen ESP32-C6. Das Image des Boards `p4` verbindet sich mit dem WLAN, das am Bildschirm (Einstellungen, `Wi-Fi: Einrichten`) oder an der seriellen Konsole (`wifi set "Name" "Passwort"`, `wifi status`, `wifi forget`) angegeben wird. Dieses Image wird gebaut, lief aber nie auf einem Modul. Das Passwort liegt unverschlüsselt im Flash des Bildschirms, nie in `hmi.cfg`.

## 4. Physischer Stopp

Die veröffentlichten Images sind mit `HMI_HW_STOP_GPIO = -1` gebaut: **kein Stopp verdrahtet**, daher verweigert der Bildschirm mit `hw_stop_required = on` (Vorgabe) die Steuerung. Um einen Taster zu lesen, aus dem aktuellen Quellcode bauen:

1. `idf.py set-target esp32p4`, dann `idf.py menuconfig`, Menü `EH3D HMI`: `HMI_HW_STOP_GPIO` setzen. Welcher Stiftleistenpin des Moduls frei ist, ist unbekannt: Schaltplan prüfen.
2. Einen **Öffner (NC)** zwischen diesen Pin und Masse legen (der Pin hat einen Pull-up).
3. `idf.py build`, dann `idf.py -p COM5 flash`.
4. Test: bei geschlossener Schleife quittieren, Draht lösen (sofort Stopp, Bewegungen verweigert), mit offenem Draht neu starten (bleibt gestoppt).

- Releases bis 0.2.1 lesen den Kontakt als **Schließer**; ein Drahtbruch wird dann nicht erkannt. Ab 0.2.2 wird er als Öffner gelesen.
- Bei einem Schließer `hw_stop_normally_open = on` setzen; ein Drahtbruch wird dann nicht erkannt.
- Der Bildschirm ist nicht Teil der Stoppkette: der Taster muss den Antrieb selbst abschalten.

## 5. Flashen

`eh3d-node-hmi-gui-0.2.1-p4-complete.bin` und `eh3d-node-hmi-gui-0.2.1-p4-complete.bin.sha256` aus dem [neuesten Release](https://github.com/JuanenRac/EH3D-NODE-HMI-GUI/releases/latest) in einen Ordner laden (0.2.1 beim Schreiben; die neuesten Namen verwenden).

Den Download in PowerShell prüfen. Beide Werte müssen gleich sein, sonst die Datei nicht verwenden.

```powershell
(Get-FileHash .\eh3d-node-hmi-gui-0.2.1-p4-complete.bin -Algorithm SHA256).Hash.ToLower()
Get-Content .\eh3d-node-hmi-gui-0.2.1-p4-complete.bin.sha256
```

esptool installieren, die Platine mit einem USB-Datenkabel anschließen und den Port im Geräte-Manager suchen (`COM5` ist ein Beispiel). Erscheint der Port nicht: BOOT halten, RESET drücken, BOOT loslassen. `flash_id` muss antworten, bevor geschrieben wird.

```powershell
py -m pip install esptool
py -m esptool --chip esp32p4 -p COM5 flash_id
py -m esptool --chip esp32p4 -p COM5 write_flash 0x0 eh3d-node-hmi-gui-0.2.1-p4-complete.bin
```

Das vollständige Image kommt an die Adresse `0x0`; es löscht, was der Bildschirm gespeichert hatte (nicht die Einstellungspartition bei `0xC20000`). `-app.bin` ist für Updates über ein Netzwerk gedacht, die dieser Bildschirm noch nicht ausführt.

Die `.sig`-Dateien sind die Signaturen der Veröffentlichung. Die Firmware hat keine eigene Update-Funktion und prüft keine davon, das Flashen per Kabel auch nicht, also SHA-256 kontrollieren.

Einstellungen: `hmi.cfg` mit dem SPIFFS-Generator von ESP-IDF in die Einstellungspartition schreiben (ESP-IDF erforderlich; dieser Weg ist nicht erprobt):

```powershell
mkdir cfg
Copy-Item hmi.cfg.example cfg\hmi.cfg
notepad cfg\hmi.cfg
py $env:IDF_PATH\components\spiffs\spiffsgen.py 0x100000 cfg config.bin
py -m esptool --chip esp32p4 -p COM5 write_flash 0xC20000 config.bin
```

Kommentare in `hmi.cfg` stehen in eigenen Zeilen. `config.bin` enthält Token oder Passwort: nicht weitergeben. Ein Modul mit GSL3680-Touch braucht zusätzlich `gsl3680.fw` (mit `python tools/gsl3680_table.py` aus einer nicht mitgelieferten Herstellertabelle erzeugt) auf der Karte oder im Ordner `cfg`.

`machine_kind` auf `cnc`, `laser` oder `pnp` setzen; für eine Bungard-Maschine die Zeilen aus `profiles/bungard.cfg` anfügen.

### HTTPS: das Zertifikat

**Ab der nächsten Version braucht ein `server_host` auf `.local` HTTPS.** Ein Bildschirm, der mit einem solchen Namen ohne TLS eingerichtet ist, spricht nach dem Update nicht mehr mit dem Server, auch seine Stopptaste nicht, bis er den Pin hat (oder eine private Adresse eingetragen ist, oder `server_plain_local = on`). Halten Sie den Hardware-Stopp bereit. Diese Schritte wurden nicht an einem echten Modul erprobt.

1. Auf dem Rechner des Servers, im Ordner von EH3D-SERVER, das Zertifikat erzeugen und den HTTPS-Proxy davorsetzen (Einzelheiten in `docs/DEPLOY.md` von EH3D-SERVER; eigenen Namen und eigene Adresse verwenden). Vor dem Neuladen `/etc/caddy/Caddyfile` mit demselben Namen und derselben Adresse anpassen. Das Skript gibt den **Pin des Schlüssels** (44 Zeichen) aus:

```bash
sudo apt install caddy
sudo sh deploy/eh3d-cert.sh cm5.local 192.0.2.10
sudo cp deploy/Caddyfile.example /etc/caddy/Caddyfile
sudo systemctl reload caddy
```

2. `tls_cert_file = /etc/eh3d-server/eh3d.crt` in `server.cfg` eintragen und den Server neu starten. Die Sicherheitsseite von Studio (Schlüssel) zeigt den Pin ebenfalls.
3. In die `hmi.cfg` des Bildschirms schreiben:

```text
server_host = cm5.local
server_port = 443
server_tls = on
server_pin = <pin>
```

4. `hmi.cfg` mit den Befehlen oben in die Einstellungspartition schreiben (das Abbild ersetzt die ganze Partition: `gsl3680.fw` in denselben Ordner legen, falls das Modul es braucht) und den Bildschirm neu starten.

Eine unbrauchbare Zeile wird unter der oberen Leiste angezeigt. Eine Erneuerung des Zertifikats behält den Schlüssel, der Pin bleibt also gleich.

## 6. Erster Start

1. Das Modul einschalten. Der Bildschirm sollte leuchten; ohne `hmi.cfg` gelten die sicheren Vorgaben.
2. Eine unbrauchbare Zeile in `hmi.cfg` wird unter der oberen Leiste angezeigt.
3. Eine Seite antippen, um den Touch zu prüfen; die Sprache wird in `hmi.cfg` gewählt.
4. Das serielle Log auf Warnungen lesen (115200 Baud). Über welche Buchse es kommt, ist nicht bestätigt.

## 7. Prüfen

- Der Bildschirm leuchtet, zeigt die Firmware-Version und reagiert auf Berührung.
- Mit microSD-Karte werden deren Auftragsdateien aufgelistet.
- Das Log enthält weder `the display does not start` noch `no sound`.
- Ohne verdrahteten Stopp wird jeder Befehl an die Maschine verweigert.
- Die Einstellungsdatei lässt sich am Rechner prüfen, in einer Kopie des Repositorys:

```powershell
python tools/selftest.py --cfg hmi.cfg
```

## 8. Was nicht bekannt ist

- Freie Pins der Modul-Stiftleiste, der Verstärkerpin und die Konsolenbuchse.
- Ob Beleuchtungs- und Touchpins zum Exemplar passen und welcher Touch-Controller verbaut ist.
- Ob das WLAN des Images `p4` funktioniert: mit der Firmware, die der ESP32-C6 mitbringt, und bei gleichzeitig genutzter microSD-Karte.
