<!-- =============================================================================
EH3D-NODE-HMI-GUI
Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
GPL-3.0-or-later - see LICENSE
============================================================================= -->

<p align="center">
  <img src="images/EH3D_BANNER.svg" alt="EH3D-NODE-HMI-GUI banner" width="100%">
</p>

# 🖥️ EH3D-NODE-HMI-GUI

<p align="center"><a href="README.md">🇺🇸 English</a> | <a href="README_spa.md">🇪🇸 Español</a> | <a href="README_fra.md">🇫🇷 Français</a> | 🇮🇹 <b>Italiano</b> | <a href="README_deu.md">🇩🇪 Deutsch</a> | <a href="README_zho.md">🇨🇳 中文</a> | <a href="README_jpn.md">🇯🇵 日本語</a> | <a href="README_por.md">🇵🇹 Português</a></p>

### Un touch screen da 10,1 pollici con un ESP32-P4 che controlla da solo una macchina CNC, un laser o una macchina pick and place: le schermate e il flusso dei programmi desktop, in otto lingue, avvisi e ordini vocali e un arresto hardware che non passa dallo schermo.

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL%203.0--or--later-blue.svg" alt="GPL 3.0 or later">
  <img src="https://img.shields.io/badge/Stack-C%2B%2B17%20%2B%20ESP--IDF-00599C.svg" alt="C++17 and ESP-IDF">
  <img src="https://img.shields.io/badge/Languages-8-00E5FF.svg" alt="Languages">
  <img src="https://img.shields.io/badge/Version-0.2.6-0f6cbd.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-scaffolding-FFB020.svg" alt="Maturity">
</p>

---

**Verifica di onestà - cosa gira oggi:** le regole dello schermo sono scritte in C++17 e provate su un computer: il file delle impostazioni con i valori sicuri di default, il varco che ogni movimento e ogni ordine al mandrino deve superare (una conferma sullo schermo, il blocco dell'arresto hardware, il collegamento armato), gli ordini e gli avvisi vocali in otto lingue, i testi delle schermate, i layout in verticale e in orizzontale, i file della microSD e il client di EH3D-SERVER (le richieste, la lettura della flotta e il flusso di un lavoro da un file della scheda fino alla fine). Il firmware ESP-IDF con le schermate LVGL è scritto per il modulo Guition JC8012P4A1C e le sue immagini si compilano in GitHub Actions e si pubblicano con ogni versione, ma **non è stato scritto né eseguito su un modulo**; non ha mai parlato con un server reale, e i movimenti della macchina stessa (spostamento, origine) vanno al server solo con l'interruttore `jog_send` (spento di serie); il collegamento diretto con il nodo non è ancora scritto.

---

> **Stato di sicurezza (safety) e di sicurezza informatica:** questo non è un sistema di sicurezza (safety). L'arresto che protegge le persone e la macchina è un pulsante hardware che toglie l'azionamento da solo, cablato a parte rispetto a questo schermo; lo schermo lo legge soltanto, lo mostra e si rifiuta di muovere qualsiasi cosa finché è premuto o non confermato. Un movimento o un ordine al mandrino chiede una conferma sullo schermo, un ordine vocale la chiede sempre, e gli ordini vocali sono spenti finché l'operatore non li attiva. Non usare questo schermo per far funzionare una macchina finché l'intera catena non è stata provata su una reale. Il progetto è indipendente: non è realizzato, approvato né supportato da Bungard Elektronik o Guition, e i nomi dei prodotti compaiono solo per dire con quali macchine e moduli è pensato per funzionare.

## 📋 In breve

| | |
|---|---|
| Versione | `0.2.6` |
| Maturità | Impalcatura |
| Test | 18 programmi di test sul computer (381034 controlli contati) |
| Stack tecnologico | C++17, ESP-IDF 5.5, LVGL 9, ESP32-P4 |
| Su hardware reale | No: il firmware non è stato scritto né eseguito su un modulo e nulla è stato collegato a una macchina |

**Vai a:** [Panoramica](#-panoramica) · [Architettura](#-architettura) · [Avvio rapido](#-avvio-rapido) · [Test](#-test) · [Struttura](#-struttura-del-repository) · [Correlati](#-progetti-correlati)

## 🚦 Stato del progetto

Ogni riga è una parte di questo repository e il semaforo dice a che punto è oggi. È scritta in base a ciò che il repository può mostrare (test, compilazioni, esecuzioni), non a ciò che è previsto.

🟢 Fatto e verificato · 🟡 Funziona, con limiti noti · 🟠 Fatto a metà o non ancora verificato · 🔴 Non fatto o non funzionante

| Area | Stato | Cosa significa qui |
|---|---|---|
| Software | 🟠 | Il progetto ESP-IDF (ESP32-P4, LVGL 9, il file delle impostazioni in una partizione propria) è scritto e le versioni pubblicate contengono le sue immagini; nessuna è stata scritta su un modulo. |
| Test | 🟡 | 18 programmi di test sul computer passano (`ctest`): 381034 controlli sul file delle impostazioni, il varco, gli ordini e gli avvisi vocali, le tastiere, gli avvisi registrati, il client del server e i testi delle schermate in otto lingue. |
| Regole di sicurezza | 🟡 | Ogni movimento e ogni ordine al mandrino passa dal varco: conferma sullo schermo, blocco dell'arresto hardware che solo una conferma sullo schermo toglie a pulsante rilasciato, nessun movimento con il collegamento non armato. Coperto da test; mai provato con un vero pulsante di arresto. |
| Voce | 🟡 | Ordini e avvisi vocali sono riconosciuti e formulati in otto lingue e provati come testo; nessun microfono o altoparlante è stato usato. |
| Schermate | 🟠 | Le schermate macchina, lavoro (microSD), macchine e stazioni e impostazioni sono scritte, in orizzontale e in verticale, con l'aspetto del programma desktop; la scheda della vista è ancora una scheda vuota. Esiste solo un disegno del layout, non una cattura di un modulo. |
| Hardware reale | 🔴 | Nessun modulo ha eseguito questo firmware, il suo client di EH3D-SERVER è provato solo su un computer e nulla è stato collegato a una macchina. |
| Documentazione | 🟡 | README in otto lingue, il riferimento delle impostazioni e le note hardware. |
| Server e scheda | 🟡 | I file della microSD (elenco, nomi sicuri, tipi), le richieste a EH3D-SERVER, la lettura della flotta e il flusso di un lavoro (inviarlo pronto, avviarlo dal varco, seguirlo, rispondere al cambio utensile) sono provati su un computer con risposte del server scritte a mano; i socket e il driver della scheda non hanno mai girato su un modulo. |

## 🎯 Panoramica

* Il **varco**: ogni movimento e ogni ordine al mandrino, da un tocco o dalla voce, passa da un unico punto che decide se eseguirlo, chiedere una conferma o rifiutarlo con un motivo; un arresto passa sempre.
* Il **file delle impostazioni** `hmi.cfg`: ogni valore regolato (lingua, luminosità, il server, gli interruttori di sicurezza, la voce) è una riga di un file in una partizione propria, mai un numero nel codice; un valore fuori intervallo viene segnalato e resta il valore sicuro di default.
* La **voce**: avvisi parlati (lavoro finito, cambio utensile, errore, collegamento perso, arresto hardware) e un breve elenco fisso di ordini vocali in otto lingue; gli ordini che fermano soltanto si capiscono dentro una frase, quelli che muovono o girano vanno detti per intero e chiedono sempre una conferma.
* Le **schermate**: la macchina (spostamento, origine, mandrino, avvio, arresto), il lavoro, la vista, le macchine e stazioni del server e le impostazioni, nell'ordine e con i nomi del programma desktop; il pulsante di arresto è sempre in alto.
* La **scheda rispetto al tavolo** e la **fine di un lavoro**: scegliendo sulla scheda un file di foratura o di percorso, la dimensione del suo riquadro viene confrontata con il tavolo della macchina (la corsa che indica il server meno lo scostamento, oppure `table_width_mm` e `table_depth_mm` di `hmi.cfg`); una scheda che non entra né distesa né ruotata viene segnalata nella pagina del lavoro con la sua dimensione e di quanto sporge, e il lavoro resta consentito (il server rifiuta ciò che cade fuori dal tavolo). Un lavoro annullato o fallito è mostrato come tale con il motivo del server, non è mai scambiato per concluso (nessun avviso di fine) e resta per riprendere dai fori già fatti; ciò che il server annota di un lavoro che chiede più di quanto dia il mandrino viene mostrato alla creazione.
* Il **modulo**: il Guition JC8012P4A1C (ESP32-P4 con 32 MB di RAM esterna, display touch MIPI-DSI da 10,1 pollici 800x1280, un ESP32-C6 per il Wi-Fi, il codec ES8311 con amplificatore per altoparlante e l'ingresso microfono ES7210). Il pannello dell'unità è quello nuovo.
* **In piedi o sdraiato:** l'impostazione `orientation` (`auto`, `landscape`, `portrait`) ruota l'immagine del pannello: in orizzontale (1280 x 800) il lavoro, la vista in pianta e il pad di spostamento stanno in tre colonne sopra la barra di posizione, in verticale (800 x 1280) si impilano; il tocco cade dove si tocca lo schermo in entrambi.
* **La microSD e il server, come un solo flusso:** la scheda elenca i file di foratura e fresatura; lo schermo invia il file scelto a EH3D-SERVER come lavoro che aspetta pronto, l'operatore lo avvia dal varco, e l'avanzamento, le soste per il cambio utensile e la fine tornano dalla flotta in tempo reale, come nei programmi desktop e nel nodo. La risposta del server per ogni lavoro viene salvata sulla scheda.
* **Gli utensili del file e il mandrino:** quando si sceglie un file la pagina del lavoro mostra cosa contiene (gli utensili, il loro diametro e quanti fori o tagli ha ciascuno) e una scheda per utensile: un tocco lo disattiva o lo riattiva, e il lavoro va al server senza di esso (`skip_tools`); con tutti gli utensili disattivati non si invia nulla. Mostra anche il mandrino della macchina (`original` o `vfd`) con i suoi giri, come li dà il server. Scritto e provato su un computer (`core/job_tools.hpp`); non visto su un modulo.
* **Il varco rispetta il mandrino:** un ordine al mandrino porta i giri che chiede (`spindle_rpm`, ciò che chiede il pulsante del mandrino) e il varco non lo lascia mai superare il minore tra `spindle_max_rpm` e la velocità massima del mandrino che la macchina monta, come la dice il server. Con `spindle_over = clip` (predefinito) un ordine che ne chiede di più viene ridotto a quella velocità e lo schermo lo dice; con `refuse` viene rifiutato con un motivo. La conferma mostra i giri che il mandrino riceverà davvero. Scritto e provato su un computer; non visto su un modulo.
* **Un lavoro fermato prosegue:** quando un lavoro lascia la macchina, lo schermo chiede al server come è finito; uno annullato o fallito è mostrato come fermato, con i fori (tagli) che ha fatto, e un pulsante rinvia lo stesso file con `skip` pari a quelli già fatti, così si fora o si fresa solo il resto. Gli utensili disattivati restano disattivati e l'avvio passa dal varco come ogni altro. Scritto e provato su un computer; non visto su un modulo. Quando il server risponde a `resume-from` (conserva la richiesta di ogni lavoro), lo schermo gli chiede il nuovo lavoro invece di rinviare il file, così un lavoro prosegue anche dopo un riavvio dello schermo e senza file; il nuovo lavoro viene solo preparato, la pagina indica il lavoro da cui prosegue e l'operatore lo avvia attraverso la porta. A un server vecchio (senza quella rotta) si risponde come prima, con il file che lo schermo conserva.
* **Prima forare, poi fresare:** un file di foratura e uno di fresatura scelti uno dopo l'altro sono due programmi di un solo lavoro: quando il server dice che la foratura è finita, la fresatura viene creata e aspetta che l'operatore la avvii, dopo il cambio utensile, e la pagina del lavoro indica il programma successivo. Scritto e provato su un computer; non visto su un modulo.

## 🧩 Ruolo in EH3D

EH3D-NODE-HMI-GUI è lo schermo dell'operatore di una macchina CNC, un laser o una macchina pick and place (lo stesso hardware di EH3D-NODE-BUNGARD-HMI): prende il posto del PC accanto alla macchina ed è un client in più di EH3D-SERVER, come EH3D-DRILLPRO, EH3D-ROUTEPRO ed EH3D-BUNGARD-GUI. Un lavoro che lo schermo invia dalla microSD è pianificato dal server ed è nello stesso istante nei programmi desktop; un lavoro avviato da un programma desktop mostra qui il suo avanzamento; il server lo esegue sulla macchina tramite il nodo della macchina. I movimenti diretti dello schermo (spostamento, origine) useranno lo stesso nodo, e quel collegamento non è ancora scritto.

## 🏛️ Architettura

<p align="center">
  <img src="images/architecture.svg" alt="Architettura di EH3D-NODE-HMI-GUI: chi lo usa, che cosa contiene e da che cosa dipende" width="100%">
</p>

Come si incastrano le parti di questo repository: chi parla con esso, cosa contiene e da cosa dipende. Il disegno nasce da `docs/architecture.json` ed è verificato sul codice.

## 🖼️ Schermate

<p align="center">
  <img src="images/screenshots/screen-machine.png" alt="machine screen lying down" width="100%">
</p>

<p align="center"><em>La schermata della macchina in orizzontale, in inglese: il lavoro, la vista in pianta e il pad di spostamento in tre colonne, la posizione e il pulsante di arresto sulla barra. Un disegno del layout fatto con i testi del firmware, non una cattura di un modulo.</em></p>

<p align="center">
  <img src="images/screenshots/screen-portrait.png" alt="machine screen standing up" width="40%">
</p>

<p align="center"><em>La stessa schermata in verticale, in tedesco: le schede si impilano e la barra di posizione resta in basso.</em></p>

<p align="center">
  <img src="images/screenshots/screen-card.png" alt="files of the microSD card" width="100%">
</p>

<p align="center"><em>La pagina del lavoro (qui in italiano): i file di foratura e fresatura della microSD, quello scelto e il pulsante che lo invia al server come lavoro che aspetta pronto.</em></p>

<p align="center">
  <img src="images/screenshots/screen-fleet.png" alt="machines and stations" width="100%">
</p>

<p align="center"><em>Macchine e stazioni (qui in portoghese): tutte le macchine del server per stazione, con il loro stato e l'avanzamento del lavoro, come le vedono i programmi desktop.</em></p>

<p align="center">
  <img src="images/screenshots/screen-confirm.png" alt="confirmation of a move" width="100%">
</p>

<p align="center"><em>Un movimento chiede una conferma prima che accada qualcosa (qui in spagnolo).</em></p>

<p align="center">
  <img src="images/screenshots/screen-stop.png" alt="hardware stop pressed" width="100%">
</p>

<p align="center"><em>L'arresto hardware è premuto: lo schermo lo dice, attenua i pulsanti che muovono e si rifiuta di muovere qualsiasi cosa finché il rilascio non è confermato (qui in giapponese).</em></p>

## ✨ Funzionalità

* **Un arresto che non si può dimenticare:** il pulsante di arresto è sempre in alto e funziona sempre; l'arresto hardware si blocca e solo una conferma sullo schermo, a pulsante rilasciato, lo toglie.
* **L'arresto di un laser dice quando non è arrivato:** con `machine_kind = laser` il pulsante di arresto invia l'arresto di emergenza del server per la macchina (`POST /work/machines/{id}/emergency-stop`, con o senza lavoro) e mantiene l'annullamento del lavoro come riserva per un server precedente a questa rotta; quando la risposta dice che l'arresto non è arrivato al controller della macchina (`controller.sent` è falso) resta una riga rossa sullo schermo, nelle otto lingue, finché un arresto non arriva, e l'arresto viene ritentato. Scritto e provato su un computer; non visto su un modulo.
* **L'arresto di una CNC del plugin `cnc`:** una tale macchina non ha sul server l'arresto di macchina, quindi il pulsante di arresto invia il suo arresto di emergenza (`POST /work/machines/{id}/emergency-stop`): il lavoro termina e la macchina resta bloccata finché un amministratore non la sblocca. Prima della prima lettura della flotta lo schermo invia entrambi gli arresti.
* **La barra mostra dove si trova una macchina CNC, in sola lettura:** con `machine_kind = cnc` lo schermo legge `GET /work/machines/{id}/position` di `server_machine` a ogni lettura della flotta e mostra la posizione di lavoro X, Y, Z in mm. Da qui non si muove nulla. Trattini, mai un numero vecchio, quando la risposta manca, non è completa o i dati sono vecchi; a un server che rifiuta si chiede solo ogni tanto. Scritto e provato su un computer; non visto su un modulo né con un server reale.
* **Pausa, ripresa e cambio utensile:** il pulsante di pausa trattiene il lavoro sul server (non lo annulla mai) e un pulsante lo lascia proseguire; a un cambio utensile, un pulsante risponde una volta cambiato l'utensile. Un lavoro di foratura o fresatura si ferma alla fine del foro o del percorso in corso e attende con la testa lontana; Riprendi lo lascia continuare e, con il mandrino fermo, chiede due volte, ogni volta con la sua frase. L'arresto è inviato da un task a parte, al lavoro che il server mostra sulla macchina (anche uno avviato dal desktop), con tre tentativi e una breve attesa, e anche la pressione dell'arresto hardware lo invia; se non può essere inviato, lo schermo lo dice. Scritto e provato su un computer; il firmware non è mai stato eseguito su un modulo.
* **Programmi G-code dalla scheda:** un file `.nc`, `.gcode` o `.tap` viene inviato a EH3D-SERVER come lavoro G-code a sé (mai abbinato a uno di foratura o fresatura) che resta pronto; l'operatore lo avvia dal gate, può metterlo in pausa e riprenderlo (il server trattiene i lavori G-code), e uno fermato prosegue tramite il server dalle righe già eseguite. Il server controlla il programma rispetto alla macchina e lo rifiuta con il suo motivo su una macchina che non accetta G-code. Scritto e provato su un computer; il firmware non è mai stato eseguito su un modulo. Mentre un lavoro che riparte attende prima del primo movimento, lo schermo avvisa che lasciandolo andare la macchina torna al punto in cui si era fermata e avvia il mandrino che il programma aveva acceso; quando il server non riprende da solo, lo schermo mostra il motivo.
* **La barra del cambio utensili (regole e controlli):** su una macchina il cui modello dice ATC, ogni utensile del lavoro riceve un posto nella barra (da 1 a 14, prima le punte piccole); l'avvio viene rifiutato con una frase finché un utensile non ha posto, un posto non è definito o due utensili ne condividono uno (`rack_check`); la richiesta del lavoro porta i posti e il concatenamento di foratura e fresatura (`request_version` 2, `rack_chain`; un server che la rifiuta riceve di nuovo il lavoro senza di essi); e una foratura che termina con una fresatura ancora da fare è una fase a sé, con il suo avviso (`sound_stage`) e una riga che dice che segue la fresatura (`stage_window`), non la fine del lavoro. La finestra per scegliere i posti a mano non è ancora su questo schermo.
* **Conferma prima del movimento:** un movimento o un ordine al mandrino mostra cosa farà e aspetta un tocco, con un limite di tempo; una nuova richiesta o un collegamento perso la scarta.
* **Otto lingue, anche a voce:** inglese, spagnolo, italiano, tedesco, francese, portoghese europeo, cinese e giapponese nelle schermate, negli avvisi parlati e negli ordini vocali.
* **Sicuro di default:** ogni interruttore di sicurezza ha la sua impostazione e parte nella posizione prudente: ordini vocali spenti, conferma vocale spenta, conferma attiva, arresto hardware richiesto.
* **La tastiera giusta per ogni impostazione:** un numero si scrive su un tastierino numerico che conosce l'intervallo e i decimali di quell'impostazione (le frecce lo spostano di un'unità, un valore fuori intervallo non è accettato); un testo, come l'indirizzo del server o il token, su una tastiera completa con i tasti della lingua in uso (dieresi, accenti, tilde, cediglia), con un maiuscolo di una lettera e un livello di simboli; interruttori ed elenchi non hanno bisogno di tastiera.
* **Pulsanti con simbolo:** il pad di movimento, l'origine, il mandrino, pausa, avvio, arresto e le risposte a una domanda usano simboli e la lettera dell'asse al posto delle parole, con i colori del programma desktop (verde per avviare, blu per la pausa, rosso per fermare).
* **Avvisi registrati:** la fine di un lavoro e la richiesta di utensile possono essere dette da una voce registrata, nella lingua e nel genere impostati (`sound_finish = voice:es:f`), dalla cartella `voices` della scheda; le registrazioni sono quelle di EH3D-BUNGARD-GUI. L'altoparlante non è ancora collegato nel firmware.
* **Il lavoro viene seguito di nuovo dopo un riavvio:** da quando l'operatore avvia un lavoro, lo schermo conserva nella flash quale è (il suo id, la macchina, il suo nome); dopo un'interruzione di corrente o un riavvio segue lo stesso lavoro, la lettura successiva del server dice se è ancora in corso, aspetta a un cambio utensile o è finito, e il pulsante annulla lo lascia. Il lavoro vive nel server. Scritto e testato su un computer; il firmware non è mai stato eseguito su un modulo.
* **Il tipo di macchina:** `machine_kind` nel file delle impostazioni (`cnc`, `laser` o `pnp`) decide cosa lo schermo può ordinare. Solo una macchina CNC ha il pulsante del mandrino, e il varco rifiuta un ordine al mandrino su un laser o su una macchina pick and place qualunque cosa dicano le altre impostazioni: lo schermo non fa mai partire un laser né avvia da solo una testa pick and place.
* **La testa di una macchina pick and place, sola lettura:** con `machine_kind = pnp` e una `server_machine`, la pagina della macchina mostra la salute del suo nodo testa e, finché EH3D-SERVER ha `pnp_head_outputs_enabled`, lo stato del dosatore di pasta e la percentuale degli attuatori. Lo schermo non ha alcun pulsante che li accenda o spenga. Provato solo su un computer.
* **Otto lingue sullo schermo:** i testi delle schermate (le schede, i pulsanti, i rifiuti della porta e, su una macchina CNC, l'intero controllo di qualità) sono scritti in inglese, spagnolo, italiano, tedesco, francese, portoghese del Portogallo, cinese e giapponese, nelle tabelle delle intestazioni, con font fatti solo per i caratteri che lo schermo può disegnare; la lingua si sceglie in un elenco scorrevole nelle impostazioni. Gli avvisi e i comandi vocali sono nelle stesse otto. Questi testi e font sono stati provati solo su un computer, non sullo schermo reale.
* **Lo schermo dice cosa non va e cosa è vecchio:** una riga di `hmi.cfg` che non si può usare viene mostrata sotto la barra superiore (quale riga, quale chiave e perché) invece di essere ignorata in silenzio, e il server viene controllato all'avvio (un avviso chiaro se non risponde sulla sua porta, `18200` per impostazione predefinita). La barra superiore indica connesso, nessuna connessione o altro server, e segna come vecchio ciò che lo schermo mostra quando il server non lo aggiorna da `stale_after_s` secondi. La conferma fa il conto alla rovescia fino all'annullamento (`confirm_timeout_ms`) e nomina l'ordine nella lingua dell'operatore; le note dell'applicazione sono testi nelle 8 lingue, non più stringhe in inglese. La versione del firmware è nella barra del titolo e nelle impostazioni, e ogni richiesta al server la porta negli header `User-Agent` e `X-EH3D-Client`. `sdkconfig.defaults` imposta il watchdog dei task, lo stack del task principale e il controllo di overflow dello stack, il firmware registra lo stack rimasto a ogni task e `tools/check_firmware_defaults.py` sorveglia queste impostazioni. Scritto e provato su un computer; non eseguito su un modulo.
* **Controllo qualità e avvisi, solo su una macchina CNC:** `machine_kind = cnc` aggiunge una sesta pagina con il verdetto del controllo del lavoro tramite la telecamera della testa di foratura (OK, NON OK o impossibile da giudicare), ciò che è stato trovato, l'anello di LED, il profilo e la calibrazione, tutto tramite EH3D-SERVER, e lo schermo dice il risultato a voce quando `sound_check_ok` e `sound_check_bad` sono impostati (un bip o una voce registrata). Un laser o una macchina pick and place non ha né la pagina né questi avvisi, e gli avvisi di fine lavoro e di cambio utensile funzionano su ogni tipo di macchina. Scritto e provato su un computer; non visto su uno schermo reale.

## 🔒 Sicurezza e protezione

| Minaccia | Difesa |
|---|---|
| Un tocco o un ordine vocale che muove la macchina per errore | un movimento chiede una conferma sullo schermo con limite di tempo; un ordine vocale la chiede sempre; un sì parlato conferma solo con l'impostazione `voice_confirm` attiva (spenta di default) |
| Lo schermo inizia a muovere con l'arresto hardware premuto | l'arresto hardware è un blocco: premuto, o rilasciato ma non confermato sullo schermo, ogni movimento e ordine al mandrino è rifiutato e ciò che attendeva è scartato; un arresto premuto mentre attende una conferma la annulla |
| Una macchina non pronta | nulla si muove con il collegamento non armato, con l'ingresso di arresto hardware non collegato (`hw_stop_required`, attivo di default) o con il limite del mandrino a 0 |
| Una parola detta scambiata per un ordine | gli ordini vengono da un breve elenco fisso per lingua, mai da testo libero; una parola che contiene solo un ordine (`stopwatch`) non è un ordine; gli ordini vocali sono spenti finché l'operatore non li attiva |
| Un errore di battitura nelle impostazioni | un valore fuori intervallo o una chiave sconosciuta viene segnalata e resta il valore sicuro di default; nessun interruttore si apre per errore |
| Un segreto nel firmware o nel repository | nulla di segreto è compilato; il token è un'impostazione nella sua partizione e non viene mai mostrato né registrato |

**Ciò che non è difeso:** lo schermo non è un dispositivo di sicurezza e non può togliere l'azionamento della macchina; deve farlo da solo l'arresto hardware. Lo schermo non ha mai girato su un modulo, quindi oggi non muove alcuna macchina: il suo client di EH3D-SERVER è provato solo su un computer e i suoi movimenti a mano vanno al server solo con l'interruttore `jog_send` (spento di serie) e gli ordini del mandrino non hanno ancora un collegamento. Il riconoscimento vocale è provato come testo; il percorso reale del microfono (cancellazione dell'eco, rumore, accenti) non è stato provato. Chi ha il modulo in mano può cambiare il file delle impostazioni.

## 🔌 Interfacce

| Interfaccia | Che cos'è | Dove |
|---|---|---|
| File delle impostazioni | `hmi.cfg` nella partizione `config`: righe `chiave = valore`; vedi `hmi.cfg.example` e la tabella sopra | `core/hmi_config.hpp` |
| Ingresso arresto hardware | un GPIO (`HMI_HW_STOP_GPIO` in menuconfig), cablato a massa con il suo pull-up; di fabbrica un contatto normalmente chiuso, quindi un filo rotto vale come premuto (`hw_stop_normally_open` per uno normalmente aperto) | `main/board_p4.cpp` |
| Display touch | JD9365 MIPI-DSI 800x1280 tramite LVGL 9; touch: GT911, o GSL3680 con la tabella che fornisci tu (docs/HARDWARE.md) | `main/module_p4.c`, `main/ui.cpp` |
| Suono | codec ES8311 con amplificatore per altoparlante, per la riproduzione; il microfono non viene avviato, ancora nulla registra | `main/module_p4.c` |
| microSD | la radice della scheda in `/sdcard`: si elencano e leggono file di foratura, fresatura, Gerber, DXF e ZIP e si scrivono rapporti; si accettano solo nomi di file semplici | `core/sdfiles.hpp`, `main/module_p4.c` |
| EH3D-SERVER | HTTP con il token di accesso: `GET /api/v1/fleet` ogni `poll_s` secondi, `POST /api/v1/machines/:id/jobs`, `POST /api/v1/jobs/:id/start`, `confirm` e `cancel` Accede come applicazione `hmi` (`POST /api/v1/auth/login`, con `server_user` e `server_password`), rinnova l'accesso nell'ultimo quarto della sua vita e dimentica il token su un 401; mostra i rifiuti del server per codice nella lingua dell'operatore; legge `GET /api/v1/work/machines` e mostra il `detail` delle macchine dei plugin, in rosso se una è bloccata o in allarme. `GET /api/v1/work/machines/:id/position` (CNC) Con il secondo passaggio attivo, lo schermo chiede il codice di sei cifre su un tastierino (non su una postazione con `login_without_code`; un codice di recupero non si può digitare). | `core/server_link.hpp`, `core/machine_position.hpp`, `main/server_link.cpp` |
| Impostazioni del server | `GET /api/v1/settings/contract` ogni `settings_poll_s` secondi (accesso da amministratore; fino a 1 MiB di risposta); se il contratto in tempo reale non si legge, lo schermo mostra la copia che porta, in sola lettura; la modifica di una di sette impostazioni (`PUT /api/v1/settings/values`, accesso da amministratore, un tastierino numerico o Attivo/Spento e una domanda) è disattivata di default (vedi [docs/SETTINGS_CONTRACT.md](docs/SETTINGS_CONTRACT.md)) | `core/settings_contract.hpp`, `core/settings_page.hpp` |
| Valori in vigore senza essere amministratore | `GET /api/v1/settings/values` ogni `settings_values_poll_s` secondi con l'`ETag` dell'ultima risposta in `If-None-Match` (qualsiasi accesso, pochi KB e mai oltre 16 KiB; un `304` costa pochi byte); la pagina mostra i valori con i testi della copia che porta, in sola lettura, non conserva alcun segreto né percorso del computer e avvisa se il `contract_hash` del server non è l'hash della copia | `core/settings_values.hpp` |

## ⚙️ Configurazione

Tutto ciò che si regola è una riga di `hmi.cfg` (copia `hmi.cfg.example` nella partizione `config`); un valore fuori intervallo viene segnalato nel registro e resta il valore di default. I valori qui sotto sono quelli di default; ogni default di sicurezza è quello prudente.

| Impostazione | Default | Intervallo | Cosa fa |
|---|---|---|---|
| `language` | `en` | `en es it de fr pt zh ja` | la lingua delle schermate e della voce |
| `confirm_moves` | on | on / off | chiede conferma per muovere: spegnere solo sul banco |
| `confirm_timeout_ms` | 8000 | 1000 - 60000 | quanto attende una conferma |
| `jog_max_mm` | 20 | 1 - 200 | il movimento manuale più lungo che lo schermo invia |
| `jog_send` | off | on / off | inviare al server i movimenti del pannello manuale come spostamenti della macchina (un passo alla volta; una freccia tenuta premuta non viene mai inviata) |
| `spindle_max_rpm` | 24000 | 0 - 65535 | la velocità massima del mandrino richiesta (0: non avvia mai il mandrino) |
| `spindle_rpm` | 12000 | 0 - 65535 | i giri che chiede il pulsante del mandrino (0: la velocità del lavoro); il varco li riduce a ciò che il mandrino dà |
| `spindle_over` | clip | clip / refuse | un ordine con più giri di quelli che il mandrino dà: ridotto alla sua velocità massima con avviso, oppure rifiutato |
| `drill_format` | ask | ask / mils / inch-2.4-tz / inch-2.4-lz / metric-3.3-tz / metric-3.3-lz | il formato numerico di una foratura che non lo dichiara; inviato come `drill_format` del lavoro. Si sceglie anche nelle impostazioni dello schermo fino al prossimo avvio |
| `hw_stop_required` | on | on / off | comanda la macchina solo con l'ingresso di arresto hardware collegato e rilasciato |
| `hw_stop_normally_open` | off | on / off | il pulsante di arresto ha un contatto normalmente aperto (di fabbrica: normalmente chiuso); un filo rotto allora non viene rilevato |
| `voice_orders` | off | on / off | accetta ordini vocali |
| `voice_confirm` | off | on / off | accetta un sì parlato come conferma di un movimento |
| `token` | none | 8 - 64 characters | il token di accesso al server; solo scrittura, mai mostrato né registrato |
| `orientation` | `auto` | `auto landscape portrait` | in verticale o in orizzontale; `auto` segue come è montato il modulo |
| `poll_s` | 3 | 1 - 60 | ogni quanto lo schermo chiede la flotta al server |
| `server_user` | nessuno | fino a 64 caratteri | il nome con cui lo schermo accede, come l'applicazione `hmi`; senza di esso usa `token` |
| `server_password` | nessuna | fino a 128 caratteri | solo scrittura, mai mostrata né registrata; l'accesso richiede nome e password |
| `server_station_key` | nessuna | `eh3dst_...`, fino a 128 caratteri | solo scrittura: la chiave della postazione di questo schermo (Studio la registra in Sicurezza, Postazioni); con essa l'accesso conta come fatto alla macchina, cosa che il server richiede per avviare un lavoro con `auth_start_needs_station` acceso |
| `server_timeout_s` | 15 | 1 - 120 | quanto può durare un tentativo di una richiesta al server |
| `server_retries` | 2 | 0 - 5 | quanti tentativi in più dopo un guasto di rete; una richiesta che crea qualcosa non viene mai inviata due volte dopo un timeout |
| `server_plain_local` | off | on / off | HTTP in chiaro verso un nome `.local`; off: un tale nome richiede `server_tls` e `server_pin` |
| `server_mdns` | off | on / off | cercare il server sulla rete locale; questo schermo non ha ancora un resolver, l'indirizzo è `server_host` |
| `stale_after_s` | 15 | 2 - 3600 | i dati mostrati sono segnati come vecchi quando il server non li aggiorna da questi secondi |
| `settings_contract` | on | on / off | leggere ogni tanto il contratto del server e mostrare le sue impostazioni nella pagina delle impostazioni (leggere non cambia nulla) |
| `settings_poll_s` | 600 | 30 - 86400 | ogni quanto si rilegge il contratto; dopo un errore si riprova dopo questo tempo, mai oltre cinque minuti |
| `settings_values` | on | on / off | un accesso che non è di amministratore legge la vista leggera dei valori in vigore (`GET /api/v1/settings/values`) invece di mostrare solo la copia; off: si prova solo il contratto completo |
| `settings_values_poll_s` | 30 | 5 - 3600 | ogni quanto si chiede la vista leggera; con lo stesso `ETag` il server risponde `304` senza corpo |
| `settings_write` | off | on / off | SICUREZZA: lo schermo può cambiare un'impostazione del server (serve anche un accesso da amministratore e la chiave in `settings_write_keys`) |
| `settings_write_keys` | none | fino a 32 nomi di chiave | SICUREZZA: le chiavi che lo schermo può cambiare, tra le sette che può inviare (`keep_jobs`, `keep_tasks`, `work_keep`, `notifications_keep`, `events_ping_s`, `printer_poll_s`, `tasks_enabled`); qualsiasi altra chiave non viene mai inviata; none = nessuna chiave |
| `settings_block_running` | on | on / off | SICUREZZA: nessuna modifica di un'impostazione del server mentre un lavoro è in corso o in attesa |
| `table_width_mm` | 0 | 0 - 5000 | la larghezza del tavolo della macchina per l'avviso di una scheda che non entra; 0 = quella che dice il server (la corsa meno lo scostamento) |
| `table_depth_mm` | 0 | 0 - 5000 | la profondità del tavolo; 0 = quella che dice il server |

## 🚀 Avvio rapido

Servono un compilatore C++17 e CMake per i test sul computer, ed ESP-IDF 5.5.5 per il firmware (il target ESP32-P4 del modulo).

```bash
build.bat            # the host tests (Windows)  -  ./build.sh on Linux
python -I tools/ci_validate.py
```

Ogni versione pubblicata contiene le immagini del firmware compilate in GitHub Actions (nessuna è stata scritta o provata su un modulo); per compilarne una, `idf.py set-target esp32p4 && idf.py build` crea l'immagine e una partizione chiamata `config` contiene `hmi.cfg`.

## 🧪 Test

I test sul computer (`build.bat` o `./build.sh`, poi `ctest`) sono diciotto programmi e passa tutto: `test_hmi` (3399 controlli) su file delle impostazioni, varco (l'arresto passa sempre, blocco dell'arresto hardware, conferma, tempo limite e giro dell'orologio, regole vocali, interruttori), ordini e avvisi vocali e testi delle schermate in otto lingue; e `test_workflow` (473 controlli) su orientamento e tocco, file della scheda (tipi, nomi sicuri, ordinamento), lettore JSON, richieste e risposte del server e flusso di un lavoro dalla scheda alla fine. Altri due programmi coprono le tastiere (`test_keyboard`, 181 controlli: ogni impostazione ha la sua tastiera, gli intervalli del tastierino sono quelli del file delle impostazioni, i decimali, il segno, le frecce, la tastiera completa di ogni lingua, il maiuscolo, i simboli e la lunghezza) e gli avvisi registrati (`test_notices`, 92 controlli: l'impostazione, il file di ogni lingua e genere). Altri tre programmi: `test_machine` (55 controlli: i tipi di macchina, il rifiuto del mandrino e la frase in ogni lingua), `test_quality` (389 controlli: le richieste, la lettura del rapporto, ogni rilievo) e `test_locales` (i testi delle otto lingue: ogni chiave ha un testo in ciascuna, nulla è vuoto o troppo lungo, e ogni carattere che un testo può disegnare è nell'intervallo dei font generati). Un altro programma, `test_status` (390 controlli: il rapporto su `hmi.cfg`, lo stato del collegamento e l'età dei dati, le note, gli ordini con il conto alla rovescia e l'identificazione del client). Il programma `test_rack` (119 controlli) copre la barra del cambio utensili: i posti, il concatenamento di foratura e fresatura, la richiesta della seconda versione, un server che non concatena, l'attesa dei posti prima di un avvio, la fine di una fase e le impostazioni della barra. Il programma `test_more` copre le piccole regole dello schermo: le lingue e le loro lingue di riserva, i file audio che un operatore mette sulla scheda, gli avvisi, la memoria del lavoro in corso, la rotazione del pannello e i file della scheda. Un altro programma, `test_sim` (1824 controlli), esegue lo schermo contro un server simulato che si guasta (nessuna risposta, una pagina del router, un rifiuto, un 503, una risposta troncata), con una tempesta di guasti a seme fisso. Un altro programma, `test_session` (7896 controlli), copre l'accesso come applicazione `hmi` e il suo rinnovo nell'ultimo quarto della vita, l'oblio del token su un 401, i nuovi tentativi (una richiesta che crea qualcosa non viene mai inviata due volte dopo un timeout), le impostazioni di connessione, il testo dei codici di rifiuto del server nelle otto lingue delle tabelle e le macchine dei plugin con il loro dettaglio. Un altro programma, `test_settings` (296442 controlli), copre le impostazioni del server: la copia del contratto che lo schermo porta (183 impostazioni in 18 gruppi, ciascuna con i suoi testi in otto lingue e un controllo che lo schermo conosce), la stessa copia scritta come la scrive il server e riletta dal codice che legge la risposta in tempo reale, i documenti che lo schermo non capisce (sola lettura), il controllo e le verifiche di ogni tipo, chi può cambiare cosa (niente di default), i passi di una modifica (due volte per un'impostazione rischiosa, una terza per un valore che il server giudica meno restrittivo del consigliato, mai a voce), le risposte del server per codice e una tempesta di guasti con seme fisso contro un server simulato. Lo stesso programma copre la vista leggera dei valori in vigore: la risposta come la scrive il server, l'`ETag` e il `304` contro un server simulato, l'hash del contratto rispetto alla copia, i segreti e i percorsi che non vengono mai conservati, le risposte troncate, troppo lunghe, di un altro schema o ostili, il ruolo che decide cosa si legge e una tempesta con seme di ruoli e guasti. Un altro programma, `test_touch` (17 controlli), copre la tabella del controller touch e i suoi pacchetti di dati. Un altro programma, `test_screen_net`, copre la rete dello schermo: quale collegamento si usa, i nomi e le password accettati, il comando `wifi` della console, le attese e i testi in otto lingue. Un altro, `test_parity`, copre ciò che lo schermo condivide con il programma desktop: la barra del cambio utensili, la scheda del lavoro in corso, le fasi di un lavoro, il pannello che muove la macchina a mano e le loro impostazioni. L'ultimo, `test_tls_pin`, verifica la chiave fissata di HTTPS con catene di certificati vere; viene compilato solo dove è installato mbedTLS, e la CI lo compila sempre. Accanto, `test_server_link` esegue i socket del collegamento (`main/server_link.cpp`) con sostituti del client HTTP; viene compilato dove lo è `test_tls_pin`, e non con MSVC.

Autotest per il giorno in cui lo schermo incontra l'hardware: `python tools/selftest.py` controlla `hmi.cfg.example` (o `--cfg FILE`) con le regole del firmware e avvia un server finto sulla porta 18200 per verificare che le sue risposte siano quelle che lo schermo si aspetta; con `--server HOST:PORTA` pone le stesse domande a un server reale usando solo GET. Non invia nulla all'hardware. I suoi test girano nella CI (`python -I -m unittest discover -s tools -p "test_*.py"`). I passi manuali sullo schermo sono in [docs/HARDWARE_CHECKLIST.md](docs/HARDWARE_CHECKLIST.md).

## 🏗️ Compilazione e rilascio

La versione vive in `eh3d.project.json` e ogni versione ha la sua voce in [CHANGELOG.md](CHANGELOG.md). `build.sh` / `build.bat` compilano ed eseguono i test sul computer e `test.sh` / `test.bat` eseguono i controlli del repository. Le immagini del firmware di una versione sono compilate dal workflow `firmware-build` in GitHub Actions e pubblicate con il loro SHA-256 e la firma.

## 🩺 Risoluzione dei problemi

| Sintomo | Cosa fare |
|---|---|
| Nulla si muove e lo schermo dice che l'arresto hardware è premuto o non confermato | Rilascia il pulsante e premi il pulsante di conferma sullo schermo: un arresto rilasciato non si cancella da solo. |
| Lo schermo dice che la macchina non è armata | In questa versione non c'è ancora il collegamento con la macchina; il varco rifiuta ogni movimento finché un collegamento non la arma. |
| Lo schermo dice che l'ingresso di arresto hardware non è collegato | Collega il pulsante di arresto al pin impostato in menuconfig (`HMI_HW_STOP_GPIO`), oppure spegni `hw_stop_required` solo sul banco. |
| Un ordine vocale non fa nulla | Gli ordini vocali sono spenti di default: imposta `voice_orders = on`. Quelli che muovono o girano chiedono un tocco sullo schermo se `voice_confirm` non è attivo. |

## 📂 Struttura del repository

<p align="center">
  <img src="images/repository-structure.svg" alt="Struttura del repository EH3D-NODE-HMI-GUI" width="100%">
</p>

<details>
<summary>Versione testuale dell'albero</summary>

```text
EH3D-NODE-HMI-GUI/
├── core/
│   ├── hmi_config.hpp lang.hpp                       il file delle impostazioni e i suoi valori sicuri
│   ├── gate.hpp                                      il varco: conferma, blocco dell'arresto
│   ├── machine.hpp                                   il tipo di macchina
│   ├── voice.hpp                                     ordini e avvisi vocali in otto lingue
│   ├── orientation.hpp sdfiles.hpp                   layout verticale e orizzontale, file della scheda
│   ├── server_link.hpp workflow.hpp job_memory.hpp   client del server e flusso di un lavoro
│   ├── machine_position.hpp                          dov'è una CNC, sola lettura
│   ├── settings_contract.hpp settings_page.hpp       le impostazioni del server dal suo contratto
│   ├── settings_values.hpp                           la vista leggera dei valori
│   ├── job_tools.hpp                                 gli utensili di un file e quelli disattivati
│   ├── rack.hpp stage_notice.hpp                     la barra del cambio utensili e l'avviso di fase
│   ├── quality.hpp                                   il controllo qualità e l'anello di LED
│   ├── gsl3680.hpp                                   la tabella del touch e i pacchetti
│   ├── ui_text.hpp keyboard.hpp notices.hpp          testi, tastiere e avvisi
│   ├── locales.hpp locales_gen.hpp font_ranges.hpp   le otto lingue e intervalli dei font
│   └── wav.hpp                                       le registrazioni e i segnali acustici degli avvisi
├── main/
│   ├── app_main.cpp                                  avvio, impostazioni, il ciclo del varco
│   ├── ui.cpp ui.hpp                                 le schermate LVGL e il pulsante di arresto
│   ├── fonts/                                        i font: dal latino al giapponese
│   ├── board_p4.cpp board.hpp                        il modulo: display, suono, ingresso di arresto
│   ├── module_p4.c module_p4.h                       i driver di ogni parte del modulo
│   ├── touch_gsl3680.cpp                             il controller touch GSL3680
│   ├── server_link.cpp server_link.hpp               i socket del client del server
│   └── idf_component.yml Kconfig.projbuild           elenco dei componenti e pin di menuconfig
├── tests/                                            test su computer di impostazioni, varco, voce e testi delle schermate
├── locales/                                          i nomi delle otto lingue
├── profiles/                                         profili di impostazioni di altre schermate, come quella di Bungard
├── docs/                                             le note hardware e le fonti dei due disegni
├── tools/                                            controllo CI, README e strumenti dei disegni
├── CMakeLists.txt                                    il progetto ESP-IDF
├── partitions.csv                                    la mappa della flash con due slot
├── hmi.cfg.example                                   ogni impostazione con il suo default e intervallo
├── sdkconfig.defaults                                impostazioni ESP-IDF per il modulo ESP32-P4
├── sdkconfig.board.p4                                il profilo di scheda con il Wi-Fi del modulo
├── net/                                              la radio: nessuna, o l'ESP32-C6 (p4)
├── dependencies.lock                                 le versioni esatte dei componenti
├── images/                                           banner e le immagini di Architettura e Struttura del repository
├── .github/                                          workflow di CI e di rilascio, modelli di issue e pull request
├── build.sh build.bat                                compila ed esegue i test su computer in un pannello dal vivo
├── eh3d.project.json                                 manifesto: versione, ruolo, maturità e comando di compilazione
├── CHANGELOG.md                                      cosa è cambiato in ogni versione
├── SECURITY.md SUPPORT.md                            come segnalare una vulnerabilità e dove chiedere
├── CONTRIBUTING.md CODE_OF_CONDUCT.md LICENSE        come contribuire, codice di condotta e licenza
└── bump_manifest_version.py                          utilità di versione del manifesto
```

</details>

## 🗺️ Roadmap e limiti noti

**Limiti noti oggi**

* Nulla ha girato su un modulo: il firmware si compila, ma non è stato scritto né provato; la temporizzazione del pannello e i comandi di inizializzazione sono quelli predefiniti del driver JD9365 e potrebbero servire quelli di questo pannello.
* Lo schermo raggiunge la macchina solo tramite un lavoro di EH3D-SERVER; i suoi movimenti a mano (spostamento, origine, un posto salvato) passano dal varco e poi, solo con l'interruttore `jog_send` acceso (spento di serie), vanno al server come spostamenti della macchina, un asse alla volta; una freccia tenuta premuta non viene mai inviata, e uno spostamento che fallisce a metà fa dimenticare allo schermo dove si trova la testa. Gli ordini del mandrino non hanno ancora un collegamento. Il client del server e la scheda non hanno mai girato su un modulo.
* I pin dell'arresto hardware, della retroilluminazione e dell'amplificatore vanno verificati sullo schema dell'unità. Il touch è un GT911, o un GSL3680 con una tabella che fornisci tu (qui non è distribuita); nessuno dei due è stato provato su un modulo.
* Il riconoscitore vocale e l'altoparlante non sono ancora nel firmware; ordini e avvisi sono provati come testo.
* La logica dei programmi desktop (formati, controller, flotta) non è riutilizzata: le schermate seguono il programma desktop, ma le regole sono riscritte in C++.

**Prossimi passi**

* Compilare il firmware e avviare il modulo: display, touch e suono.
* Scrivere il collegamento con EH3D-SERVER e con il nodo e riempire le altre schede delle schermate.
* Aggiungere il riconoscitore vocale e l'altoparlante e provarli con cancellazione dell'eco.
* Collegare un vero pulsante di arresto e provare il blocco su una macchina.

## 🌍 Lingue

Il README e i testi esistono in inglese, spagnolo, francese, italiano, tedesco, cinese, giapponese e portoghese europeo.

## 🔗 Progetti correlati

* [EH3D-DRILLPRO](https://github.com/JuanenRac/EH3D-DRILLPRO): il programma desktop che le schermate seguono
* [EH3D-ROUTEPRO](https://github.com/JuanenRac/EH3D-ROUTEPRO): il programma di fresatura; condivide il file di macchina e la libreria del protocollo
* [EH3D-SERVER](https://github.com/JuanenRac/EH3D-SERVER): il centro della famiglia: esegue i lavori di ogni client
* [EH3D-NODE-BUNGARD](https://github.com/JuanenRac/EH3D-NODE-BUNGARD): il nodo sulla porta seriale dell'unità di controllo della macchina
* [EH3D-COMMON](https://github.com/JuanenRac/EH3D-COMMON): le parti comuni della famiglia (formati, controller, flotta, temi)

## 📚 Documentazione

* Le impostazioni: `hmi.cfg.example` elenca ogni chiave con il suo default e l'intervallo.
* L'hardware: i pin del modulo e le note che accompagnano la demo del produttore, in `docs/HARDWARE.md`.
* Le impostazioni del server sullo schermo, cosa può cambiare e cosa non fa mai: `docs/SETTINGS_CONTRACT.md`.
* [Registro delle modifiche](CHANGELOG.md)

## 🤝 Contribuire e comunità

* Prima di una pull request esegui i test sul computer (`./build.sh` o `build.bat`) e `python -I tools/ci_validate.py`: tutto deve passare. Vedi [CONTRIBUTING.md](CONTRIBUTING.md) e il [codice di condotta](CODE_OF_CONDUCT.md).
* Il README esiste in otto lingue: una modifica del testo si fa in tutti e otto i file, e i due disegni nascono da `docs/architecture.json` e `docs/structure.json` con `tools/make_architecture.py` e `tools/make_structure.py`.
* Nulla che permetta allo schermo di muovere una macchina cambia senza un test del varco che lo copra e una nota di ciò che è stato osservato sull'hardware.
* Segnala una vulnerabilità in privato: [SECURITY.md](SECURITY.md). Domande, idee e segnalazioni: electrohobby3d@gmail.com ([SUPPORT.md](SUPPORT.md)).

## 👤 AUTORE

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## 📜 LICENZA

Software: GPL-3.0-or-later. Vedi [LICENSE](LICENSE). I progetti hardware della suite usano la CERN OHL-S.
