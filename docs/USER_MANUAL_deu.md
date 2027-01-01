# EH3D-NODE-HMI-GUI: Benutzerhandbuch

[English](USER_MANUAL.md) · [Español](USER_MANUAL_spa.md) · **Deutsch** · [Français](USER_MANUAL_fra.md) · [Italiano](USER_MANUAL_ita.md) · [日本語](USER_MANUAL_jpn.md) · [中文](USER_MANUAL_zho.md) · [Português](USER_MANUAL_por.md)

**[Anleitung zum Verdrahten und Flashen](WIRING_AND_FLASHING_deu.md)**

Der generische 10,1-Zoll-Touchscreen (Guition JC8012P4A1C, ESP32-P4) für CNC, Laser oder Bestückungsmaschine. Er ist ein Client von EH3D-SERVER mit demselben Code wie der Bungard-Bildschirm; `machine_kind` und Einstellungsprofile bestimmen die Anzeige. Nur eine CNC bekommt Spindel und Sichtprüfung; der Bildschirm zündet nie einen Laser und startet keinen Bestückkopf.

Stand: Regeln am Rechner gegen einen simulierten Server getestet; Abbilder bauen. **Nie auf ein Modul geschrieben oder ausgeführt, nie mit echtem Server oder Maschine verbunden.**

## Verdrahtung

**Alle folgenden Pins und Verbindungen sind die im Code festgelegten. Keine wurde an einer echten Platine geprüft: als unbestätigt behandeln und mit Schaltplan und Messgerät kontrollieren.**

Pins aus dem Demo des Modulherstellers (neue Panel-Variante). Mit der Maschine wird nur ein optionaler Stoppeingang verbunden.

| Signal | GPIO |
|---|---|
| I2C SDA / SCL | 7 / 8 |
| I2S MCLK / SCLK / LRCK / DOUT / DIN | 13 / 12 / 10 / 9 / 11 |
| LCD reset | 27 |
| Touch reset / INT | 22 / 21 |
| Backlight (HMI_BACKLIGHT_GPIO) | 23 |
| Amplifier (HMI_AMP_GPIO) | 20 |
| Stop (HMI_HW_STOP_GPIO) | -1 |

- Stoppeingang: ab Werk ein **Öffner** gegen Masse (Pull-up): Drücken oder Drahtbruch ist ein Stopp. Bei einem Schließer `hw_stop_normally_open = on` setzen; ein Drahtbruch wird dann nicht erkannt. Releases bis 0.2.1 lesen ihn als Schließer; ab 0.2.2 wird er als Öffner gelesen. Der Taster, der den Antrieb abschaltet, muss ein eigener, vom Bildschirm unabhängiger Kreis sein.
- Ein Modul mit GSL3680-Touch braucht eine von Ihnen bereitgestellte Tabelle: mit `python tools/gsl3680_table.py` in `gsl3680.fw` wandeln und auf die Karte oder in die config-Partition legen. Sie wird nicht mitgeliefert.

## Erste Einrichtung

1. Release-Abbild nehmen oder mit `idf.py set-target esp32p4` und `idf.py build` bauen.
2. In menuconfig `HMI_HW_STOP_GPIO` setzen. Mit `hw_stop_required = on` (Vorgabe) und ohne Pin verweigert der Bildschirm die Steuerung.
3. `hmi.cfg.example` als `hmi.cfg` in die Partition `config` schreiben. Kommentare in eigene Zeilen. Das Repository hat kein Werkzeug, das diese Partition schreibt.
4. `server_host` sowie `token` oder `server_user` und `server_password` setzen; für HTTPS `server_tls = on` und `server_pin`. Ein Name auf `.local` braucht HTTPS: siehe [das Zertifikat](WIRING_AND_FLASHING_deu.md).
5. Eine microSD trägt die Auftragsdateien (und optional Stimmen).
6. `machine_kind` (`cnc`, `laser`, `pnp`) setzen und gegebenenfalls ein Profil wie `profiles/bungard.cfg` anhängen.

**Netzwerk.** Das Modul hat keinen Ethernet-Anschluss (der Schaltplan des Herstellers zeigt keinen), die einzige Verbindung ist daher das WLAN über seinen ESP32-C6. Das Image des Boards `p4` verbindet sich mit dem WLAN, das am Bildschirm (Einstellungen, `Wi-Fi: Einrichten`) oder an der seriellen Konsole (`wifi set "Name" "Passwort"`, `wifi status`, `wifi forget`) angegeben wird. Dieses Image wird gebaut, lief aber nie auf einem Modul. Das Passwort liegt unverschlüsselt im Flash des Bildschirms, nie in `hmi.cfg`.

## Bildschirme

| Seite | Bedeutung |
|---|---|
| Maschinen und Stationen | Die Flotte, alle `poll_s` Sekunden vom Server gelesen. |
| Auftrag | Dateien der Karte, die gewählte, Größe gegen den Tisch, Senden als wartender Auftrag. |
| Maschine | Start, Pause, Stopp, Fortschritt; bei CNC auch Auftragskarte, Werkzeugleiste und Handbewegungen. Bei Bestückungsmaschinen auch Kopfknoten, Dosierer und Aktoren, nur lesen. |
| Einstellungen | Sprache, Stimme, Helligkeit, Werte aus `hmi.cfg` und Servereinstellungen (nur lesend, außer freigegeben). |
| Betrachter | Noch eine leere Karte. |

Die obere Leiste zeigt die Verbindung und markiert alte Daten. Bewegung oder Spindelbefehl öffnen eine Bestätigung mit Countdown. Eine unbrauchbare Zeile aus `hmi.cfg` wird unter der Leiste gezeigt.

## Schnittstellen

Der Bildschirm bietet keine API. Er ruft EH3D-SERVER (Port 18200) für Flotte, Aufträge und Stopps auf; unter anderem:

```text
POST /auth/login
POST /work/machines/{id}/jog
GET  /api/v1/settings/contract
GET  /api/v1/settings/values
```

## Einstellungen

Je Zeile `Schlüssel = Wert` in `hmi.cfg`; ein falscher Wert wird gemeldet und die sichere Vorgabe bleibt. `hmi.cfg.example` führt alle Schlüssel und Bereiche auf.

| Schlüssel | Vorgabe | Bedeutung |
|---|---|---|
| `machine_kind` | `cnc` | `cnc`, `laser` oder `pnp`. |
| `language / theme` | `en / forge` | Sprache und Design. |
| `orientation` | `auto` | `auto`, `landscape`, `portrait` (`auto` ist quer, bis es einen Neigungssensor gibt). |
| `brightness_percent / idle_dim_s` | `80 / 120` | Helligkeit und Abdunkeln. |
| `server_host / server_port` | `— / 18200` | Der Server; leer: nichts wird gesteuert. Ohne TLS nur eine private Adresse; ein `.local`-Name braucht TLS. |
| `server_tls / server_pin` | `off / —` | HTTPS mit festgelegtem öffentlichem Schlüssel. |
| `server_plain_local` | `off` | On: Klartext-HTTP zu einem `.local`-Namen (das Token läuft unverschlüsselt). |
| `server_machine` | — | Maschine des Servers. |
| `token` | — | Token, nur schreibbar. |
| `server_user / server_password` | — | Anmeldung als Anwendung `hmi`. Ist der zweite Schritt aktiv, fragt der Bildschirm den sechsstelligen Code auf einem Ziffernfeld ab (nicht an einer Station mit `login_without_code`; ein Wiederherstellungscode lässt sich dort nicht eingeben). |
| `server_station_key` | — | Stationsschlüssel, damit ein Start als an der Maschine gilt. |
| `confirm_moves / confirm_timeout_ms` | `on / 8000` | Bestätigung von Bewegungen und Spindel. |
| `jog_max_mm` | `20` | Längster Jog, mm. |
| `jog_send` | `off` | Handbewegungen an den Server senden. |
| `spindle_max_rpm / spindle_rpm / spindle_over` | `24000 / 12000 / clip` | Höchstdrehzahl (0: nie), gewünschte, `clip` oder `refuse`. |
| `drill_format` | `ask` | Format für Bohrdateien ohne Angabe. |
| `hw_stop_required` | `on` | Verdrahteten Stoppeingang verlangen. |
| `hw_stop_gpio` | `-1` | GPIO des Stopptasters (2..5, 28..33, 46..53); `-1`: der beim Bauen des Images gewählte Pin. Die Liste der Pins ist nicht bestätigt: an einer Platine mit dem Schaltplan des Moduls prüfen. |
| `hw_stop_normally_open` | `off` | Stopptaster als Schließer statt als Öffner. |
| `link_idle_ms / stale_after_s` | `3000 / 15` | Verbindungsleerlauf und Datenalter. |
| `stop_retries / stop_retry_ms` | `10 / 1000` | Wiederholungen eines nicht angekommenen Stopps. |
| `settings_write / settings_write_keys` | `off / —` | Servereinstellungen ändern erlauben (Administrator). |
| `voice_alerts / voice_orders / voice_confirm` | `on / off / off` | Ansagen, Sprachbefehle, gesprochenes Ja. |
| `jog_block_running / jog_limits / jog_safe_z` | `on / on / on` | Keine Bewegung während eines Auftrags, Grenzen, erst Z heben. |
| `jog_board_z_mm` | `0` | Tiefe der Platte unter Nullpunkt; 0: Z wird nicht von Hand bewegt. |
| `rack_places / rack_check` | `1-14 / on` | Plätze des Werkzeugwechslers und Prüfung. |
| `table_width_mm / table_depth_mm` | `0 / 0` | Größe des Tisches; 0: die des Servers. |
| `server_timeout_s / server_retries` | `15 / 2` | Zeit eines Versuchs und Versuche nach Netzfehler. |
| `tool_bar / rack_chain / stage_window` | `on / on / on` | Auftragskarte, Verkettung der Leiste, Fenster zwischen den Programmen. |
| `clock_utc_offset_min` | `0` | Minuten ab UTC der Endzeit. |
| `volume_percent` | `60` | Lautstärke der Hinweise. |
| `sound_finish / sound_tool_change / sound_stage` | `off / off / off` | Hinweise: Auftragsende, Werkzeugwechsel, Bohrende. |
| `sound_check_ok / sound_check_bad` | `off / off` | Hinweise der Sichtprüfung. |
| `jog_steps / jog_step / jog_continuous` | `0.01, 0.1, 1, 10, 50 / 1 / off` | Schritte der Handbewegung, der erste, gehaltener Pfeil. |
| `jog_speed_slow / jog_speed_medium / jog_speed_fast / jog_speed` | `300 / 1200 / 3000 / medium` | Geschwindigkeiten der Handbewegung, mm/min. |
| `jog_chunk_mm / jog_clearance_mm / jog_below_board_mm` | `2 / 5 / 0` | Teilstrecke bei gehaltenem Pfeil, Höhe über der Platine, Tiefe darunter (mm). |
| `settings_contract / settings_poll_s` | `on / 600` | Einstellungen des Servers lesen. |
| `settings_values / settings_values_poll_s / settings_block_running` | `on / 30 / on` | Leichte Ansicht davon; keine Änderung während eines Auftrags. |
| `theme`, `idle_dim_s`, `link_idle_ms`, `voice_alerts`, `mic_gain_percent`, `server_mdns` | — | Werden gelesen, **wirken aber noch nicht**: der Bildschirm dunkelt nicht ab. |

## Sicherheit und Stoppverhalten

- Stopp, Pause und Information passieren immer. Ein Stopp von Bildschirm, Stimme oder Eingang rastet ein, bis Sie bei gelöstem Taster quittieren.
- Der Stopp hat eine eigene Task und wird wiederholt (`stop_retries`); kommt er nicht an, zeigt der Bildschirm das. **Ein Stopp über das Netz kann scheitern: Hardwaretaster benutzen.**
- Was der Bildschirm zu einem Stopp sagt, ist die Antwort des Servers: gesendet, nichts zu stoppen, abgelehnt oder nicht zugestellt. Eine angenommene Anfrage beweist nicht, dass die Maschine steht. Eine rote Zeile bleibt, solange kein Stopp sicher angekommen ist.
- Ein Stopp verwirft auch die Aufträge, die im Bildschirm warteten: ein Start, eine Fortsetzung oder ein «Werkzeug gewechselt», die davor gegeben und noch nicht gesendet wurden (die Verbindung war belegt), werden nicht gesendet, und der Bildschirm sagt es. War einer davon schon unterwegs, wird der Stopp danach erneut gesendet.
- Eine Verbindung ohne TLS (`server_tls = off`, ab Werk) hat oben ein festes Zeichen, ein Auge und `HTTP`: Token und Passwort laufen unverschlüsselt durch das lokale Netz.
- Die Einstellungen zeigen unter der Version den freien Speicher des Bildschirms; er wird bei jedem Öffnen der Seite neu gelesen.
- Eine Maschine, die laut Server nur ein Modell ist (es bewegt sich nichts Echtes), setzt oben ein einziges Zeichen, ein `S`, solange sie die Maschine dieses Bildschirms ist.
- Bewegungen und Spindel brauchen Bestätigung; Sprachbefehle immer, und sie sind ab Werk aus.
- Ohne verdrahteten Stoppeingang (mit `hw_stop_required`) wird nichts gesteuert.
- Ein gehaltener Pfeil wird nie gesendet; scheitert eine Bewegung teilweise, vergisst der Bildschirm die Position.
- Servereinstellungen nur mit `settings_write`, gelistetem Schlüssel und Administrator; nie per Stimme.
- **Dieser Bildschirm ist kein Sicherheitssystem.**

## Fehlercodes

Gründe, aus denen der Bildschirm einen Befehl ablehnt (übersetzt angezeigt):

| Code | Bedeutung |
|---|---|
| `HardwareStop` | Stopp gedrückt oder nicht quittiert. |
| `NoHardwareStop` | Kein Stoppeingang verdrahtet. |
| `NotArmed` | Maschine nicht scharf. |
| `VoiceOrdersOff` | Sprachbefehle aus. |
| `SpindleDisabled` | `spindle_max_rpm = 0`. |
| `NoSpindleHere` | Diese Maschinenart hat keine Spindel. |
| `SpindleTooFast` | Über der Spindelgrenze und `spindle_over = refuse`. |
| `JobRunning` | Ein Auftrag läuft: keine Handbewegung. |

Eine Ablehnung des Servers erscheint in Ihrer Sprache, wenn der Code bekannt ist; ein Problem in `hmi.cfg` nennt Zeile, Schlüssel und Grund.

## Fehlersuche

| Symptom | Was prüfen oder tun |
|---|---|
| Bild, aber kein Touch. | GSL3680 ohne `gsl3680.fw`; Protokoll lesen. Tabelle eines anderen Panels gibt falsche Positionen. |
| Keine Verbindung. | Prüfen, was die WLAN-Zeile der Einstellungen sagt (siehe Erste Einrichtung); dann `server_host`, Port, Regel für lokale Adresse, Pin. |
| Jede Bewegung abgelehnt. | Grund lesen: meist fehlt der Stopp-Pin oder das Scharfschalten. |
| Einstellung scheint ignoriert. | Zeile unter der Leiste lesen; kein `#`-Kommentar hinter einem Wert. |
| Servereinstellungen nur lesbar. | Administrator mit `admin:policy` und `settings_write` hier und am Server nötig. |
| Bohrdatei abgelehnt. | `drill_format` setzen; die Datei nennt kein Zahlenformat. |
| Daten als alt markiert. | Der Server hat seit `stale_after_s` nichts geliefert; prüfen. |

## Grenzen

- Dateien von der Karte höchstens 512 KB.
- Spracherkennung und Lautsprecherpfad fehlen in der Firmware.
- Direkte Verbindung zum Maschinenknoten und Spindelbefehle sind nicht geschrieben.
- Kein Neigungssensor; Betrachter leer.
- Das WLAN des Images wurde an keinem Modul erprobt, und Ethernet gibt es nicht.
- Dass dieser Bildschirm mit `profiles/bungard.cfg` den Bungard-Bildschirm ersetzt, wurde an keinem Panel erprobt.

## Nicht an Hardware erprobt

Anzeige, Touch, Ton, Karte, Stoppeingang, Netz, Serververbindung, Update und Rückfall: nichts lief auf einem Modul.

HARDWARE_CHECKLIST.md befolgen; `python tools/selftest.py` prüft `hmi.cfg` ganz ohne Hardware.
