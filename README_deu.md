<!-- =============================================================================
EH3D-NODE-HMI-GUI
Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
GPL-3.0-or-later - see LICENSE
============================================================================= -->

<p align="center">
  <img src="images/EH3D_BANNER.svg" alt="EH3D-NODE-HMI-GUI banner" width="100%">
</p>

# 🖥️ EH3D-NODE-HMI-GUI

<p align="center"><a href="README.md">🇺🇸 English</a> | <a href="README_spa.md">🇪🇸 Español</a> | <a href="README_fra.md">🇫🇷 Français</a> | <a href="README_ita.md">🇮🇹 Italiano</a> | 🇩🇪 <b>Deutsch</b> | <a href="README_zho.md">🇨🇳 中文</a> | <a href="README_jpn.md">🇯🇵 日本語</a> | <a href="README_por.md">🇵🇹 Português</a></p>

### Ein 10,1-Zoll-Touchscreen mit ESP32-P4, der eine CNC-Maschine, einen Laser oder eine Pick-and-Place-Maschine allein steuert: die Bildschirme und der Ablauf der Desktop-Programme in acht Sprachen, gesprochene Hinweise und Befehle und ein Hardware-Stopp, der nicht über den Bildschirm läuft.

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL%203.0--or--later-blue.svg" alt="GPL 3.0 or later">
  <img src="https://img.shields.io/badge/Stack-C%2B%2B17%20%2B%20ESP--IDF-00599C.svg" alt="C++17 and ESP-IDF">
  <img src="https://img.shields.io/badge/Languages-8-00E5FF.svg" alt="Languages">
  <img src="https://img.shields.io/badge/Version-0.2.6-0f6cbd.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-scaffolding-FFB020.svg" alt="Maturity">
</p>

---

**Ehrlichkeitscheck - was heute läuft:** Die Regeln des Bildschirms sind in C++17 geschrieben und auf einem Computer getestet: die Einstellungsdatei mit sicheren Standardwerten, das Tor, das jede Bewegung und jeder Spindelbefehl passieren muss (eine Bestätigung auf dem Bildschirm, die Hardware-Stopp-Sperre, die scharfe Verbindung), die gesprochenen Befehle und Hinweise in acht Sprachen, die Bildschirmtexte, die Hoch- und Querformat-Layouts, die Dateien der microSD-Karte und der Client von EH3D-SERVER (die Anfragen, das Lesen der Flotte und der Ablauf eines Auftrags von einer Datei der Karte bis zu seinem Ende). Die ESP-IDF-Firmware mit den LVGL-Bildschirmen ist für das Modul Guition JC8012P4A1C geschrieben und ihre Abbilder werden in GitHub Actions gebaut und mit jeder Version veröffentlicht, **sie wurde aber weder geflasht noch auf einem Modul ausgeführt**; sie hat nie mit einem echten Server gesprochen, und die Bewegungen der Maschine selbst (Tippen, Referenz) gehen nur mit dem Schalter `jog_send` (standardmäßig aus) an den Server; die direkte Verbindung zum Knoten ist noch nicht geschrieben.

---

> **Sicherheitsstatus (Safety und IT-Sicherheit):** Dies ist kein Sicherheitssystem. Der Stopp, der Menschen und Maschine schützt, ist ein Hardware-Taster, der den Antrieb von selbst abschaltet und getrennt von diesem Bildschirm verdrahtet ist; der Bildschirm liest ihn nur, zeigt ihn an und bewegt nichts, solange er gedrückt oder nicht quittiert ist. Eine Bewegung oder ein Spindelbefehl verlangt eine Bestätigung auf dem Bildschirm, ein gesprochener Befehl immer, und gesprochene Befehle sind aus, bis der Bediener sie einschaltet. Benutze diesen Bildschirm nicht zum Betrieb einer Maschine, bevor die ganze Kette an einer echten erprobt wurde. Das Projekt ist unabhängig: Es wird nicht von Bungard Elektronik oder Guition hergestellt, unterstützt oder gebilligt, und Produktnamen erscheinen nur, um zu sagen, mit welchen Maschinen und Modulen es arbeiten soll.

## 📋 Auf einen Blick

| | |
|---|---|
| Version | `0.2.6` |
| Reifegrad | Gerüst |
| Tests | 18 Host-Testprogramme (381034 Prüfungen gezählt) |
| Technologie-Stack | C++17, ESP-IDF 5.5, LVGL 9, ESP32-P4 |
| Auf echter Hardware | Nein: die Firmware wurde weder geflasht noch auf einem Modul ausgeführt, und nichts wurde an eine Maschine angeschlossen |

**Springe zu:** [Überblick](#-überblick) · [Architektur](#-architektur) · [Schnellstart](#-schnellstart) · [Tests](#-tests) · [Struktur](#-struktur-des-repositorys) · [Verwandte](#-verwandte-projekte)

## 🚦 Projektstatus

Jede Zeile ist ein Teil dieses Repositorys, und die Ampel sagt, wie weit er heute ist. Sie beruht auf dem, was das Repository zeigen kann (Tests, Builds, Läufe), nicht auf dem, was geplant ist.

🟢 Fertig und überprüft · 🟡 Funktioniert, mit bekannten Grenzen · 🟠 Teilweise fertig oder noch nicht überprüft · 🔴 Nicht gemacht oder funktioniert nicht

| Bereich | Stand | Was das hier bedeutet |
|---|---|---|
| Software | 🟠 | Das ESP-IDF-Projekt (ESP32-P4, LVGL 9, die Einstellungsdatei in einer eigenen Partition) ist geschrieben und die veröffentlichten Versionen enthalten seine Abbilder; keines wurde auf ein Modul geflasht. |
| Tests | 🟡 | 18 Host-Testprogramme bestehen (`ctest`): 381034 Prüfungen zu Einstellungsdatei, Tor, gesprochenen Befehlen und Hinweisen, den Tastaturen, den aufgenommenen Hinweisen, dem Server-Client und den Bildschirmtexten in acht Sprachen. |
| Sicherheitsregeln | 🟡 | Jede Bewegung und jeder Spindelbefehl läuft durch das Tor: Bestätigung auf dem Bildschirm, Hardware-Stopp-Sperre, die bei losgelassenem Taster nur eine Quittung auf dem Bildschirm löst, keine Bewegung bei nicht scharfer Verbindung. Durch Tests gedeckt; nie mit einem echten Stopp-Taster erprobt. |
| Sprache | 🟡 | Gesprochene Befehle und Hinweise werden in acht Sprachen erkannt und formuliert und als Text getestet; es wurde kein Mikrofon und kein Lautsprecher benutzt. |
| Bildschirme | 🟠 | Die Bildschirme Maschine, Auftrag (microSD), Maschinen und Stationen und Einstellungen sind geschrieben, im Quer- und im Hochformat, im Aussehen des Desktop-Programms; der Reiter Ansicht ist noch eine leere Karte. Es gibt nur eine Zeichnung des Layouts, keine Aufnahme eines Moduls. |
| Echte Hardware | 🔴 | Kein Modul hat diese Firmware ausgeführt, ihr Client von EH3D-SERVER ist nur auf einem Computer getestet, und nichts wurde an eine Maschine angeschlossen. |
| Dokumentation | 🟡 | README in acht Sprachen, die Einstellungsreferenz und die Hardware-Hinweise. |
| Server und Karte | 🟡 | Die Dateien der microSD-Karte (Liste, sichere Namen, Arten), die Anfragen an EH3D-SERVER, das Lesen der Flotte und der Ablauf eines Auftrags (bereit senden, über das Tor starten, verfolgen, den Werkzeugwechsel beantworten) sind auf einem Computer mit aufgeschriebenen Serverantworten getestet; die Sockets und der Kartentreiber liefen nie auf einem Modul. |

## 🎯 Überblick

* Das **Tor**: jede Bewegung und jeder Spindelbefehl, per Touch oder Sprache, läuft über eine Stelle, die entscheidet, ob sie ausgeführt, bestätigt oder mit Begründung abgelehnt wird; ein Stopp geht immer durch.
* Die **Einstellungsdatei** `hmi.cfg`: jeder abgestimmte Wert (Sprache, Helligkeit, der Server, die Sicherheitsschalter, die Sprache) ist eine Zeile einer Datei in einer eigenen Partition, nie eine Zahl im Code; ein Wert außerhalb des Bereichs wird gemeldet und der sichere Standard bleibt.
* Die **Sprache**: gesprochene Hinweise (Auftrag fertig, Werkzeugwechsel, Fehler, Verbindung verloren, Hardware-Stopp) und eine kurze feste Liste gesprochener Befehle in acht Sprachen; Befehle, die nur anhalten, werden auch in einem Satz verstanden, die zum Bewegen oder Drehen müssen vollständig gesagt werden und verlangen immer eine Bestätigung.
* Die **Bildschirme**: die Maschine (Tippen, Referenz, Spindel, Start, Stopp), der Auftrag, die Ansicht, die Maschinen und Stationen des Servers und die Einstellungen, in der Reihenfolge und mit den Namen des Desktop-Programms; der Stopp-Knopf ist immer oben.
* Die **Platine gegen den Tisch** und das **Ende eines Auftrags**: Wählt man auf der Karte eine Bohr- oder Fräsdatei, wird die Größe ihres Rahmens mit dem Tisch der Maschine verglichen (der Verfahrweg, den der Server meldet, abzüglich des Versatzes, oder `table_width_mm` und `table_depth_mm` aus `hmi.cfg`); eine Platine, die weder liegend noch gedreht passt, wird auf der Auftragsseite mit ihrer Größe und dem Überstand gemeldet, der Auftrag bleibt erlaubt (der Server lehnt ab, was außerhalb des Tisches liegt). Ein abgebrochener oder fehlgeschlagener Auftrag wird als solcher mit dem Grund des Servers gezeigt, nie für beendet gehalten (kein Endsignal) und bleibt erhalten, um ab den fertigen Bohrungen fortzufahren; was der Server zu einem Auftrag vermerkt, der mehr verlangt, als die Spindel gibt, wird beim Erstellen angezeigt.
* Das **Modul**: das Guition JC8012P4A1C (ESP32-P4 mit 32 MB externem RAM, 10,1-Zoll-MIPI-DSI-Touchdisplay mit 800x1280, ein ESP32-C6 für WLAN, der Codec ES8311 mit Lautsprecherverstärker und der Mikrofoneingang ES7210). Das Panel der Einheit ist das neue.
* **Hoch- oder Querformat:** die Einstellung `orientation` (`auto`, `landscape`, `portrait`) dreht das Bild des Panels: im Querformat (1280 x 800) stehen Auftrag, Draufsicht und Tipp-Pad in drei Spalten über der Positionsleiste, im Hochformat (800 x 1280) sind sie gestapelt; die Berührung trifft in beiden dort, wo der Bildschirm berührt wird.
* **microSD und Server als ein Ablauf:** die Karte listet die Bohr- und Fräsdateien; der Bildschirm sendet die gewählte Datei als bereit wartenden Auftrag an EH3D-SERVER, der Bediener startet ihn über das Tor, und Fortschritt, Halte für den Werkzeugwechsel und das Ende kommen in Echtzeit aus der Flotte zurück, wie bei den Desktop-Programmen und dem Knoten. Die Antwort des Servers zu jedem Auftrag wird auf der Karte gespeichert.
* **Die Werkzeuge der Datei und die Spindel:** Wählt man eine Datei, zeigt die Auftragsseite, was sie enthält (die Werkzeuge, ihren Durchmesser und wie viele Bohrungen oder Fräsungen jedes hat), und einen Chip je Werkzeug: Ein Tippen schaltet es aus oder ein, und der Auftrag geht ohne es an den Server (`skip_tools`); sind alle Werkzeuge aus, wird nichts gesendet. Außerdem zeigt sie die Spindel der Maschine (`original` oder `vfd`) mit ihren Drehzahlen, wie der Server sie meldet. Geschrieben und auf einem Computer getestet (`core/job_tools.hpp`); auf einem Modul nicht gesehen.
* **Das Tor hält sich an die Spindel:** Ein Spindelbefehl trägt die Drehzahl, die er verlangt (`spindle_rpm`, was die Spindeltaste anfordert), und das Tor lässt ihn nie über den kleineren Wert von `spindle_max_rpm` und der Höchstdrehzahl der Spindel der Maschine, wie der Server sie meldet, hinaus. Mit `spindle_over = clip` (Standard) wird ein Befehl mit mehr auf diese Drehzahl gekürzt und der Bildschirm sagt es; mit `refuse` wird er mit Begründung abgelehnt. Die Bestätigung zeigt die Drehzahl, die die Spindel wirklich bekommt. Geschrieben und auf dem Rechner getestet; nicht auf einem Modul gesehen.
* **Ein gestoppter Auftrag macht weiter:** Verlässt ein Auftrag die Maschine, fragt der Bildschirm den Server, wie er endete; ein abgebrochener oder fehlgeschlagener wird als gestoppt gezeigt, mit den Bohrungen (Fräsungen), die er geschafft hat, und eine Taste sendet dieselbe Datei erneut mit `skip` gleich der bereits erledigten Zahl, sodass nur der Rest gebohrt oder gefräst wird. Abgeschaltete Werkzeuge bleiben aus und der Start geht wie jeder andere durch das Tor. Geschrieben und auf dem Rechner getestet; nicht auf einem Modul gesehen. Antwortet der Server auf `resume-from` (er behält die Anfrage jedes Auftrags), verlangt der Bildschirm von ihm den neuen Auftrag, statt die Datei erneut zu senden; so macht ein Auftrag auch nach einem Neustart des Bildschirms ohne Datei weiter. Der neue Auftrag wird nur bereitgestellt, die Seite nennt den Auftrag, von dem er fortfährt, und der Bediener startet ihn über das Tor. Ein älterer Server (ohne diese Route) bekommt wie bisher die Datei, die der Bildschirm behält.
* **Erst bohren, dann fräsen:** Eine Bohrdatei und eine Frässdatei, nacheinander gewählt, sind zwei Programme eines Auftrags: Meldet der Server das Bohren als erledigt, wird das Fräsen angelegt und wartet darauf, dass der Bediener es nach dem Werkzeugwechsel startet; die Auftragsseite nennt das nächste Programm. Geschrieben und auf dem Rechner getestet; nicht auf einem Modul gesehen.

## 🧩 Rolle in EH3D

EH3D-NODE-HMI-GUI ist der eigene Bildschirm des Bedieners für eine CNC-Maschine, einen Laser oder eine Pick-and-Place-Maschine (dieselbe Hardware wie EH3D-NODE-BUNGARD-HMI): Er ersetzt den PC neben der Maschine und ist ein weiterer Client von EH3D-SERVER, wie EH3D-DRILLPRO, EH3D-ROUTEPRO und EH3D-BUNGARD-GUI. Ein Auftrag, den der Bildschirm von der microSD-Karte sendet, wird vom Server geplant und ist im selben Moment in den Desktop-Programmen; ein von einem Desktop-Programm gestarteter Auftrag zeigt hier seinen Fortschritt; der Server führt ihn über den Knoten der Maschine an der Maschine aus. Die direkten Bewegungen des Bildschirms (Tippen, Referenz) werden denselben Knoten nutzen, und diese Verbindung ist noch nicht geschrieben.

## 🏛️ Architektur

<p align="center">
  <img src="images/architecture.svg" alt="Architektur von EH3D-NODE-HMI-GUI: wer es nutzt, was es enthält und wovon es abhängt" width="100%">
</p>

Wie die Teile dieses Repositorys zusammenpassen: wer mit ihm spricht, was es enthält und wovon es abhängt. Das Bild wird aus `docs/architecture.json` gezeichnet und gegen den Code geprüft.

## 🖼️ Screenshots

<p align="center">
  <img src="images/screenshots/screen-machine.png" alt="machine screen lying down" width="100%">
</p>

<p align="center"><em>Der Maschinenbildschirm im Querformat, auf Englisch: der Auftrag, die Draufsicht und das Tipp-Pad in drei Spalten, die Position und der Stopp-Knopf in der Leiste. Eine Zeichnung des Layouts aus den Texten der Firmware, keine Aufnahme eines Moduls.</em></p>

<p align="center">
  <img src="images/screenshots/screen-portrait.png" alt="machine screen standing up" width="40%">
</p>

<p align="center"><em>Derselbe Bildschirm im Hochformat, auf Deutsch: die Karten sind gestapelt und die Positionsleiste bleibt unten.</em></p>

<p align="center">
  <img src="images/screenshots/screen-card.png" alt="files of the microSD card" width="100%">
</p>

<p align="center"><em>Die Auftragsseite (hier auf Italienisch): die Bohr- und Fräsdateien der microSD-Karte, die gewählte Datei und der Knopf, der sie als bereit wartenden Auftrag an den Server sendet.</em></p>

<p align="center">
  <img src="images/screenshots/screen-fleet.png" alt="machines and stations" width="100%">
</p>

<p align="center"><em>Maschinen und Stationen (hier auf Portugiesisch): alle Maschinen des Servers nach Station, mit Zustand und Fortschritt ihres Auftrags, so wie die Desktop-Programme sie sehen.</em></p>

<p align="center">
  <img src="images/screenshots/screen-confirm.png" alt="confirmation of a move" width="100%">
</p>

<p align="center"><em>Eine Bewegung verlangt eine Bestätigung, bevor etwas geschieht (hier auf Spanisch).</em></p>

<p align="center">
  <img src="images/screenshots/screen-stop.png" alt="hardware stop pressed" width="100%">
</p>

<p align="center"><em>Der Hardware-Stopp ist gedrückt: Der Bildschirm sagt es, dimmt die Knöpfe, die bewegen, und bewegt nichts, bis das Lösen quittiert ist (hier auf Japanisch).</em></p>

## ✨ Funktionen

* **Ein Stopp, den man nicht vergessen kann:** Der Stopp-Knopf ist immer oben und funktioniert immer; der Hardware-Stopp rastet ein, und nur eine Quittung auf dem Bildschirm bei losgelassenem Taster löst ihn.
* **Der Stopp eines Lasers meldet, wenn er nicht angekommen ist:** mit `machine_kind = laser` sendet der Stopp-Knopf den Nothalt des Servers für die Maschine (`POST /work/machines/{id}/emergency-stop`, mit oder ohne Auftrag) und behält das Abbrechen des Auftrags als Rückfall für einen Server vor dieser Route; sagt die Antwort, dass der Stopp die Steuerung der Maschine nicht erreicht hat (`controller.sent` ist false), bleibt eine rote Zeile auf dem Bildschirm, in den acht Sprachen, bis ein Stopp ankommt, und der Stopp wird erneut versucht. Auf einem Rechner geschrieben und getestet; nicht auf einem Modul gesehen.
* **Der Stopp einer CNC des Plugins `cnc`:** eine solche Maschine hat auf dem Server keinen Maschinenstopp, deshalb sendet die Stopptaste ihren Not-Halt (`POST /work/machines/{id}/emergency-stop`): der Auftrag endet und die Maschine bleibt verriegelt, bis ein Administrator sie freigibt. Vor dem ersten Lesen der Flotte sendet der Bildschirm beide Stopps.
* **Die Leiste zeigt, wo eine CNC-Maschine steht, nur lesend:** mit `machine_kind = cnc` liest der Bildschirm bei jeder Abfrage der Flotte `GET /work/machines/{id}/position` von `server_machine` und zeigt die Werkstückposition X, Y, Z in mm. Darüber wird nichts bewegt. Striche statt einer alten Zahl, wenn die Antwort fehlt, unvollständig ist oder die Daten alt sind; ein Server, der ablehnt, wird nur ab und zu gefragt. Auf einem Rechner geschrieben und getestet; nicht auf einem Modul und nicht mit einem echten Server gesehen.
* **Pause, Fortsetzen und Werkzeugwechsel:** Die Pause-Taste hält den Auftrag auf dem Server an (sie bricht ihn nie ab), und eine Taste lässt ihn weiterlaufen; bei einem Werkzeugwechsel beantwortet eine Taste ihn, sobald das Werkzeug gewechselt ist. Ein Bohr- oder Fräsauftrag hält am Ende der laufenden Bohrung oder des laufenden Wegs und wartet mit freiem Kopf; Fortsetzen lässt ihn weiterlaufen und fragt bei stehender Spindel zweimal, jedes Mal mit eigenem Satz. Der Stopp wird von einer eigenen Task gesendet, an den Auftrag, den der Server auf der Maschine zeigt (auch einen vom Desktop gestarteten), mit drei Versuchen und kurzer Wartezeit; auch das Drücken des Hardware-Stopps sendet ihn; kann er nicht gesendet werden, sagt es der Bildschirm. Auf einem Computer geschrieben und getestet; die Firmware lief nie auf einem Modul.
* **G-Code-Programme von der Karte:** Eine Datei `.nc`, `.gcode` oder `.tap` wird als eigener G-Code-Auftrag (nie mit einem Bohr- oder Fräsauftrag gepaart) an EH3D-SERVER gesendet und wartet bereit; der Bediener startet ihn über das Gate, kann ihn pausieren und fortsetzen (der Server hält G-Code-Aufträge an), und ein gestoppter läuft über den Server ab den bereits erledigten Zeilen weiter. Der Server prüft das Programm gegen die Maschine und lehnt es mit seinem Grund ab, wenn die Maschine kein G-Code annimmt. Auf einem Computer geschrieben und getestet; die Firmware lief nie auf einem Modul. Solange ein fortgesetzter Auftrag vor seiner ersten Bewegung wartet, sagt der Bildschirm, dass beim Weiterlaufen die Maschine zur Haltestelle zurückfährt und die Spindel startet, die das Programm eingeschaltet hatte; setzt der Server nicht selbst fort, zeigt der Bildschirm seinen Grund.
* **Die Leiste des Werkzeugwechslers (Regeln und Prüfungen):** An einer Maschine, deren Modell ATC nennt, bekommt jedes Werkzeug des Auftrags einen Platz in der Leiste (1 bis 14, die kleinen Bohrer zuerst); der Start wird mit einem Satz abgelehnt, solange ein Werkzeug keinen Platz hat, ein Platz nicht definiert ist oder zwei Werkzeuge sich einen teilen (`rack_check`); die Anfrage des Auftrags trägt die Plätze und die Verkettung von Bohren und Fräsen (`request_version` 2, `rack_chain`; ein Server, der sie ablehnt, bekommt den Auftrag erneut ohne sie); und ein Bohren, auf das noch ein Fräsen folgt, ist eine eigene Etappe mit eigener Meldung (`sound_stage`) und einer Zeile, die sagt, dass das Fräsen als Nächstes kommt (`stage_window`), nicht das Ende des Auftrags. Das Fenster, um die Plätze von Hand zu wählen, gibt es auf diesem Bildschirm noch nicht.
* **Bestätigung vor der Bewegung:** Eine Bewegung oder ein Spindelbefehl zeigt, was sie tun wird, und wartet mit Zeitlimit auf eine Berührung; eine neue Anfrage oder eine verlorene Verbindung verwirft sie.
* **Acht Sprachen, auch per Sprache:** Englisch, Spanisch, Italienisch, Deutsch, Französisch, europäisches Portugiesisch, Chinesisch und Japanisch auf den Bildschirmen, in den gesprochenen Hinweisen und in den gesprochenen Befehlen.
* **Standardmäßig sicher:** Jeder Sicherheitsschalter hat seine Einstellung und beginnt in der vorsichtigen Stellung: gesprochene Befehle aus, gesprochene Bestätigung aus, Bestätigung an, Hardware-Stopp erforderlich.
* **Die passende Tastatur für jede Einstellung:** eine Zahl wird auf einem Zahlenblock getippt, der Bereich und Nachkommastellen dieser Einstellung kennt (die Pfeile verschieben um eine Einheit, ein Wert außerhalb des Bereichs wird nicht angenommen); ein Text, etwa die Adresse des Servers oder das Token, auf einer vollen Tastatur mit den Tasten der gewählten Sprache (Umlaute, Akzente, Tilde, Cedille), mit Umschalten für einen Buchstaben und einer Symbolebene; Schalter und Listen brauchen keine Tastatur.
* **Tasten mit Symbol:** das Jog-Feld, Referenzfahrt, Spindel, Pause, Start, Stopp und die Antworten auf eine Frage nutzen Symbole und den Buchstaben der Achse statt Wörter, in den Farben des Desktop-Programms (grün zum Starten, blau für Pause, rot zum Stoppen).
* **Aufgenommene Hinweise:** das Auftragsende und die Werkzeuganforderung können von einer aufgenommenen Stimme gesagt werden, in der eingestellten Sprache und dem Geschlecht (`sound_finish = voice:es:f`), aus dem Ordner `voices` der Karte; die Aufnahmen sind die von EH3D-BUNGARD-GUI. Der Lautsprecher ist in der Firmware noch nicht angeschlossen.
* **Der Auftrag wird nach einem Neustart wieder verfolgt:** sobald der Bediener einen Auftrag startet, merkt sich der Bildschirm im Flash, welcher es ist (seine ID, die Maschine, sein Name); nach einem Stromausfall oder Neustart verfolgt er denselben Auftrag, die nächste Abfrage des Servers sagt, ob er noch läuft, an einem Werkzeugwechsel wartet oder zu Ende ist, und die Abbrechen-Taste lässt ihn los. Der Auftrag selbst lebt im Server. Auf einem Computer geschrieben und getestet; die Firmware lief nie auf einem Modul.
* **Die Art der Maschine:** `machine_kind` in der Einstellungsdatei (`cnc`, `laser` oder `pnp`) bestimmt, was der Bildschirm befehlen darf. Nur eine CNC-Maschine bekommt die Spindeltaste, und die Schranke lehnt einen Spindelbefehl an einem Laser oder einer Pick-and-Place-Maschine ab, was die anderen Einstellungen auch sagen: Der Bildschirm löst nie einen Laser aus und startet nie von selbst einen Pick-and-Place-Kopf.
* **Der Kopf einer Bestückungsmaschine, nur lesen:** mit `machine_kind = pnp` und einer `server_machine` zeigt die Maschinenseite den Zustand des Kopfknotens und, solange EH3D-SERVER `pnp_head_outputs_enabled` hat, den Zustand des Pastendosierers und die Prozentwerte der Aktoren. Der Bildschirm hat keine Taste, die sie schaltet. Nur auf einem Computer getestet.
* **Acht Sprachen auf dem Bildschirm:** Die Texte der Bildschirme (die Reiter, die Schaltflächen, die Ablehnungen des Gates und, an einer CNC-Maschine, die gesamte Qualitätsprüfung) sind auf Englisch, Spanisch, Italienisch, Deutsch, Französisch, Portugiesisch (Portugal), Chinesisch und Japanisch in den Tabellen der Header geschrieben, mit Schriften nur für die Zeichen, die der Bildschirm zeichnen kann; die Sprache wird in einer scrollbaren Liste in den Einstellungen gewählt. Die gesprochenen Hinweise und Befehle gibt es in denselben acht. Diese Texte und Schriften wurden nur auf einem Computer getestet, nicht auf dem echten Bildschirm.
* **Der Bildschirm sagt, was falsch und was veraltet ist:** Eine Zeile von `hmi.cfg`, die nicht verwendet werden kann, erscheint unter der oberen Leiste (welche Zeile, welcher Schlüssel, warum), statt stillschweigend ignoriert zu werden, und der Server wird beim Start geprüft (ein klarer Hinweis, wenn er auf seinem Port nicht antwortet, standardmäßig `18200`). Die obere Leiste zeigt verbunden, keine Verbindung oder anderer Server und markiert das Gezeigte als alt, wenn der Server es seit `stale_after_s` Sekunden nicht aktualisiert hat. Die Bestätigung zählt bis zum Abbruch herunter (`confirm_timeout_ms`) und nennt den Befehl in der Sprache des Bedieners; die Hinweise der Anwendung sind Texte in den 8 Sprachen, keine englischen Literale mehr. Die Firmware-Version steht in der Titelleiste und in den Einstellungen, und jede Anfrage an den Server trägt sie in den Headern `User-Agent` und `X-EH3D-Client`. `sdkconfig.defaults` legt den Task-Watchdog, den Stack der Haupttask und die Stack-Überlauf-Prüfung fest, die Firmware protokolliert den verbleibenden Stack jeder Task, und `tools/check_firmware_defaults.py` überwacht diese Einstellungen. Auf einem Computer geschrieben und getestet; nicht auf einem Modul ausgeführt.
* **Qualitätsprüfung und Hinweise, nur an einer CNC-Maschine:** `machine_kind = cnc` fügt eine sechste Seite hinzu mit dem Urteil der Prüfung der Arbeit durch die Kamera des Bohrkopfs (OK, NICHT OK oder nicht beurteilbar), dem Gefundenen, dem LED-Ring, dem Profil und der Kalibrierung, alles über EH3D-SERVER; der Bildschirm sagt das Ergebnis laut an, wenn `sound_check_ok` und `sound_check_bad` gesetzt sind (ein Piepton oder eine aufgenommene Stimme). Ein Laser oder eine Pick-and-Place-Maschine hat weder die Seite noch diese Hinweise; die Hinweise zum Auftragsende und zum Werkzeugwechsel funktionieren bei jeder Maschinenart. Geschrieben und auf einem Computer getestet; nicht auf einem echten Bildschirm gesehen.

## 🔒 Sicherheit und Schutz

| Bedrohung | Abwehr |
|---|---|
| Eine Berührung oder ein gesprochener Befehl bewegt die Maschine versehentlich | eine Bewegung verlangt eine Bestätigung auf dem Bildschirm mit Zeitlimit; ein gesprochener Befehl immer; ein gesprochenes Ja bestätigt nur bei eingeschalteter Einstellung `voice_confirm` (standardmäßig aus) |
| Der Bildschirm bewegt bei gedrücktem Hardware-Stopp | der Hardware-Stopp ist eine Sperre: gedrückt, oder gelöst aber nicht auf dem Bildschirm quittiert, wird jede Bewegung und jeder Spindelbefehl abgelehnt und Wartendes verworfen; ein Stopp während einer wartenden Bestätigung bricht sie ab |
| Eine Maschine, die nicht bereit ist | nichts bewegt sich bei nicht scharfer Verbindung, bei nicht verdrahtetem Hardware-Stopp-Eingang (`hw_stop_required`, standardmäßig an) oder bei Spindelgrenze 0 |
| Ein gesprochenes Wort wird für einen Befehl gehalten | Befehle stammen aus einer kurzen festen Liste je Sprache, nie aus freiem Text; ein Wort, das nur einen Befehl enthält (`stopwatch`), ist kein Befehl; gesprochene Befehle sind aus, bis der Bediener sie einschaltet |
| Ein Tippfehler in den Einstellungen | ein Wert außerhalb des Bereichs oder ein unbekannter Schlüssel wird gemeldet und der sichere Standard bleibt; kein Schalter öffnet sich durch einen Fehler |
| Ein Geheimnis in der Firmware oder im Repository | nichts Geheimes ist einkompiliert; das Token ist eine Einstellung in seiner Partition und wird nie angezeigt oder protokolliert |

**Was nicht abgesichert ist:** Der Bildschirm ist kein Sicherheitsgerät und kann den Antrieb der Maschine nicht abschalten; das muss der Hardware-Stopp von selbst tun. Der Bildschirm ist nie auf einem Modul gelaufen, daher bewegt er heute keine Maschine: Sein Client von EH3D-SERVER ist nur auf einem Computer getestet, und seine Handbewegungen gehen nur mit dem Schalter `jog_send` (standardmäßig aus) an den Server, und die Spindelbefehle haben noch keine Verbindung. Die Spracherkennung wird als Text getestet; der echte Mikrofonweg (Echounterdrückung, Rauschen, Akzente) wurde nicht erprobt. Wer das Modul in der Hand hat, kann die Einstellungsdatei ändern.

## 🔌 Schnittstellen

| Schnittstelle | Was es ist | Wo |
|---|---|---|
| Einstellungsdatei | `hmi.cfg` in der Partition `config`: Zeilen `Schlüssel = Wert`; siehe `hmi.cfg.example` und die Tabelle oben | `core/hmi_config.hpp` |
| Hardware-Stopp-Eingang | ein GPIO (`HMI_HW_STOP_GPIO` in menuconfig), mit Pull-up gegen Masse verdrahtet; ab Werk ein Öffner, ein Drahtbruch gilt also als gedrückt (`hw_stop_normally_open` für einen Schließer) | `main/board_p4.cpp` |
| Touchdisplay | JD9365 800x1280 MIPI-DSI über LVGL 9; Touch: GT911 oder GSL3680 mit der Tabelle, die du bereitstellst (docs/HARDWARE.md) | `main/module_p4.c`, `main/ui.cpp` |
| Ton | Codec ES8311 mit Lautsprecherverstärker, zur Wiedergabe; das Mikrofon wird nicht gestartet, noch nimmt nichts auf | `main/module_p4.c` |
| microSD | die Wurzel der Karte unter `/sdcard`: Bohr-, Fräs-, Gerber-, DXF- und ZIP-Dateien werden gelistet und gelesen, Berichte geschrieben; nur einfache Dateinamen werden angenommen | `core/sdfiles.hpp`, `main/module_p4.c` |
| EH3D-SERVER | HTTP mit dem Zugriffstoken: `GET /api/v1/fleet` alle `poll_s` Sekunden, `POST /api/v1/machines/:id/jobs`, `POST /api/v1/jobs/:id/start`, `confirm` und `cancel` Meldet sich als Anwendung `hmi` an (`POST /api/v1/auth/login`, mit `server_user` und `server_password`), erneuert die Anmeldung im letzten Viertel ihrer Lebensdauer und vergisst das Token bei einem 401; zeigt die Ablehnungen des Servers nach Code in der Sprache des Bedieners; liest `GET /api/v1/work/machines` und zeigt das `detail` der Maschinen der Plugins, rot, wenn eine gesperrt ist oder Alarm hat. `GET /api/v1/work/machines/:id/position` (CNC) Ist der zweite Schritt aktiv, fragt der Bildschirm den sechsstelligen Code auf einem Ziffernfeld ab (nicht an einer Station mit `login_without_code`; ein Wiederherstellungscode lässt sich dort nicht eingeben). | `core/server_link.hpp`, `core/machine_position.hpp`, `main/server_link.cpp` |
| Einstellungen des Servers | `GET /api/v1/settings/contract` alle `settings_poll_s` Sekunden (Anmeldung als Administrator; bis zu 1 MiB Antwort); lässt sich der Live-Vertrag nicht lesen, zeigt der Bildschirm die mitgeführte Kopie, nur lesbar; die Änderung einer von sieben Einstellungen (`PUT /api/v1/settings/values`, Anmeldung als Administrator, ein Zahlenfeld oder Ein/Aus und eine Rückfrage) ist standardmäßig aus (siehe [docs/SETTINGS_CONTRACT.md](docs/SETTINGS_CONTRACT.md)) | `core/settings_contract.hpp`, `core/settings_page.hpp` |
| Gültige Werte ohne Administrator | `GET /api/v1/settings/values` alle `settings_values_poll_s` Sekunden mit dem `ETag` der letzten Antwort in `If-None-Match` (jede Anmeldung, wenige KB und nie mehr als 16 KiB; ein `304` kostet wenige Bytes); die Seite zeigt die Werte mit den Texten der mitgeführten Kopie, nur lesbar, behält kein Geheimnis und keinen Pfad des Rechners und warnt, wenn der `contract_hash` des Servers nicht der Hash der Kopie ist | `core/settings_values.hpp` |

## ⚙️ Konfiguration

Alles Abgestimmte ist eine Zeile in `hmi.cfg` (kopiere `hmi.cfg.example` in die Partition `config`); ein Wert außerhalb des Bereichs wird im Protokoll gemeldet und der Standard bleibt. Die Werte unten sind die Standardwerte; jeder Sicherheitsstandard ist der vorsichtige.

| Einstellung | Standard | Bereich | Was sie tut |
|---|---|---|---|
| `language` | `en` | `en es it de fr pt zh ja` | die Sprache der Bildschirme und der Stimme |
| `confirm_moves` | on | on / off | verlangt Bestätigung zum Bewegen: nur auf dem Prüfstand ausschalten |
| `confirm_timeout_ms` | 8000 | 1000 - 60000 | wie lange eine Bestätigung wartet |
| `jog_max_mm` | 20 | 1 - 200 | die längste einzelne Tippbewegung, die der Bildschirm sendet |
| `jog_send` | off | on / off | die Bewegungen des Handbedienfelds als Tippbewegungen der Maschine an den Server senden (ein Schritt auf einmal; eine gehaltene Taste wird nie gesendet) |
| `spindle_max_rpm` | 24000 | 0 - 65535 | die höchste angeforderte Spindeldrehzahl (0: startet nie die Spindel) |
| `spindle_rpm` | 12000 | 0 - 65535 | die Drehzahl, die die Spindeltaste anfordert (0: die Drehzahl des Auftrags); das Tor kürzt sie auf das, was die Spindel liefert |
| `spindle_over` | clip | clip / refuse | ein Befehl mit mehr Drehzahl, als die Spindel liefert: auf ihre Höchstdrehzahl kürzen und melden, oder ablehnen |
| `drill_format` | ask | ask / mils / inch-2.4-tz / inch-2.4-lz / metric-3.3-tz / metric-3.3-lz | das Zahlenformat einer Bohrdatei ohne Angabe; wird als `drill_format` des Auftrags gesendet. Auch in den Einstellungen des Bildschirms bis zum nächsten Start wählbar |
| `hw_stop_required` | on | on / off | steuert die Maschine nur bei verdrahtetem und gelöstem Hardware-Stopp-Eingang |
| `hw_stop_normally_open` | off | on / off | der Stopp-Taster hat einen Schließer (ab Werk: Öffner); ein Drahtbruch wird dann nicht erkannt |
| `voice_orders` | off | on / off | nimmt gesprochene Befehle an |
| `voice_confirm` | off | on / off | nimmt ein gesprochenes Ja als Bestätigung einer Bewegung an |
| `token` | none | 8 - 64 characters | das Zugriffstoken des Servers; nur schreibbar, nie angezeigt oder protokolliert |
| `orientation` | `auto` | `auto landscape portrait` | Hoch- oder Querformat; `auto` folgt der Einbaulage des Moduls |
| `poll_s` | 3 | 1 - 60 | wie oft der Bildschirm die Flotte beim Server abfragt |
| `server_user` | keiner | bis 64 Zeichen | der Name, mit dem sich der Bildschirm als Anwendung `hmi` anmeldet; ohne ihn nutzt er `token` |
| `server_password` | keines | bis 128 Zeichen | nur schreibbar, wird nie angezeigt oder protokolliert; die Anmeldung braucht Name und Passwort |
| `server_station_key` | keiner | `eh3dst_...`, bis 128 Zeichen | nur schreibbar: der Schlüssel der Station dieses Bildschirms (Studio registriert ihn unter Sicherheit, Stationen); damit zählt die Anmeldung als an der Maschine erfolgt, was der Server zum Starten eines Auftrags verlangt, wenn `auth_start_needs_station` an ist |
| `server_timeout_s` | 15 | 1 - 120 | wie lange ein Versuch einer Anfrage an den Server dauern darf |
| `server_retries` | 2 | 0 - 5 | wie viele weitere Versuche nach einem Netzfehler; eine Anfrage, die etwas anlegt, wird nach einer Zeitüberschreitung nie zweimal gesendet |
| `server_plain_local` | off | on / off | Klartext-HTTP zu einem Namen auf `.local`; off: ein solcher Name braucht `server_tls` und `server_pin` |
| `server_mdns` | off | on / off | den Server im lokalen Netz suchen; dieser Bildschirm hat noch keinen Resolver, die Adresse ist `server_host` |
| `stale_after_s` | 15 | 2 - 3600 | die gezeigten Daten werden als alt markiert, wenn der Server sie so viele Sekunden nicht aktualisiert hat |
| `settings_contract` | on | on / off | den Vertrag des Servers ab und zu lesen und seine Einstellungen auf der Einstellungsseite zeigen (Lesen ändert nichts) |
| `settings_poll_s` | 600 | 30 - 86400 | wie oft der Vertrag erneut gelesen wird; nach einem Fehler wird nach dieser Zeit neu versucht, spätestens nach fünf Minuten |
| `settings_values` | on | on / off | eine Anmeldung ohne Administratorrolle liest die leichte Ansicht der gültigen Werte (`GET /api/v1/settings/values`), statt nur die Kopie zu zeigen; off: nur der vollständige Vertrag wird versucht |
| `settings_values_poll_s` | 30 | 5 - 3600 | wie oft die leichte Ansicht abgefragt wird; bei gleichem `ETag` antwortet der Server `304` ohne Inhalt |
| `settings_write` | off | on / off | SICHERHEIT: der Bildschirm darf eine Einstellung des Servers ändern (dazu braucht er eine Anmeldung als Administrator und den Schlüssel in `settings_write_keys`) |
| `settings_write_keys` | none | bis zu 32 Schlüsselnamen | SICHERHEIT: die Schlüssel, die der Bildschirm ändern darf, aus den sieben, die er überhaupt senden kann (`keep_jobs`, `keep_tasks`, `work_keep`, `notifications_keep`, `events_ping_s`, `printer_poll_s`, `tasks_enabled`); jeder andere Schlüssel wird nie gesendet; none = kein Schlüssel |
| `settings_block_running` | on | on / off | SICHERHEIT: keine Änderung einer Servereinstellung, solange ein Auftrag läuft oder wartet |
| `table_width_mm` | 0 | 0 - 5000 | die Breite des Tisches der Maschine für die Warnung vor einer Platine, die nicht passt; 0 = die, die der Server meldet (Verfahrweg abzüglich Versatz) |
| `table_depth_mm` | 0 | 0 - 5000 | die Tiefe des Tisches; 0 = die, die der Server meldet |

## 🚀 Schnellstart

Du brauchst einen C++17-Compiler und CMake für die Host-Tests und ESP-IDF 5.5.5 für die Firmware (das Ziel ESP32-P4 des Moduls).

```bash
build.bat            # the host tests (Windows)  -  ./build.sh on Linux
python -I tools/ci_validate.py
```

Jede veröffentlichte Version enthält die in GitHub Actions gebauten Firmware-Abbilder (keines wurde auf einem Modul geflasht oder erprobt); um selbst eines zu bauen, erzeugt `idf.py set-target esp32p4 && idf.py build` das Abbild, und eine Partition namens `config` enthält `hmi.cfg`.

## 🧪 Tests

Die Host-Tests (`build.bat` oder `./build.sh`, dann `ctest`) sind achtzehn Programme und alles besteht: `test_hmi` (3399 Prüfungen) zu Einstellungsdatei, Tor (Stopp geht immer, Hardware-Stopp-Sperre, Bestätigung, Zeitlimit und Uhrenüberlauf, Sprachregeln, Schalter), gesprochenen Befehlen und Hinweisen und Bildschirmtexten in acht Sprachen; und `test_workflow` (473 Prüfungen) zu Ausrichtung und Berührung, Dateien der Karte (Arten, sichere Namen, Sortierung), JSON-Leser, Anfragen und Antworten des Servers und dem Ablauf eines Auftrags von der Karte bis zum Ende. Zwei weitere Programme decken die Tastaturen ab (`test_keyboard`, 181 Prüfungen: jede Einstellung hat ihre Tastatur, die Bereiche des Zahlenblocks sind die der Einstellungsdatei, die Nachkommastellen, das Vorzeichen, die Pfeile, die volle Tastatur jeder Sprache, die Umschaltung, die Symbole und die Länge) und die aufgenommenen Hinweise (`test_notices`, 92 Prüfungen: die Einstellung, die Datei jeder Sprache und jedes Geschlechts). Drei weitere Programme: `test_machine` (55 Prüfungen: die Maschinenarten, die Spindelablehnung und der Satz in jeder Sprache), `test_quality` (389 Prüfungen: die Anfragen, das Lesen des Berichts, jeder Befund) und `test_locales` (die Texte der acht Sprachen: jeder Schlüssel hat in jeder einen Text, nichts ist leer oder zu lang, und jedes Zeichen, das ein Text zeichnen kann, liegt im Bereich der erzeugten Schriften). Ein weiteres Programm, `test_status` (390 Prüfungen: der Bericht über `hmi.cfg`, der Zustand der Verbindung und das Alter der Daten, die Hinweise, die Befehle mit ihrem Countdown und die Kennung des Clients). Das Programm `test_rack` (119 Prüfungen) deckt die Leiste des Werkzeugwechslers ab: die Plätze, die Verkettung von Bohren und Fräsen, die Anfrage der zweiten Version, einen Server, der nicht verkettet, das Warten auf die Plätze vor einem Start, das Ende einer Etappe und die Einstellungen der Leiste. Das Programm `test_more` deckt die kleinen Regeln des Bildschirms ab: die Sprachen und ihre Ersatzsprachen, die Tondateien, die ein Bediener auf die Karte legt, die Hinweise, das Gedächtnis des laufenden Auftrags, die Drehung des Panels und die Dateien der Karte. Ein weiteres Programm, `test_sim` (1824 Prüfungen), lässt den Bildschirm gegen einen simulierten Server laufen, der ausfällt (keine Antwort, eine Router-Seite, eine Ablehnung, ein 503, eine abgeschnittene Antwort), mit einem Sturm von Ausfällen mit festem Seed. Ein weiteres Programm, `test_session` (7896 Prüfungen), deckt die Anmeldung als Anwendung `hmi` und ihre Erneuerung im letzten Viertel der Lebensdauer ab, das Vergessen des Tokens bei einem 401, die Wiederholungen (eine Anfrage, die etwas anlegt, wird nach einer Zeitüberschreitung nie zweimal gesendet), die Verbindungseinstellungen, den Text der Ablehnungscodes des Servers in den acht Sprachen der Tabellen und die Maschinen der Plugins mit ihrem Detail. Ein weiteres Programm, `test_settings` (296442 Prüfungen), deckt die Einstellungen des Servers ab: die Kopie des Vertrags im Bildschirm (183 Einstellungen in 18 Gruppen, jede mit ihren Texten in acht Sprachen und einem Steuerelement, das der Bildschirm kennt), dieselbe Kopie, so geschrieben wie der Server sie schreibt und vom Code der Live-Antwort wieder gelesen, die Dokumente, die der Bildschirm nicht versteht (nur lesbar), Steuerelement und Prüfungen je Typ, wer was ändern darf (standardmäßig nichts), die Schritte einer Änderung (zweimal bei einer riskanten Einstellung, ein drittes Mal bei einem Wert, den der Server lockerer als empfohlen nennt, nie per Sprache), die Antworten des Servers nach Code und einen Sturm von Fehlern mit festem Startwert gegen einen simulierten Server. Dasselbe Programm deckt die leichte Ansicht der gültigen Werte ab: die Antwort, wie der Server sie schreibt, `ETag` und `304` gegen einen simulierten Server, den Hash des Vertrags gegen die Kopie, Geheimnisse und Pfade, die nie behalten werden, abgeschnittene, zu lange, schemafremde oder feindliche Antworten, die Rolle, die bestimmt, was gelesen wird, und einen Sturm mit festem Startwert aus Rollen und Fehlern. Ein weiteres Programm, `test_touch` (17 Prüfungen), deckt die Tabelle des Touch-Controllers und seine Datenpakete ab. Ein weiteres Programm, `test_screen_net`, prüft das Netzwerk des Bildschirms: welche Verbindung genutzt wird, welche Namen und Passwörter gelten, den Befehl `wifi` der Konsole, die Wartezeiten und die Texte in acht Sprachen. Ein weiteres, `test_parity`, prüft, was der Bildschirm mit dem Desktop-Programm teilt: das Magazin des Werkzeugwechslers, die Karte der laufenden Arbeit, die Abschnitte eines Auftrags, das Feld zum Bewegen der Maschine von Hand und deren Einstellungen. Das letzte, `test_tls_pin`, prüft den festgelegten Schlüssel von HTTPS mit echten Zertifikatsketten; es wird nur gebaut, wo mbedTLS installiert ist, und die CI baut es immer. Dazu führt `test_server_link` die Sockets der Verbindung (`main/server_link.cpp`) mit Ersatzstücken des HTTP-Clients aus; es wird dort gebaut, wo `test_tls_pin` gebaut wird, und nicht mit MSVC.

Selbsttest für den Tag, an dem der Bildschirm auf die Hardware trifft: `python tools/selftest.py` prüft `hmi.cfg.example` (oder `--cfg DATEI`) mit den Regeln der Firmware und startet einen Spielzeug-Server auf Port 18200, um zu prüfen, dass seine Antworten die sind, die der Bildschirm erwartet; mit `--server HOST:PORT` stellt er einem echten Server dieselben Fragen, nur mit GET. Er sendet nichts an Hardware. Seine Tests laufen in der CI (`python -I -m unittest discover -s tools -p "test_*.py"`). Die manuellen Schritte am Bildschirm stehen in [docs/HARDWARE_CHECKLIST.md](docs/HARDWARE_CHECKLIST.md).

## 🏗️ Build und Veröffentlichung

Die Version steht in `eh3d.project.json`, und jede Version hat ihren Eintrag in [CHANGELOG.md](CHANGELOG.md). `build.sh` / `build.bat` bauen und führen die Host-Tests aus, `test.sh` / `test.bat` die Prüfungen des Repositorys. Die Firmware-Abbilder einer Version baut der Workflow `firmware-build` in GitHub Actions; sie werden mit SHA-256 und Signatur veröffentlicht.

## 🩺 Fehlerbehebung

| Symptom | Was zu tun ist |
|---|---|
| Nichts bewegt sich und der Bildschirm meldet, der Hardware-Stopp sei gedrückt oder nicht quittiert | Taster loslassen und dann die Quittierungstaste auf dem Bildschirm drücken: ein gelöster Stopp wird nicht von selbst aufgehoben. |
| Der Bildschirm meldet, die Maschine sei nicht scharf | In dieser Version gibt es noch keine Verbindung zur Maschine; das Tor lehnt jede Bewegung ab, bis eine Verbindung sie scharf macht. |
| Der Bildschirm meldet, der Hardware-Stopp-Eingang sei nicht verdrahtet | Den Stopp-Taster an den in menuconfig gesetzten Pin (`HMI_HW_STOP_GPIO`) anschließen oder `hw_stop_required` nur auf dem Prüfstand ausschalten. |
| Ein gesprochener Befehl bewirkt nichts | Gesprochene Befehle sind standardmäßig aus: `voice_orders = on` setzen. Befehle zum Bewegen oder Drehen verlangen eine Berührung, außer `voice_confirm` ist an. |

## 📂 Struktur des Repositorys

<p align="center">
  <img src="images/repository-structure.svg" alt="Struktur des Repositorys EH3D-NODE-HMI-GUI" width="100%">
</p>

<details>
<summary>Textversion des Baums</summary>

```text
EH3D-NODE-HMI-GUI/
├── core/
│   ├── hmi_config.hpp lang.hpp                       die Einstellungsdatei und ihre sicheren Standardwerte
│   ├── gate.hpp                                      das Tor: Bestätigung, Stopp-Sperre
│   ├── machine.hpp                                   die Art der Maschine
│   ├── voice.hpp                                     gesprochene Befehle und Hinweise in acht Sprachen
│   ├── orientation.hpp sdfiles.hpp                   Hoch- und Querformat, Dateien der Karte
│   ├── server_link.hpp workflow.hpp job_memory.hpp   Client des Servers und Ablauf eines Auftrags
│   ├── machine_position.hpp                          wo eine CNC steht, nur lesend
│   ├── settings_contract.hpp settings_page.hpp       die Servereinstellungen aus seinem Vertrag
│   ├── settings_values.hpp                           die leichte Ansicht der Werte
│   ├── job_tools.hpp                                 die Werkzeuge einer Datei und die abgeschalteten
│   ├── rack.hpp stage_notice.hpp                     die Leiste des Werkzeugwechslers und die Etappenmeldung
│   ├── quality.hpp                                   die Qualitätsprüfung und der LED-Ring
│   ├── gsl3680.hpp                                   Touch-Tabelle und Datenpakete
│   ├── ui_text.hpp keyboard.hpp notices.hpp          Texte, Tastaturen und Hinweise
│   ├── locales.hpp locales_gen.hpp font_ranges.hpp   die acht Sprachen, Schriftbereiche
│   └── wav.hpp                                       die Aufnahmen und die Pieptöne der Hinweise
├── main/
│   ├── app_main.cpp                                  Start, Einstellungen, die Schleife des Tors
│   ├── ui.cpp ui.hpp                                 die LVGL-Bildschirme und der Stopp-Knopf
│   ├── fonts/                                        die Schriften: Latein bis Japanisch
│   ├── board_p4.cpp board.hpp                        das Modul: Display, Ton, Stopp-Eingang
│   ├── module_p4.c module_p4.h                       die Treiber der Teile des Moduls
│   ├── touch_gsl3680.cpp                             der Touch-Controller GSL3680
│   ├── server_link.cpp server_link.hpp               die Sockets des Server-Clients
│   └── idf_component.yml Kconfig.projbuild           Komponentenliste und menuconfig-Pins
├── tests/                                            Host-Tests von Einstellungen, Tor, Sprache und Bildschirmtexten
├── locales/                                          die Namen der acht Sprachen
├── profiles/                                         Einstellungsprofile anderer Bildschirme, etwa der von Bungard
├── docs/                                             die Hardware-Hinweise und die Quellen der beiden Bilder
├── tools/                                            CI-Prüfung, README-Prüfung und Bildwerkzeuge
├── CMakeLists.txt                                    das ESP-IDF-Projekt
├── partitions.csv                                    die Flash-Aufteilung mit zwei Slots
├── hmi.cfg.example                                   jede Einstellung mit Standardwert und Bereich
├── sdkconfig.defaults                                ESP-IDF-Einstellungen für das ESP32-P4-Modul
├── sdkconfig.board.p4                                das Board-Profil mit dem WLAN des Moduls
├── net/                                              das Funkmodul: keines oder der ESP32-C6 (p4)
├── dependencies.lock                                 die genauen Versionen der Komponenten
├── images/                                           Banner und die Bilder von Architektur und Repository-Struktur
├── .github/                                          CI- und Release-Workflows, Vorlagen für Issues und Pull Requests
├── build.sh build.bat                                baut und führt die Host-Tests in einem Live-Panel aus
├── eh3d.project.json                                 Manifest: Version, Rolle, Reifegrad und Build-Befehl
├── CHANGELOG.md                                      was sich in jeder Version geändert hat
├── SECURITY.md SUPPORT.md                            Schwachstellen melden und Fragen stellen
├── CONTRIBUTING.md CODE_OF_CONDUCT.md LICENSE        Mitwirken, Verhaltenskodex und Lizenz
└── bump_manifest_version.py                          Versionswerkzeug des Manifests
```

</details>

## 🗺️ Roadmap und bekannte Grenzen

**Bekannte Grenzen heute**

* Nichts hat auf einem Modul gelaufen: Die Firmware lässt sich bauen, wurde aber weder geflasht noch erprobt; Panel-Timing und Initialisierungsbefehle sind die Vorgaben des JD9365-Treibers und brauchen vielleicht die dieses Panels.
* Der Bildschirm erreicht die Maschine nur über einen Auftrag von EH3D-SERVER; seine Handbewegungen (Tippen, Referenz, ein gemerkter Ort) fragen das Tor und gehen dann, nur mit eingeschaltetem Schalter `jog_send` (standardmäßig aus), als Tippbewegungen der Maschine an den Server, jeweils eine Achse; eine gehaltene Taste wird nie gesendet, und eine Bewegung, die mittendrin scheitert, lässt den Bildschirm vergessen, wo der Kopf ist. Die Spindelbefehle haben noch keine Verbindung. Der Client des Servers und die Karte liefen nie auf einem Modul.
* Die Pins des Hardware-Stopps, der Hintergrundbeleuchtung und des Verstärkers müssen am Schaltplan der Einheit geprüft werden. Der Touch ist ein GT911 oder ein GSL3680 mit einer Tabelle, die du selbst bereitstellst (sie wird hier nicht verteilt); keiner wurde auf einem Modul erprobt.
* Spracherkenner und Lautsprecher sind noch nicht in der Firmware; Befehle und Hinweise werden als Text getestet.
* Die Logik der Desktop-Programme (Formate, Controller, Flotte) wird nicht wiederverwendet: Die Bildschirme folgen dem Desktop-Programm, die Regeln sind aber in C++ neu geschrieben.

**Als Nächstes**

* Die Firmware bauen und das Modul starten: Display, Touch und Ton.
* Die Verbindung zu EH3D-SERVER und zum Knoten schreiben und die übrigen Reiter der Bildschirme füllen.
* Spracherkenner und Lautsprecher hinzufügen und mit Echounterdrückung erproben.
* Einen echten Stopp-Taster verdrahten und die Sperre an einer Maschine erproben.

## 🌍 Sprachen

README und Texte gibt es auf Englisch, Spanisch, Französisch, Italienisch, Deutsch, Chinesisch, Japanisch und europäischem Portugiesisch.

## 🔗 Verwandte Projekte

* [EH3D-DRILLPRO](https://github.com/JuanenRac/EH3D-DRILLPRO): das Desktop-Programm, dem die Bildschirme folgen
* [EH3D-ROUTEPRO](https://github.com/JuanenRac/EH3D-ROUTEPRO): das Fräsprogramm; teilt die Maschinendatei und die Protokollbibliothek
* [EH3D-SERVER](https://github.com/JuanenRac/EH3D-SERVER): das Zentrum der Familie: führt die Aufträge aller Clients aus
* [EH3D-NODE-BUNGARD](https://github.com/JuanenRac/EH3D-NODE-BUNGARD): der Knoten am seriellen Anschluss der Steuereinheit der Maschine
* [EH3D-COMMON](https://github.com/JuanenRac/EH3D-COMMON): die gemeinsamen Teile der Familie (Formate, Controller, Flotte, Themen)

## 📚 Dokumentation

* Die Einstellungen: `hmi.cfg.example` listet jeden Schlüssel mit Standardwert und Bereich.
* Die Hardware: die Pins des Moduls und die Hinweise zur Demo des Herstellers in `docs/HARDWARE.md`.
* Die Servereinstellungen auf dem Bildschirm, was er ändern darf und was nie: `docs/SETTINGS_CONTRACT.md`.
* [Änderungsprotokoll](CHANGELOG.md)

## 🤝 Mitwirken und Community

* Führe vor einem Pull Request die Host-Tests (`./build.sh` oder `build.bat`) und `python -I tools/ci_validate.py` aus: alles muss bestehen. Siehe [CONTRIBUTING.md](CONTRIBUTING.md) und den [Verhaltenskodex](CODE_OF_CONDUCT.md).
* Das README gibt es in acht Sprachen: Eine Textänderung wird in allen acht Dateien gemacht, und die beiden Bilder werden aus `docs/architecture.json` und `docs/structure.json` mit `tools/make_architecture.py` und `tools/make_structure.py` gezeichnet.
* Nichts, was dem Bildschirm erlaubt, eine Maschine zu bewegen, ändert sich ohne einen Test des Tors, der es abdeckt, und eine Notiz dessen, was an der Hardware beobachtet wurde.
* Eine Schwachstelle bitte privat melden: [SECURITY.md](SECURITY.md). Fragen, Ideen und Meldungen: electrohobby3d@gmail.com ([SUPPORT.md](SUPPORT.md)).

## 👤 AUTOR

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## 📜 LIZENZ

Software: GPL-3.0-or-later. Siehe [LICENSE](LICENSE). Die Hardware-Entwürfe der Suite verwenden die CERN OHL-S.
