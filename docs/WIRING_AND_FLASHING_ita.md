# EH3D-NODE-HMI-GUI: guida al cablaggio e alla programmazione

[English](WIRING_AND_FLASHING.md) · [Español](WIRING_AND_FLASHING_spa.md) · [Deutsch](WIRING_AND_FLASHING_deu.md) · [Français](WIRING_AND_FLASHING_fra.md) · **Italiano** · [日本語](WIRING_AND_FLASHING_jpn.md) · [中文](WIRING_AND_FLASHING_zho.md) · [Português](WIRING_AND_FLASHING_por.md)

[Manuale utente](USER_MANUAL_ita.md)

> **Nulla di quanto descritto qui è stato provato su una scheda, un modulo o una macchina.** Tutto viene dal codice sorgente, dalle sue impostazioni e dai file pubblicati. Verificare ogni pin con lo schema della scheda e con un multimetro, togliere l'utensile e tenere una mano sull'interruttore generale. Niente di questo è un sistema di sicurezza.

*Traduzione non rivista da un madrelingua; fa fede la pagina inglese.*

Lo schermo touch generico da 10,1 pollici per CNC, laser o pick and place; client di EH3D-SERVER.

## 1. Cosa serve

- Il modulo Guition JC8012P4A1C (ESP32-P4, 10,1 pollici, nuova variante del pannello).
- Un cavo USB dati e un computer con Python. Facoltativa una scheda microSD.

## 2. Scheda e alimentazione

**Controllare prima la revisione del chip.** L'immagine pubblicata dichiara nell'intestazione ESP32-P4 revisione **v3.1-v3.99**; un modulo con chip più vecchio (v1.x) non può eseguirla. Questo comando mostra la revisione:

```powershell
py -m esptool --chip esp32p4 -p COM5 flash_id
```

Alimentare il modulo dalla sua presa USB. La corrente richiesta e l'uso del connettore batteria non sono stati verificati.

## 3. Cablaggio: ingressi e uscite

Display, touch e audio sono cablati nel modulo; si aggiunge solo l'ingresso di arresto facoltativo. I pin vengono dalla demo del produttore e non sono verificati:

| Segnale | GPIO |
|---|---|
| I2C SDA / SCL | 7 / 8 |
| I2S MCLK / SCLK / LRCK / DOUT / DIN | 13 / 12 / 10 / 9 / 11 |
| Reset del display | 27 |
| Reset / interrupt del touch | 22 / 21 |
| Retroilluminazione (HMI_BACKLIGHT_GPIO) | 23 |
| Abilitazione amplificatore (HMI_AMP_GPIO) | 20 |
| Ingresso di arresto (HMI_HW_STOP_GPIO) | -1 |

**Rete.** Il modulo non ha una porta Ethernet (lo schema del produttore non ne mostra), quindi l'unico collegamento è il Wi-Fi del suo ESP32-C6. L'immagine della scheda `p4` si collega alla rete Wi-Fi indicata sullo schermo (Impostazioni, `Wi-Fi: Imposta`) o sulla console seriale (`wifi set "nome" "password"`, `wifi status`, `wifi forget`). Questa immagine compila ma non ha mai girato su un modulo. La password è conservata non cifrata nella flash dello schermo, mai in `hmi.cfg`.

## 4. Arresto fisico

Le immagini pubblicate sono compilate con `HMI_HW_STOP_GPIO = -1`: **nessun arresto cablato**, quindi con `hw_stop_required = on` (predefinito) lo schermo rifiuta di comandare la macchina. Per leggere un pulsante compilare dai sorgenti attuali:

1. `idf.py set-target esp32p4`, poi `idf.py menuconfig`, menu `EH3D HMI`: impostare `HMI_HW_STOP_GPIO`. Non si sa quale pin del connettore del modulo sia libero: consultare lo schema.
2. Cablare un contatto **normalmente chiuso (NC)** tra quel pin e massa (il pin ha un pull-up).
3. `idf.py build`, poi `idf.py -p COM5 flash`.
4. Prova: riconoscere ad anello chiuso, staccare un filo (arresto immediato, movimenti rifiutati), riavviare a filo staccato (resta fermo).

- Le release fino alla 0.2.1 leggono il contatto come normalmente **aperto**, e un filo tagliato non si vede. Dalla 0.2.2 è letto come normalmente chiuso.
- Con un pulsante NO impostare `hw_stop_normally_open = on`; un filo tagliato allora non si rileva.
- Lo schermo non fa parte della catena di arresto: il pulsante deve interrompere da solo l'azionamento.

## 5. Programmazione del firmware

Scaricare `eh3d-node-hmi-gui-0.2.1-p4-complete.bin` e `eh3d-node-hmi-gui-0.2.1-p4-complete.bin.sha256` nella stessa cartella dall'[ultima release](https://github.com/JuanenRac/EH3D-NODE-HMI-GUI/releases/latest) (0.2.1 al momento della stesura; usare i nomi più recenti).

Verificare il download in PowerShell. I due valori devono essere uguali; altrimenti non usare il file.

```powershell
(Get-FileHash .\eh3d-node-hmi-gui-0.2.1-p4-complete.bin -Algorithm SHA256).Hash.ToLower()
Get-Content .\eh3d-node-hmi-gui-0.2.1-p4-complete.bin.sha256
```

Installare esptool, collegare la scheda con un cavo USB dati e trovare la porta in Gestione dispositivi (`COM5` è un esempio). Se la porta non compare, tenere BOOT, premere RESET e rilasciare BOOT. `flash_id` deve rispondere prima di scrivere.

```powershell
py -m pip install esptool
py -m esptool --chip esp32p4 -p COM5 flash_id
py -m esptool --chip esp32p4 -p COM5 write_flash 0x0 eh3d-node-hmi-gui-0.2.1-p4-complete.bin
```

L'immagine completa va all'indirizzo `0x0`; cancella ciò che lo schermo aveva salvato (non la partizione impostazioni a `0xC20000`). `-app.bin` è pensato per aggiornamenti via rete, che questo schermo non fa ancora.

I file `.sig` sono le firme della release. Il firmware non ha un aggiornamento proprio e non ne controlla nessuna, e nemmeno la programmazione via cavo, quindi verificare lo SHA-256.

Impostazioni: mettere `hmi.cfg` nella partizione impostazioni con il generatore SPIFFS di ESP-IDF (serve ESP-IDF; questa via non è stata provata):

```powershell
mkdir cfg
Copy-Item hmi.cfg.example cfg\hmi.cfg
notepad cfg\hmi.cfg
py $env:IDF_PATH\components\spiffs\spiffsgen.py 0x100000 cfg config.bin
py -m esptool --chip esp32p4 -p COM5 write_flash 0xC20000 config.bin
```

In `hmi.cfg` i commenti vanno su righe proprie. `config.bin` contiene il token o la password: non condividerlo. Un modulo con touch GSL3680 richiede anche `gsl3680.fw` (creato con `python tools/gsl3680_table.py` da una tabella del produttore non distribuita) sulla scheda o nella cartella `cfg`.

Impostare `machine_kind` su `cnc`, `laser` o `pnp`; per una Bungard aggiungere le righe di `profiles/bungard.cfg`.

### HTTPS: il certificato

**Dalla prossima versione un `server_host` che termina in `.local` richiede HTTPS.** Uno schermo configurato con un tale nome senza TLS dopo l'aggiornamento non parla più con il server, pulsante di arresto compreso, finché non ha il pin (o non si scrive un indirizzo privato, o `server_plain_local = on`). Tenere a portata di mano l'arresto hardware. Questi passi non sono stati provati su un modulo reale.

1. Sul computer del server, nella cartella di EH3D-SERVER, creare il certificato e mettere davanti il proxy HTTPS (dettagli in `docs/DEPLOY.md` di EH3D-SERVER; usare il proprio nome e indirizzo). Modificare `/etc/caddy/Caddyfile` con lo stesso nome e indirizzo prima di ricaricare. Lo script stampa il **pin della chiave** (44 caratteri):

```bash
sudo apt install caddy
sudo sh deploy/eh3d-cert.sh cm5.local 192.0.2.10
sudo cp deploy/Caddyfile.example /etc/caddy/Caddyfile
sudo systemctl reload caddy
```

2. Scrivere `tls_cert_file = /etc/eh3d-server/eh3d.crt` in `server.cfg` e riavviare il server. Anche la pagina di sicurezza di Studio (Chiavi) mostra il pin.
3. Scrivere nel `hmi.cfg` dello schermo:

```text
server_host = cm5.local
server_port = 443
server_tls = on
server_pin = <pin>
```

4. Scrivere `hmi.cfg` nella partizione delle impostazioni con i comandi qui sopra (l'immagine sostituisce tutta la partizione: mettere `gsl3680.fw` nella stessa cartella se il modulo ne ha bisogno) e riavviare lo schermo.

Una riga inutilizzabile compare sotto la barra superiore. Il rinnovo del certificato conserva la chiave, quindi il pin non cambia.

## 6. Primo avvio

1. Alimentare il modulo. Lo schermo deve accendersi; senza `hmi.cfg` usa i valori sicuri predefiniti.
2. Una riga di `hmi.cfg` non utilizzabile appare sotto la barra superiore.
3. Toccare una pagina per verificare il touch; la lingua si sceglie in `hmi.cfg`.
4. Leggere il log seriale per gli avvisi (115200 baud). Non è confermato da quale presa del modulo esca.

## 7. Come verificare

- Lo schermo si accende, mostra la versione del firmware e risponde al tocco.
- Con una microSD vengono elencati i file di lavoro.
- Il log non contiene `the display does not start` né `no sound`.
- Senza arresto cablato ogni ordine alla macchina è rifiutato.
- Il file di impostazioni si controlla su un computer, in una copia del repository:

```powershell
python tools/selftest.py --cfg hmi.cfg
```

## 8. Cosa non si sa

- I pin liberi del connettore del modulo, il pin dell'amplificatore e la presa della console.
- Se i pin di retroilluminazione e touch corrispondono al proprio esemplare e quale controller touch monta.
- Se il Wi-Fi dell'immagine `p4` funziona: con il firmware presente nell'ESP32-C6 e con la scheda microSD in uso nello stesso momento.
