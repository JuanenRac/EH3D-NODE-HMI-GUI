# EH3D-NODE-HMI-GUI: manuale utente

[English](USER_MANUAL.md) · [Español](USER_MANUAL_spa.md) · [Deutsch](USER_MANUAL_deu.md) · [Français](USER_MANUAL_fra.md) · **Italiano** · [日本語](USER_MANUAL_jpn.md) · [中文](USER_MANUAL_zho.md) · [Português](USER_MANUAL_por.md)

**[Guida al cablaggio e alla programmazione](WIRING_AND_FLASHING_ita.md)**

Il touch screen generico da 10,1 pollici (Guition JC8012P4A1C, ESP32-P4) per CNC, laser o pick and place. È un client di EH3D-SERVER con lo stesso codice dello schermo Bungard; `machine_kind` e i profili di impostazioni scelgono cosa mostra. Solo una CNC ha il mandrino e il controllo visivo; lo schermo non fa mai sparare un laser né avvia una testa pick and place.

Stato: regole provate al computer contro un server simulato; le immagini si compilano. **Mai scritto o eseguito su un modulo, né collegato a un server o una macchina reali.**

## Cablaggio

**Tutti i pin e i collegamenti seguenti sono quelli definiti dal codice. Nessuno è stato verificato su una scheda reale: considerarli non confermati e controllarli con lo schema della scheda e un multimetro.**

Pin presi dalla demo del produttore del modulo (nuova variante di pannello). Alla macchina non si collega nulla salvo un ingresso di arresto facoltativo.

| Segnale | GPIO |
|---|---|
| I2C SDA / SCL | 7 / 8 |
| I2S MCLK / SCLK / LRCK / DOUT / DIN | 13 / 12 / 10 / 9 / 11 |
| LCD reset | 27 |
| Touch reset / INT | 22 / 21 |
| Backlight (HMI_BACKLIGHT_GPIO) | 23 |
| Amplifier (HMI_AMP_GPIO) | 20 |
| Stop (HMI_HW_STOP_GPIO) | -1 |

- Ingresso di arresto: di fabbrica contatto **normalmente chiuso** verso massa (pull-up): premere o tagliare un filo è un arresto. Con un pulsante normalmente aperto impostare `hw_stop_normally_open = on`; un filo tagliato allora non si vede. Le release fino alla 0.2.1 lo leggono come normalmente aperto; dalla 0.2.2 è letto come normalmente chiuso. Il pulsante che interrompe l'azionamento deve essere un circuito separato, indipendente dallo schermo.
- Un modulo con controller touch GSL3680 richiede una tabella fornita da voi: convertirla con `python tools/gsl3680_table.py` in `gsl3680.fw` e metterla sulla scheda o nella partizione config. Non viene distribuita.

## Prima configurazione

1. Prendere l'immagine della release o compilare con `idf.py set-target esp32p4` e `idf.py build`.
2. In menuconfig impostare `HMI_HW_STOP_GPIO`. Con `hw_stop_required = on` (predefinito) e senza pin, lo schermo rifiuta di comandare la macchina.
3. Copiare `hmi.cfg.example` in `hmi.cfg` e scriverlo nella partizione `config`. I commenti su righe proprie. Il repository non ha uno strumento che scriva quella partizione.
4. Impostare `server_host` e `token`, oppure `server_user` e `server_password`; per HTTPS `server_tls = on` e `server_pin`. Un nome `.local` richiede HTTPS: vedere [il certificato](WIRING_AND_FLASHING_ita.md).
5. Una microSD porta i file dei lavori (e voci facoltative).
6. Impostare `machine_kind` (`cnc`, `laser` o `pnp`) e aggiungere un profilo come `profiles/bungard.cfg` se adatto.

**Rete.** Il modulo non ha una porta Ethernet (lo schema del produttore non ne mostra), quindi l'unico collegamento è il Wi-Fi del suo ESP32-C6. L'immagine della scheda `p4` si collega alla rete Wi-Fi indicata sullo schermo (Impostazioni, `Wi-Fi: Imposta`) o sulla console seriale (`wifi set "nome" "password"`, `wifi status`, `wifi forget`). Questa immagine compila ma non ha mai girato su un modulo. La password è conservata non cifrata nella flash dello schermo, mai in `hmi.cfg`.

## Schermate

| Pagina | Significato |
|---|---|
| Macchine e postazioni | La flotta letta dal server ogni `poll_s` secondi. |
| Lavoro | File della scheda, quello scelto, dimensione rispetto al piano, invio come lavoro in attesa. |
| Macchina | Avvio, pausa, arresto, avanzamento; su CNC anche scheda del lavoro, barra utensili e movimenti manuali. In pick and place, anche il nodo testa, il dosatore e gli attuatori, in sola lettura. |
| Impostazioni | Lingua, voce, luminosità, valori di `hmi.cfg` e impostazioni del server (sola lettura salvo abilitazione). |
| Visore | Ancora una scheda vuota. |

La barra in alto mostra il collegamento e segnala dati vecchi. Un movimento o comando mandrino apre una conferma con conto alla rovescia. Una riga di `hmi.cfg` inutilizzabile compare sotto la barra.

## Interfacce

Lo schermo non offre API. Chiama EH3D-SERVER (porta 18200) per flotta, lavori e arresti; tra le richieste:

```text
POST /auth/login
POST /work/machines/{id}/jog
GET  /api/v1/settings/contract
GET  /api/v1/settings/values
```

## Impostazioni

Una riga `chiave = valore` in `hmi.cfg`; un valore errato è segnalato e resta il predefinito sicuro. `hmi.cfg.example` elenca chiavi e intervalli.

| Chiave | Predefinito | Significato |
|---|---|---|
| `machine_kind` | `cnc` | `cnc`, `laser` o `pnp`. |
| `language / theme` | `en / forge` | Lingua e tema. |
| `orientation` | `auto` | `auto`, `landscape`, `portrait` (`auto` è orizzontale finché non c'è un sensore di inclinazione). |
| `brightness_percent / idle_dim_s` | `80 / 120` | Luminosità e attenuazione. |
| `server_host / server_port` | `— / 18200` | Il server; vuoto: non si controlla nulla. Senza TLS solo un indirizzo privato; un nome `.local` richiede TLS. |
| `server_tls / server_pin` | `off / —` | HTTPS con chiave pubblica fissata. |
| `server_plain_local` | `off` | On: HTTP in chiaro verso un nome `.local` (il token viaggia in chiaro). |
| `server_machine` | — | Macchina del server. |
| `token` | — | Token, sola scrittura. |
| `server_user / server_password` | — | Accesso come applicazione `hmi`. Con il secondo passaggio attivo, lo schermo chiede il codice di sei cifre su un tastierino (non su una postazione con `login_without_code`; un codice di recupero non si può digitare). |
| `server_station_key` | — | Chiave di postazione, perché un avvio conti come fatto alla macchina. |
| `confirm_moves / confirm_timeout_ms` | `on / 8000` | Conferma di movimenti e mandrino. |
| `jog_max_mm` | `20` | Jog massimo, mm. |
| `jog_send` | `off` | Inviare al server i movimenti manuali. |
| `spindle_max_rpm / spindle_rpm / spindle_over` | `24000 / 12000 / clip` | Velocità massima (0: mai), richiesta, `clip` o `refuse`. |
| `drill_format` | `ask` | Formato dei file di foratura che non lo dichiarano. |
| `hw_stop_required` | `on` | Richiedere l'ingresso di arresto cablato. |
| `hw_stop_gpio` | `-1` | GPIO del pulsante di arresto (2..5, 28..33, 46..53); `-1`: il pin scelto alla compilazione dell'immagine. L'elenco dei pin non è confermato: verificarlo su una scheda con lo schema del modulo. |
| `hw_stop_normally_open` | `off` | Contatto del pulsante di arresto normalmente aperto invece che chiuso. |
| `link_idle_ms / stale_after_s` | `3000 / 15` | Collegamento inattivo ed età dei dati. |
| `stop_retries / stop_retry_ms` | `10 / 1000` | Nuovi tentativi di un arresto non arrivato. |
| `settings_write / settings_write_keys` | `off / —` | Consentire di cambiare impostazioni del server (amministratore). |
| `voice_alerts / voice_orders / voice_confirm` | `on / off / off` | Avvisi, comandi e «sì» vocali. |
| `jog_block_running / jog_limits / jog_safe_z` | `on / on / on` | Nessun movimento durante un lavoro, limiti, prima alzare Z. |
| `jog_board_z_mm` | `0` | Profondità della scheda sotto lo zero; 0: Z non si muove a mano. |
| `rack_places / rack_check` | `1-14 / on` | Posti del cambio utensili e controllo. |
| `table_width_mm / table_depth_mm` | `0 / 0` | Dimensioni del piano; 0: quelle del server. |
| `server_timeout_s / server_retries` | `15 / 2` | Tempo di un tentativo e tentativi dopo un errore di rete. |
| `tool_bar / rack_chain / stage_window` | `on / on / on` | Scheda del lavoro, concatenamento della barra, finestra tra i programmi. |
| `clock_utc_offset_min` | `0` | Minuti da UTC dell'ora di fine. |
| `volume_percent` | `60` | Volume degli avvisi. |
| `sound_finish / sound_tool_change / sound_stage` | `off / off / off` | Avvisi: fine lavoro, cambio utensile, fine foratura. |
| `sound_check_ok / sound_check_bad` | `off / off` | Avvisi del controllo visivo. |
| `jog_steps / jog_step / jog_continuous` | `0.01, 0.1, 1, 10, 50 / 1 / off` | Passi del movimento manuale, il primo, freccia tenuta. |
| `jog_speed_slow / jog_speed_medium / jog_speed_fast / jog_speed` | `300 / 1200 / 3000 / medium` | Velocità del movimento manuale, mm/min. |
| `jog_chunk_mm / jog_clearance_mm / jog_below_board_mm` | `2 / 5 / 0` | Tratto della freccia tenuta, altezza per attraversare la scheda, discesa sotto (mm). |
| `settings_contract / settings_poll_s` | `on / 600` | Leggere le impostazioni del server. |
| `settings_values / settings_values_poll_s / settings_block_running` | `on / 30 / on` | Vista leggera di quelle impostazioni; nessuna modifica durante un lavoro. |
| `theme`, `idle_dim_s`, `link_idle_ms`, `voice_alerts`, `mic_gain_percent`, `server_mdns` | — | Lette, ma **ancora senza effetto**: lo schermo non si attenua. |

## Sicurezza e comportamento all'arresto

- Arresto, pausa e informazioni passano sempre. Un arresto da schermo, voce o ingresso si aggancia finché non lo si riconosce sullo schermo a pulsante rilasciato.
- L'arresto ha una sua task e viene ripetuto (`stop_retries`); se non arriva, lo schermo lo dice. **Un arresto via rete può fallire: usare il pulsante fisico.**
- Quello che lo schermo dice di un arresto è ciò che ha risposto il server: inviato, niente da fermare, rifiutato o non consegnato. Una richiesta accettata non prova che la macchina si sia fermata. Una riga rossa resta finché non risulta arrivato un arresto.
- Un arresto annulla anche gli ordini che aspettavano nello schermo: un avvio, una ripresa o un «utensile cambiato» dati prima e non ancora inviati (il collegamento era occupato) non vengono inviati, e lo schermo lo dice. Se uno di essi era già in viaggio, l'arresto viene inviato di nuovo dietro di esso.
- Un collegamento senza TLS (`server_tls = off`, di fabbrica) ha un segno fisso in alto, un occhio e `HTTP`: il token e la password viaggiano in chiaro sulla rete locale.
- Le impostazioni mostrano, sotto la versione, la memoria libera dello schermo; viene riletta a ogni apertura della pagina.
- Una macchina che il server indica come solo un modello (non si muove nulla di reale) mette un solo segno in alto, una `S`, finché è la macchina dello schermo.
- Movimenti e mandrino chiedono conferma; un comando vocale sempre, e i comandi vocali sono spenti.
- Senza ingresso di arresto cablato (con `hw_stop_required`) non si comanda la macchina.
- Una freccia tenuta premuta non viene mai inviata; un movimento fallito a metà fa dimenticare la posizione.
- Le impostazioni del server cambiano solo con `settings_write`, una chiave elencata e un amministratore; mai a voce.
- **Questo schermo non è un sistema di sicurezza.**

## Codici di errore

Motivi per cui lo schermo rifiuta un comando (mostrati tradotti):

| Codice | Significato |
|---|---|
| `HardwareStop` | Arresto premuto o non riconosciuto. |
| `NoHardwareStop` | Nessun ingresso di arresto cablato. |
| `NotArmed` | Macchina non armata. |
| `VoiceOrdersOff` | Comandi vocali spenti. |
| `SpindleDisabled` | `spindle_max_rpm = 0`. |
| `NoSpindleHere` | Questo tipo di macchina non ha mandrino. |
| `SpindleTooFast` | Oltre il limite e `spindle_over = refuse`. |
| `JobRunning` | Un lavoro è in corso: niente movimento manuale. |

Un rifiuto del server appare nella vostra lingua se il codice è noto; un problema di `hmi.cfg` indica riga, chiave e motivo.

## Risoluzione dei problemi

| Sintomo | Cosa controllare o fare |
|---|---|
| Schermo acceso senza touch. | Modulo GSL3680 senza `gsl3680.fw`; vedere il registro. La tabella di un altro pannello dà posizioni errate. |
| Nessuna connessione. | Controllare cosa dice la riga Wi-Fi delle Impostazioni (vedere Prima configurazione); poi `server_host`, porta, regola dell'indirizzo locale, pin. |
| Ogni movimento rifiutato. | Leggere il motivo: di solito manca il pin di arresto o l'armamento. |
| Un'impostazione sembra ignorata. | Leggere la riga sotto la barra; niente commento `#` dopo un valore. |
| Impostazioni del server in sola lettura. | Serve un amministratore con `admin:policy` e `settings_write` qui e sul server. |
| File di foratura rifiutato. | Impostare `drill_format`; il file non dichiara il formato. |
| Dati segnati come vecchi. | Il server non aggiorna da `stale_after_s`; controllarlo. |

## Limiti

- File di al massimo 512 KB dalla scheda.
- Riconoscimento vocale e percorso altoparlante non sono nel firmware.
- Non sono scritti il collegamento diretto al nodo macchina né i comandi mandrino.
- Nessun sensore di inclinazione; visore vuoto.
- Il Wi-Fi dell'immagine non è mai stato provato su un modulo, e non c'è Ethernet.
- Non è stato provato su un pannello che questo schermo con `profiles/bungard.cfg` sostituisca quello Bungard.

## Non provato su hardware

Display, touch, audio, scheda, ingresso di arresto, rete, collegamento al server, aggiornamento e ritorno: nulla ha funzionato su un modulo.

Seguire HARDWARE_CHECKLIST.md; `python tools/selftest.py` controlla `hmi.cfg` senza hardware.
