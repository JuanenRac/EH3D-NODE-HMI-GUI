<!-- =============================================================================
EH3D-NODE-HMI-GUI
Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
GPL-3.0-or-later - see LICENSE
============================================================================= -->

<p align="center">
  <img src="images/EH3D_BANNER.svg" alt="EH3D-NODE-HMI-GUI banner" width="100%">
</p>

# 🖥️ EH3D-NODE-HMI-GUI

<p align="center"><a href="README.md">🇺🇸 English</a> | <a href="README_spa.md">🇪🇸 Español</a> | 🇫🇷 <b>Français</b> | <a href="README_ita.md">🇮🇹 Italiano</a> | <a href="README_deu.md">🇩🇪 Deutsch</a> | <a href="README_zho.md">🇨🇳 中文</a> | <a href="README_jpn.md">🇯🇵 日本語</a> | <a href="README_por.md">🇵🇹 Português</a></p>

### Un écran tactile de 10,1 pouces avec un ESP32-P4 qui pilote seul une machine CNC, un laser ou une machine pick and place : les écrans et le déroulement des programmes de bureau, en huit langues, des alertes et des ordres vocaux, et un arrêt matériel qui ne passe pas par l'écran.

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL%203.0--or--later-blue.svg" alt="GPL 3.0 or later">
  <img src="https://img.shields.io/badge/Stack-C%2B%2B17%20%2B%20ESP--IDF-00599C.svg" alt="C++17 and ESP-IDF">
  <img src="https://img.shields.io/badge/Languages-8-00E5FF.svg" alt="Languages">
  <img src="https://img.shields.io/badge/Version-0.2.5-0f6cbd.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-scaffolding-FFB020.svg" alt="Maturity">
</p>

---

**Vérification d'honnêteté - ce qui tourne aujourd'hui :** les règles de l'écran sont écrites en C++17 et testées sur un ordinateur : le fichier de réglages avec ses valeurs sûres par défaut, la porte que tout déplacement et tout ordre de broche doit franchir (une confirmation à l'écran, le verrou de l'arrêt matériel, la liaison armée), les ordres et alertes vocaux en huit langues, les textes des écrans, les dispositions en portrait et en paysage, les fichiers de la microSD et le client d'EH3D-SERVER (les requêtes, la lecture de la flotte et le déroulement d'un travail depuis un fichier de la carte jusqu'à sa fin). Le firmware ESP-IDF avec les écrans LVGL est écrit pour le module Guition JC8012P4A1C et ses images sont compilées dans GitHub Actions et publiées avec chaque version, mais **il n'a pas été flashé ni exécuté sur un module** ; il n'a jamais parlé à un vrai serveur, et les déplacements de la machine elle-même (jog, origine) ne partent vers le serveur qu'avec l'interrupteur `jog_send` (éteint de série) ; la liaison directe avec le nœud n'est pas encore écrite.

---

> **État de sécurité (safety) et de sécurité informatique :** ceci n'est pas un système de sécurité (safety). L'arrêt qui protège les personnes et la machine est un bouton matériel qui coupe l'entraînement de lui-même, câblé à part de cet écran ; l'écran ne fait que le lire, l'afficher et refuser de déplacer quoi que ce soit tant qu'il est enfoncé ou non acquitté. Un déplacement ou un ordre de broche demande une confirmation à l'écran, un ordre vocal toujours, et les ordres vocaux sont désactivés jusqu'à ce que l'opérateur les active. N'utilisez pas cet écran pour conduire une machine avant que toute la chaîne ait été essayée sur une vraie. Le projet est indépendant : il n'est ni fabriqué, ni approuvé, ni soutenu par Bungard Elektronik ou Guition, et les noms de produits n'apparaissent que pour dire avec quelles machines et quels modules il est prévu de fonctionner.

## 📋 En un coup d'œil

| | |
|---|---|
| Version | `0.2.5` |
| Maturité | Échafaudage |
| Tests | 18 programmes de test sur ordinateur (381034 vérifications comptées) |
| Pile technique | C++17, ESP-IDF 5.5, LVGL 9, ESP32-P4 |
| Sur du matériel réel | Non : le firmware n'a été ni flashé ni exécuté sur un module et rien n'a été branché sur une machine |

**Aller à  :** [Présentation](#-présentation) · [Architecture](#-architecture) · [Démarrage rapide](#-démarrage-rapide) · [Tests](#-tests) · [Structure](#-structure-du-dépôt) · [Liés](#-projets-liés)

## 🚦 État du projet

Chaque ligne est une partie de ce dépôt et le feu dit où elle en est aujourd'hui. Elle est écrite d'après ce que le dépôt peut montrer (tests, compilations, exécutions), pas d'après ce qui est prévu.

🟢 Fait et vérifié · 🟡 Fonctionne, avec des limites connues · 🟠 À moitié fait ou pas encore vérifié · 🔴 Pas fait ou ne fonctionne pas

| Domaine | État | Ce que cela veut dire ici |
|---|---|---|
| Logiciel | 🟠 | Le projet ESP-IDF (ESP32-P4, LVGL 9, le fichier de réglages dans sa propre partition) est écrit et les versions publiées contiennent ses images ; aucune n'a été flashée sur un module. |
| Tests | 🟡 | 18 programmes de test sur ordinateur réussissent (`ctest`) : 381034 vérifications du fichier de réglages, de la porte, des ordres et alertes vocaux, des claviers, des avis enregistrés, du client du serveur et des textes des écrans en huit langues. |
| Règles de sécurité | 🟡 | Tout déplacement et tout ordre de broche passent par la porte : confirmation à l'écran, verrou de l'arrêt matériel que seul un acquittement à l'écran lève une fois le bouton relâché, aucun déplacement si la liaison n'est pas armée. Couvert par des tests ; jamais essayé avec un vrai bouton d'arrêt. |
| Voix | 🟡 | Les ordres et alertes vocaux sont reconnus et formulés en huit langues et testés comme du texte ; aucun micro ni haut-parleur n'a été utilisé. |
| Écrans | 🟠 | Les écrans machine, travail (microSD), machines et stations et réglages sont écrits, en paysage et en portrait, avec l'aspect du programme de bureau ; l'onglet vue est encore une carte vide. Il n'existe qu'un dessin de la mise en page, pas une capture d'un module. |
| Matériel réel | 🔴 | Aucun module n'a exécuté ce firmware, son client d'EH3D-SERVER n'est testé que sur un ordinateur et rien n'a été branché sur une machine. |
| Documentation | 🟡 | README en huit langues, la référence des réglages et les notes matérielles. |
| Serveur et carte | 🟡 | Les fichiers de la microSD (liste, noms sûrs, types), les requêtes à EH3D-SERVER, la lecture de la flotte et le déroulement d'un travail (l'envoyer prêt, le lancer par la porte, le suivre, répondre au changement d'outil) sont testés sur ordinateur avec des réponses du serveur écrites à la main ; les sockets et le pilote de la carte n'ont jamais tourné sur un module. |

## 🎯 Présentation

* La **porte** : tout déplacement et tout ordre de broche, par toucher ou par la voix, passe par un seul endroit qui décide de l'exécuter, de demander une confirmation ou de le refuser avec un motif ; un arrêt passe toujours.
* Le **fichier de réglages** `hmi.cfg` : chaque valeur ajustée (langue, luminosité, le serveur, les interrupteurs de sécurité, la voix) est une ligne d'un fichier dans sa propre partition, jamais un nombre dans le code ; une valeur hors plage est signalée et la valeur sûre par défaut reste.
* La **voix** : alertes parlées (travail terminé, changement d'outil, erreur, liaison perdue, arrêt matériel) et une courte liste fixe d'ordres vocaux en huit langues ; les ordres qui ne font qu'arrêter se comprennent dans une phrase, ceux qui déplacent ou font tourner doivent être dits en entier et demandent toujours une confirmation.
* Les **écrans** : la machine (jog, origine, broche, démarrage, arrêt), le travail, la vue, les machines et stations du serveur et les réglages, dans l'ordre et avec les noms du programme de bureau ; le bouton d'arrêt est toujours en haut.
* La **carte face à la table** et la **fin d'un travail** : quand on choisit sur la carte un fichier de perçage ou de détourage, la taille de sa boîte est comparée à la table de la machine (la course que donne le serveur moins le décalage, ou `table_width_mm` et `table_depth_mm` de `hmi.cfg`) ; une carte qui ne tient ni à plat ni tournée est signalée sur la page du travail avec sa taille et son dépassement, et le travail reste permis (le serveur refuse ce qui sort de la table). Un travail annulé ou en échec est montré comme tel avec le motif du serveur, n'est jamais pris pour terminé (aucun signal de fin) et est conservé pour reprendre à partir des trous déjà faits ; ce que le serveur note d'un travail qui demande plus que la broche ne donne est montré à sa création.
* Le **module** : le Guition JC8012P4A1C (ESP32-P4 avec 32 Mo de RAM externe, écran tactile MIPI-DSI de 10,1 pouces en 800x1280, un ESP32-C6 pour le Wi-Fi, le codec ES8311 avec amplificateur de haut-parleur et l'entrée micro ES7210). La dalle de l'unité est la nouvelle.
* **Debout ou couché :** le réglage `orientation` (`auto`, `landscape`, `portrait`) tourne l'image de la dalle : en paysage (1280 x 800) le travail, la vue en plan et le pavé de jog sont en trois colonnes au-dessus de la barre de position, en portrait (800 x 1280) ils s'empilent ; le toucher tombe où l'on touche l'écran dans les deux cas.
* **La microSD et le serveur, comme un seul flux :** la carte liste les fichiers de perçage et de défonçage ; l'écran envoie le fichier choisi à EH3D-SERVER comme un travail qui attend prêt, l'opérateur le lance par la porte, et la progression, les arrêts pour changement d'outil et la fin reviennent de la flotte en temps réel, comme dans les programmes de bureau et le nœud. La réponse du serveur pour chaque travail est enregistrée sur la carte.
* **Les outils du fichier et la broche :** quand un fichier est choisi, la page du travail montre ce qu'il contient (les outils, leur diamètre et le nombre de trous ou de découpes de chacun) et une pastille par outil : un appui le désactive ou le réactive, et le travail part au serveur sans lui (`skip_tools`) ; si tous les outils sont désactivés, rien n'est envoyé. Elle montre aussi la broche de la machine (`original` ou `vfd`) avec ses vitesses, comme le serveur les donne. Écrit et testé sur un ordinateur (`core/job_tools.hpp`) ; non vu sur un module.
* **La porte respecte la broche :** un ordre de broche porte les tours qu'il demande (`spindle_rpm`, ce que demande le bouton de la broche) et la porte ne le laisse jamais dépasser le plus petit de `spindle_max_rpm` et de la vitesse maximale de la broche que porte la machine, telle que le serveur la donne. Avec `spindle_over = clip` (par défaut) un ordre qui en demande plus est ramené à cette vitesse et l'écran le dit ; avec `refuse` il est refusé avec une raison. La confirmation montre les tours que la broche recevra vraiment. Écrit et testé sur un ordinateur ; non vu sur un module.
* **Un travail arrêté reprend :** quand un travail quitte la machine, l'écran demande au serveur comment il s'est terminé ; un travail annulé ou en échec est montré comme arrêté, avec les trous (découpes) qu'il a faits, et un bouton renvoie le même fichier avec `skip` égal à ce qui est déjà fait, de sorte que seul le reste est percé ou fraisé. Les outils désactivés le restent et le démarrage passe par la porte comme tout autre. Écrit et testé sur un ordinateur ; non vu sur un module. Quand le serveur répond à `resume-from` (il garde la demande de chaque travail), l'écran lui demande le nouveau travail au lieu de renvoyer le fichier, si bien qu'un travail reprend même après un redémarrage de l'écran et sans fichier ; le nouveau travail est seulement prêt, la page nomme le travail dont il reprend, et l'opérateur le démarre par la porte. Un ancien serveur (sans cette route) reçoit comme avant le fichier que l'écran garde.
* **Percer puis fraiser :** un fichier de perçage et un fichier de fraisage choisis l'un après l'autre sont deux programmes d'un même travail : quand le serveur dit que le perçage est terminé, le fraisage est créé et attend que l'opérateur le démarre, après le changement d'outil, et la page du travail nomme le programme suivant. Écrit et testé sur un ordinateur ; non vu sur un module.

## 🧩 Rôle dans EH3D

EH3D-NODE-HMI-GUI est l'écran propre de l'opérateur d'une machine CNC, d'un laser ou d'une machine pick and place (le même matériel qu'EH3D-NODE-BUNGARD-HMI) : il remplace le PC à côté de la machine et c'est un client de plus d'EH3D-SERVER, comme EH3D-DRILLPRO, EH3D-ROUTEPRO et EH3D-BUNGARD-GUI. Un travail que l'écran envoie depuis la microSD est planifié par le serveur et se trouve au même instant dans les programmes de bureau ; un travail lancé depuis un programme de bureau montre ici sa progression ; le serveur l'exécute sur la machine via le nœud de la machine. Les déplacements directs de l'écran (jog, origine) utiliseront le même nœud, et cette liaison n'est pas encore écrite.

## 🏛️ Architecture

<p align="center">
  <img src="images/architecture.svg" alt="Architecture de EH3D-NODE-HMI-GUI : qui l'utilise, ce qu'il contient et de quoi il dépend" width="100%">
</p>

Comment s'assemblent les parties de ce dépôt : qui lui parle, ce qu'il contient et de quoi il dépend. Le dessin est tiré de `docs/architecture.json` et vérifié par rapport au code.

## 🖼️ Captures d'écran

<p align="center">
  <img src="images/screenshots/screen-machine.png" alt="machine screen lying down" width="100%">
</p>

<p align="center"><em>L'écran de la machine en paysage, en anglais : le travail, la vue en plan et le pavé de jog en trois colonnes, la position et le bouton d'arrêt sur la barre. Un dessin de la mise en page à partir des textes du firmware, pas une capture d'un module.</em></p>

<p align="center">
  <img src="images/screenshots/screen-portrait.png" alt="machine screen standing up" width="40%">
</p>

<p align="center"><em>Le même écran en portrait, en allemand : les cartes s'empilent et la barre de position reste en bas.</em></p>

<p align="center">
  <img src="images/screenshots/screen-card.png" alt="files of the microSD card" width="100%">
</p>

<p align="center"><em>La page du travail (ici en italien) : les fichiers de perçage et de défonçage de la microSD, celui choisi et le bouton qui l'envoie au serveur comme un travail qui attend prêt.</em></p>

<p align="center">
  <img src="images/screenshots/screen-fleet.png" alt="machines and stations" width="100%">
</p>

<p align="center"><em>Machines et stations (ici en portugais) : toutes les machines du serveur par station, avec leur état et la progression de leur travail, comme les voient les programmes de bureau.</em></p>

<p align="center">
  <img src="images/screenshots/screen-confirm.png" alt="confirmation of a move" width="100%">
</p>

<p align="center"><em>Un déplacement demande une confirmation avant que rien ne se passe (ici en espagnol).</em></p>

<p align="center">
  <img src="images/screenshots/screen-stop.png" alt="hardware stop pressed" width="100%">
</p>

<p align="center"><em>L'arrêt matériel est enfoncé : l'écran le dit, grise les boutons qui déplacent et refuse de déplacer quoi que ce soit tant que le relâchement n'est pas acquitté (ici en japonais).</em></p>

## ✨ Fonctionnalités

* **Un arrêt qu'on ne peut pas oublier :** le bouton d'arrêt est toujours en haut et fonctionne toujours ; l'arrêt matériel se verrouille et seul un acquittement à l'écran, bouton relâché, le lève.
* **L'arrêt d'un laser dit quand il n'est pas arrivé :** avec `machine_kind = laser`, le bouton d'arrêt envoie l'arrêt d'urgence du serveur pour la machine (`POST /work/machines/{id}/emergency-stop`, avec ou sans travail) et garde l'annulation du travail comme secours pour un serveur antérieur à cette route ; quand la réponse dit que l'arrêt n'a pas atteint le contrôleur de la machine (`controller.sent` est faux), une ligne rouge reste à l'écran, dans les huit langues, jusqu'à ce qu'un arrêt arrive, et l'arrêt est retenté. Écrit et testé sur un ordinateur ; non vu sur un module.
* **L'arrêt d'une CNC du greffon `cnc` :** une telle machine n'a pas d'arrêt de machine sur le serveur, le bouton d'arrêt envoie donc son arrêt d'urgence (`POST /work/machines/{id}/emergency-stop`) : le travail se termine et la machine reste verrouillée jusqu'à ce qu'un administrateur la libère. Avant la première lecture de la flotte, l'écran envoie les deux arrêts.
* **La barre montre où se trouve une machine CNC, en lecture seule :** avec `machine_kind = cnc`, l'écran lit `GET /work/machines/{id}/position` de `server_machine` à chaque lecture de la flotte et affiche la position de travail X, Y, Z en mm. Rien n'est déplacé par ce moyen. Des tirets, jamais un ancien nombre, quand la réponse manque, est incomplète ou que les données sont anciennes ; un serveur qui refuse n'est interrogé que de temps en temps. Écrit et testé sur un ordinateur ; non vu sur un module ni face à un serveur réel.
* **Pause, reprise et changement d'outil :** le bouton de pause retient le travail sur le serveur (il ne l'annule jamais) et un bouton le laisse reprendre ; à un changement d'outil, un bouton y répond une fois l'outil changé. Un travail de perçage ou de défonçage s'arrête à la fin du trou ou du parcours en cours et attend la tête dégagée ; Reprendre le laisse continuer et, broche arrêtée, il demande deux fois, chaque fois avec sa propre phrase. L'arrêt est envoyé par une tâche à part, au travail que le serveur montre sur la machine (même lancé depuis le bureau), avec trois essais et une courte attente, et l'appui sur l'arrêt matériel l'envoie aussi ; s'il ne peut pas être envoyé, l'écran le dit. Écrit et testé sur un ordinateur ; le firmware n'a jamais tourné sur un module.
* **Programmes G-code depuis la carte :** un fichier `.nc`, `.gcode` ou `.tap` est envoyé à EH3D-SERVER comme un travail G-code à part (jamais associé à un travail de perçage ou de fraisage) qui attend prêt ; l'opérateur le démarre par le gate, peut le mettre en pause et le reprendre (le serveur retient les travaux G-code), et un travail arrêté reprend par le serveur à partir des lignes déjà faites. Le serveur vérifie le programme par rapport à la machine et le refuse avec son motif sur une machine qui n'accepte pas le G-code. Écrit et testé sur un ordinateur ; le firmware n'a jamais tourné sur un module. Tant qu'un travail qui reprend attend avant son premier mouvement, l'écran dit qu'en le laissant repartir la machine revient là où elle s'était arrêtée et démarre la broche que le programme avait en marche ; quand le serveur ne reprend pas de lui-même, l'écran montre sa raison.
* **La barre du changeur d'outils (règles et vérifications) :** sur une machine dont le modèle indique ATC, chaque outil du travail reçoit une place dans la barre (de 1 à 14, les petits forets d'abord) ; le démarrage est refusé avec une phrase tant qu'un outil n'a pas de place, qu'une place n'est pas définie ou que deux outils en partagent une (`rack_check`) ; la requête du travail porte les places et l'enchaînement du perçage et du fraisage (`request_version` 2, `rack_chain` ; un serveur qui la refuse reçoit de nouveau le travail sans elles) ; et un perçage qui se termine avec un fraisage à venir est une étape à part, avec son avis (`sound_stage`) et une ligne qui dit que le fraisage suit (`stage_window`), et non la fin du travail. La fenêtre pour choisir les places à la main n'est pas encore sur cet écran.
* **Confirmation avant le mouvement :** un déplacement ou un ordre de broche montre ce qu'il va faire et attend un toucher, avec une limite de temps ; une nouvelle demande ou une liaison perdue l'abandonne.
* **Huit langues, aussi à la voix :** anglais, espagnol, italien, allemand, français, portugais européen, chinois et japonais dans les écrans, les alertes parlées et les ordres vocaux.
* **Sûr par défaut :** chaque interrupteur de sécurité a son réglage et démarre dans sa position prudente : ordres vocaux désactivés, confirmation vocale désactivée, confirmation activée, arrêt matériel exigé.
* **Le bon clavier pour chaque réglage :** un nombre se saisit sur un pavé numérique qui connaît la plage et les décimales de ce réglage (les flèches le déplacent d'une unité, une valeur hors plage n'est pas acceptée) ; un texte, comme l'adresse du serveur ou le jeton, sur un clavier complet avec les touches de la langue utilisée (trémas, accents, tilde, cédille), avec une majuscule pour une lettre et une couche de symboles ; les interrupteurs et les listes n'ont pas besoin de clavier.
* **Boutons avec symbole :** le pavé de déplacement, l'origine, la broche, pause, démarrage, arrêt et les réponses à une question utilisent des symboles et la lettre de l'axe au lieu de mots, aux couleurs du programme de bureau (vert pour démarrer, bleu pour la pause, rouge pour arrêter).
* **Avis enregistrés :** la fin d'un travail et la demande d'outil peuvent être dites par une voix enregistrée, dans la langue et le genre réglés (`sound_finish = voice:es:f`), depuis le dossier `voices` de la carte ; les enregistrements sont ceux d'EH3D-BUNGARD-GUI. Le haut-parleur n'est pas encore câblé dans le firmware.
* **Le travail est suivi de nouveau après un redémarrage :** dès que l'opérateur lance un travail, l'écran garde dans sa flash lequel c'est (son id, la machine, son nom) ; après une coupure de courant ou un redémarrage il suit le même travail, la lecture suivante du serveur dit s'il tourne encore, attend à un changement d'outil ou est terminé, et le bouton annuler le laisse. Le travail lui-même vit dans le serveur. Écrit et testé sur un ordinateur ; le firmware n'a jamais tourné sur un module.
* **Le type de machine :** `machine_kind` dans le fichier de réglages (`cnc`, `laser` ou `pnp`) décide de ce que l'écran peut ordonner. Seule une machine CNC a le bouton de broche, et la barrière refuse un ordre de broche sur un laser ou une machine pick and place quoi que disent les autres réglages : l'écran ne déclenche jamais un laser et ne démarre jamais seul une tête pick and place.
* **La tête d'une machine de placement, en lecture seule :** avec `machine_kind = pnp` et une `server_machine`, la page de la machine montre la santé de son nœud de tête et, tant qu'EH3D-SERVER a `pnp_head_outputs_enabled`, l'état du doseur de pâte et le pourcentage des actionneurs. L'écran n'a aucun bouton qui les commande. Testé seulement sur un ordinateur.
* **Huit langues à l'écran :** les textes des écrans (les onglets, les boutons, les refus de la porte et, sur une machine CNC, toute la vérification de qualité) sont écrits en anglais, espagnol, italien, allemand, français, portugais du Portugal, chinois et japonais, dans les tables des en-têtes, avec des polices faites seulement pour les caractères que l'écran peut dessiner ; la langue se choisit dans une liste déroulante des réglages. Les avis et ordres vocaux sont dans les mêmes huit. Ces textes et polices n'ont été testés que sur un ordinateur, pas sur l'écran réel.
* **L'écran dit ce qui ne va pas et ce qui est périmé :** une ligne de `hmi.cfg` inutilisable s'affiche sous la barre du haut (quelle ligne, quelle clé et pourquoi) au lieu d'être ignorée en silence, et le serveur est vérifié au démarrage (un avis clair s'il ne répond pas sur son port, `18200` par défaut). La barre du haut indique connecté, pas de connexion ou autre serveur, et marque comme anciennes les données affichées quand le serveur ne les a pas mises à jour depuis `stale_after_s` secondes. La confirmation décompte jusqu'à son annulation (`confirm_timeout_ms`) et nomme l'ordre dans la langue de l'opérateur ; les notes de l'application sont des textes dans les 8 langues, plus des littéraux anglais. La version du firmware figure dans la barre de titre et dans les réglages, et chaque requête au serveur la porte dans les en-têtes `User-Agent` et `X-EH3D-Client`. `sdkconfig.defaults` fixe le watchdog des tâches, la pile de la tâche principale et la détection de débordement de pile, le firmware journalise la pile restante de chaque tâche et `tools/check_firmware_defaults.py` surveille ces réglages. Écrit et testé sur un ordinateur ; pas exécuté sur un module.
* **Contrôle qualité et avis, sur une machine CNC seulement :** `machine_kind = cnc` ajoute une sixième page avec le verdict du contrôle du travail par la caméra de la tête de perçage (OK, NON OK ou impossible à juger), ce qui a été trouvé, l'anneau de LED, le profil et l'étalonnage, le tout via EH3D-SERVER, et l'écran dit le résultat à voix haute quand `sound_check_ok` et `sound_check_bad` sont définis (un bip ou une voix enregistrée). Un laser ou une machine pick and place n'a ni la page ni ces avis, et les avis de fin de travail et de changement d'outil fonctionnent sur tout type de machine. Écrit et testé sur un ordinateur ; non vu sur un écran réel.

## 🔒 Sécurité et protection

| Menace | Défense |
|---|---|
| Un toucher ou un ordre vocal qui déplace la machine par accident | un déplacement demande une confirmation à l'écran avec une limite de temps ; un ordre vocal en demande toujours une ; un oui parlé ne confirme que si le réglage `voice_confirm` est activé (désactivé par défaut) |
| L'écran déplace pendant que l'arrêt matériel est enfoncé | l'arrêt matériel est un verrou : enfoncé, ou relâché mais non acquitté à l'écran, tout déplacement et tout ordre de broche sont refusés et ce qui attendait est abandonné ; un arrêt enfoncé pendant qu'une confirmation attend l'annule |
| Une machine pas prête | rien ne bouge si la liaison n'est pas armée, si l'entrée d'arrêt matériel n'est pas câblée (`hw_stop_required`, activé par défaut) ou si la limite de broche vaut 0 |
| Un mot parlé pris pour un ordre | les ordres viennent d'une courte liste fixe par langue, jamais d'un texte libre ; un mot qui ne fait que contenir un ordre (`stopwatch`) n'est pas un ordre ; les ordres vocaux sont désactivés jusqu'à ce que l'opérateur les active |
| Une faute de frappe dans les réglages | une valeur hors plage ou une clé inconnue est signalée et la valeur sûre par défaut reste ; aucun interrupteur ne s'ouvre par erreur |
| Un secret dans le firmware ou dans le dépôt | rien de secret n'est compilé ; le jeton est un réglage dans sa partition et n'est jamais affiché ni journalisé |

**Ce qui n'est pas défendu :** l'écran n'est pas un dispositif de sécurité et ne peut pas couper l'entraînement de la machine ; l'arrêt matériel doit le faire seul. L'écran n'a jamais tourné sur un module, il ne déplace donc aucune machine aujourd'hui : son client d'EH3D-SERVER n'est testé que sur un ordinateur et ses déplacements à la main ne partent vers le serveur qu'avec l'interrupteur `jog_send` (éteint de série) et les ordres de broche n'ont pas encore de liaison. La reconnaissance vocale est testée comme du texte ; le vrai chemin du micro (annulation d'écho, bruit, accents) n'a pas été essayé. Qui a le module en main peut changer le fichier de réglages.

## 🔌 Interfaces

| Interface | Ce que c'est | Où |
|---|---|---|
| Fichier de réglages | `hmi.cfg` dans la partition `config` : lignes `clé = valeur` ; voir `hmi.cfg.example` et le tableau ci-dessus | `core/hmi_config.hpp` |
| Entrée d'arrêt matériel | un GPIO (`HMI_HW_STOP_GPIO` dans menuconfig), câblé à la masse avec son pull-up ; contact normalement fermé d'usine, un fil coupé compte donc comme enfoncé (`hw_stop_normally_open` pour un contact normalement ouvert) | `main/board_p4.cpp` |
| Écran tactile | JD9365 MIPI-DSI 800x1280 via LVGL 9 ; tactile : GT911, ou GSL3680 avec la table que vous fournissez (docs/HARDWARE.md) | `main/module_p4.c`, `main/ui.cpp` |
| Son | codec ES8311 avec amplificateur de haut-parleur, pour la lecture ; le micro n'est pas démarré, rien n'enregistre encore | `main/module_p4.c` |
| microSD | la racine de la carte à `/sdcard` : les fichiers de perçage, de défonçage, Gerber, DXF et ZIP sont listés et lus, des rapports sont écrits ; seuls des noms de fichier simples sont acceptés | `core/sdfiles.hpp`, `main/module_p4.c` |
| EH3D-SERVER | HTTP avec le jeton d'accès : `GET /api/v1/fleet` toutes les `poll_s` secondes, `POST /api/v1/machines/:id/jobs`, `POST /api/v1/jobs/:id/start`, `confirm` et `cancel` Ouvre une session comme l'application `hmi` (`POST /api/v1/auth/login`, avec `server_user` et `server_password`), renouvelle la session dans le dernier quart de sa vie et oublie le jeton sur un 401 ; montre les refus du serveur par code dans la langue de l'opérateur ; lit `GET /api/v1/work/machines` et montre le `detail` des machines des greffons, en rouge quand l'une est verrouillée ou en alarme. `GET /api/v1/work/machines/:id/position` (CNC) Avec la seconde étape activée, l'écran demande le code à six chiffres sur un pavé (pas sur un poste avec `login_without_code` ; un code de secours ne peut pas y être saisi). | `core/server_link.hpp`, `core/machine_position.hpp`, `main/server_link.cpp` |
| Réglages du serveur | `GET /api/v1/settings/contract` toutes les `settings_poll_s` secondes (connexion d'administrateur ; jusqu'à 1 MiB de réponse) ; si le contrat en direct ne peut pas être lu, l'écran montre la copie qu'il porte, en lecture seule ; le changement de l'un de sept réglages (`PUT /api/v1/settings/values`, connexion d'administrateur, un pavé numérique ou Activé/Désactivé et une question) est désactivé par défaut (voir [docs/SETTINGS_CONTRACT.md](docs/SETTINGS_CONTRACT.md)) | `core/settings_contract.hpp`, `core/settings_page.hpp` |
| Valeurs en vigueur sans être administrateur | `GET /api/v1/settings/values` toutes les `settings_values_poll_s` secondes avec l'`ETag` de la dernière réponse dans `If-None-Match` (toute connexion, quelques Ko et jamais plus de 16 Kio ; un `304` coûte quelques octets) ; la page montre les valeurs avec les textes de la copie qu'elle porte, en lecture seule, ne garde ni secret ni chemin de l'ordinateur et avertit quand le `contract_hash` du serveur n'est pas le hash de la copie | `core/settings_values.hpp` |

## ⚙️ Configuration

Tout ce qui est ajusté est une ligne de `hmi.cfg` (copiez `hmi.cfg.example` dans la partition `config`) ; une valeur hors plage est signalée dans le journal et la valeur par défaut reste. Les valeurs ci-dessous sont celles par défaut ; chaque défaut de sécurité est le défaut prudent.

| Réglage | Défaut | Plage | Ce que ça fait |
|---|---|---|---|
| `language` | `en` | `en es it de fr pt zh ja` | la langue des écrans et de la voix |
| `confirm_moves` | on | on / off | demande une confirmation pour déplacer : à désactiver seulement sur le banc |
| `confirm_timeout_ms` | 8000 | 1000 - 60000 | combien de temps une confirmation attend |
| `jog_max_mm` | 20 | 1 - 200 | le plus long jog que l'écran envoie |
| `jog_send` | off | on / off | envoyer au serveur les déplacements du panneau manuel comme des jogs de la machine (un pas à la fois ; une flèche maintenue n'est jamais envoyée) |
| `spindle_max_rpm` | 24000 | 0 - 65535 | la vitesse de broche maximale demandée (0 : ne démarre jamais la broche) |
| `spindle_rpm` | 12000 | 0 - 65535 | les tours que demande le bouton de la broche (0 : la vitesse du travail) ; la porte les ramène à ce que donne la broche |
| `spindle_over` | clip | clip / refuse | un ordre qui demande plus de tours que la broche n'en donne : ramené à sa vitesse maximale avec avertissement, ou refusé |
| `drill_format` | ask | ask / mils / inch-2.4-tz / inch-2.4-lz / metric-3.3-tz / metric-3.3-lz | le format numérique d'un perçage qui ne le déclare pas ; envoyé comme `drill_format` du travail. Se choisit aussi dans les réglages de l'écran jusqu'au prochain démarrage |
| `hw_stop_required` | on | on / off | ne pilote la machine que si l'entrée d'arrêt matériel est câblée et relâchée |
| `hw_stop_normally_open` | off | on / off | le bouton d'arrêt a un contact normalement ouvert (usine : normalement fermé) ; un fil coupé n'est alors pas détecté |
| `voice_orders` | off | on / off | accepte les ordres vocaux |
| `voice_confirm` | off | on / off | accepte un oui parlé comme confirmation d'un déplacement |
| `token` | none | 8 - 64 characters | le jeton d'accès au serveur ; en écriture seule, jamais affiché ni journalisé |
| `orientation` | `auto` | `auto landscape portrait` | portrait ou paysage ; `auto` suit le montage du module |
| `poll_s` | 3 | 1 - 60 | à quelle fréquence l'écran demande la flotte au serveur |
| `server_user` | aucun | jusqu'à 64 caractères | le nom avec lequel l'écran ouvre une session, comme l'application `hmi` ; sans lui l'écran utilise `token` |
| `server_password` | aucun | jusqu'à 128 caractères | en écriture seule, jamais affiché ni journalisé ; la session demande le nom et le mot de passe |
| `server_station_key` | aucune | `eh3dst_...`, jusqu'à 128 caractères | en écriture seule : la clé du poste de cet écran (Studio l'enregistre dans Sécurité, Postes) ; avec elle la connexion compte comme faite à la machine, ce que le serveur exige pour lancer un travail quand `auth_start_needs_station` est activé |
| `server_timeout_s` | 15 | 1 - 120 | durée maximale d'un essai d'une requête au serveur |
| `server_retries` | 2 | 0 - 5 | combien d'essais de plus après un échec réseau ; une requête qui crée quelque chose n'est jamais envoyée deux fois après un délai dépassé |
| `server_plain_local` | off | on / off | HTTP en clair vers un nom en `.local` ; off : un tel nom exige `server_tls` et `server_pin` |
| `server_mdns` | off | on / off | chercher le serveur sur le réseau local ; cet écran n'a pas encore de résolveur, l'adresse est `server_host` |
| `stale_after_s` | 15 | 2 - 3600 | les données affichées sont marquées comme anciennes quand le serveur ne les a pas mises à jour depuis ce nombre de secondes |
| `settings_contract` | on | on / off | lire de temps en temps le contrat du serveur et montrer ses réglages sur la page des réglages (lire ne change rien) |
| `settings_poll_s` | 600 | 30 - 86400 | à quelle fréquence le contrat est relu ; après un échec on réessaie après ce délai, jamais plus tard que cinq minutes |
| `settings_values` | on | on / off | une connexion qui n'est pas administrateur lit la vue légère des valeurs en vigueur (`GET /api/v1/settings/values`) au lieu de n'afficher que la copie ; off : seul le contrat complet est essayé |
| `settings_values_poll_s` | 30 | 5 - 3600 | à quelle fréquence la vue légère est demandée ; avec le même `ETag` le serveur répond `304` sans corps |
| `settings_write` | off | on / off | SÉCURITÉ : l'écran peut changer un réglage du serveur (il faut aussi une connexion d'administrateur et la clé dans `settings_write_keys`) |
| `settings_write_keys` | none | jusqu'à 32 noms de clé | SÉCURITÉ : les clés que l'écran peut changer, parmi les sept qu'il peut envoyer (`keep_jobs`, `keep_tasks`, `work_keep`, `notifications_keep`, `events_ping_s`, `printer_poll_s`, `tasks_enabled`) ; toute autre clé n'est jamais envoyée ; none = aucune clé |
| `settings_block_running` | on | on / off | SÉCURITÉ : aucun changement d'un réglage du serveur pendant qu'un travail tourne ou attend |
| `table_width_mm` | 0 | 0 - 5000 | la largeur de la table de la machine pour l'avertissement d'une carte qui ne tient pas ; 0 = celle que dit le serveur (la course moins le décalage) |
| `table_depth_mm` | 0 | 0 - 5000 | la profondeur de la table ; 0 = celle que dit le serveur |

## 🚀 Démarrage rapide

Il faut un compilateur C++17 et CMake pour les tests sur ordinateur, et ESP-IDF 5.5.5 pour le firmware (la cible ESP32-P4 du module).

```bash
build.bat            # the host tests (Windows)  -  ./build.sh on Linux
python -I tools/ci_validate.py
```

Chaque version publiée contient les images du firmware compilées dans GitHub Actions (aucune n'a été flashée ni essayée sur un module) ; pour en compiler une, `idf.py set-target esp32p4 && idf.py build` produit l'image et une partition nommée `config` contient `hmi.cfg`.

## 🧪 Tests

Les tests sur ordinateur (`build.bat` ou `./build.sh`, puis `ctest`) sont dix-huit programmes et tout passe : `test_hmi` (3399 vérifications) sur le fichier de réglages, la porte (l'arrêt passe toujours, verrou de l'arrêt matériel, confirmation, délai et débordement de l'horloge, règles vocales, interrupteurs), les ordres et alertes vocaux et les textes d'écran en huit langues ; et `test_workflow` (473 vérifications) sur l'orientation et le toucher, les fichiers de la carte (types, noms sûrs, tri), le lecteur JSON, les requêtes et réponses du serveur et le déroulement d'un travail de la carte à sa fin. Deux autres programmes couvrent les claviers (`test_keyboard`, 181 vérifications : chaque réglage a son clavier, les plages du pavé sont celles du fichier de réglages, les décimales, le signe, les flèches, le clavier complet de chaque langue, la majuscule, les symboles et la longueur) et les avis enregistrés (`test_notices`, 92 vérifications : le réglage, le fichier de chaque langue et genre). Trois programmes de plus : `test_machine` (55 vérifications : les types de machine, le refus de la broche et la phrase dans chaque langue), `test_quality` (389 vérifications : les requêtes, la lecture du rapport, chaque constat) et `test_locales` (les textes des huit langues : chaque clé a un texte dans chacune, rien n'est vide ni trop long, et chaque caractère qu'un texte peut dessiner est dans la plage des polices générées). Un autre programme, `test_status` (390 vérifications : le rapport sur `hmi.cfg`, l'état de la liaison et l'âge des données, les notes, les ordres avec leur décompte et l'identification du client). Le programme `test_rack` (119 vérifications) couvre la barre du changeur d'outils : les places, l'enchaînement du perçage et du fraisage, la requête de la deuxième version, un serveur qui n'enchaîne pas, l'attente des places avant un démarrage, la fin d'une étape et les réglages de la barre. Le programme `test_more` couvre les petites règles de l'écran : les langues et leurs langues de repli, les fichiers de son qu'un opérateur met sur la carte, les avis, la mémoire du travail en cours, la rotation du panneau et les fichiers de la carte. Un autre programme, `test_sim` (1824 vérifications), fait tourner l'écran contre un serveur simulé qui tombe en panne (pas de réponse, une page de routeur, un refus, un 503, une réponse coupée), avec une tempête de pannes à graine fixe. Un autre programme, `test_session` (7896 vérifications), couvre la session comme l'application `hmi` et son renouvellement dans le dernier quart de sa vie, l'oubli du jeton sur un 401, les nouveaux essais (une requête qui crée quelque chose n'est jamais envoyée deux fois après un délai dépassé), les réglages de connexion, le texte des codes de refus du serveur dans les huit langues des tables et les machines des greffons avec leur détail. Un programme de plus, `test_settings` (296442 vérifications), couvre les réglages du serveur : la copie du contrat que porte l'écran (183 réglages en 18 groupes, chacun avec ses textes en huit langues et un contrôle que l'écran connaît), la même copie écrite comme le serveur l'écrit et relue par le code qui lit la réponse en direct, les documents que l'écran ne comprend pas (lecture seule), le contrôle et les vérifications de chaque type, qui peut changer quoi (rien par défaut), les étapes d'un changement (deux fois pour un réglage risqué, une troisième pour une valeur que le serveur juge plus laxiste que recommandé, jamais par la voix), les réponses du serveur par code et une tempête de pannes à graine fixe contre un serveur simulé. Le même programme couvre la vue légère des valeurs en vigueur : la réponse telle que le serveur l'écrit, l'`ETag` et le `304` face à un serveur simulé, le hash du contrat face à la copie, les secrets et chemins jamais conservés, les réponses coupées, trop longues, d'un autre schéma ou hostiles, le rôle qui décide ce qui est lu et une tempête à graine fixe de rôles et de pannes. Un programme de plus, `test_touch` (17 vérifications), couvre la table du contrôleur tactile et ses paquets de données. Un programme de plus, `test_screen_net`, couvre le réseau de l'écran : la liaison utilisée, les noms et mots de passe acceptés, la commande `wifi` de la console, les attentes et les textes en huit langues. Un autre, `test_parity`, couvre ce que l'écran partage avec le programme de bureau : la barre du changeur d'outils, la fiche du travail en cours, les étapes d'un travail, le panneau qui déplace la machine à la main et leurs réglages. Le dernier, `test_tls_pin`, vérifie la clé épinglée de HTTPS avec de vraies chaînes de certificats ; il n'est compilé que là où mbedTLS est installé, et la CI le compile toujours. À côté, `test_server_link` exécute les sockets de la liaison (`main/server_link.cpp`) avec des doublures du client HTTP ; il est compilé là où `test_tls_pin` l'est, et pas avec MSVC.

Autotest pour le jour où l'écran rencontre le matériel : `python tools/selftest.py` vérifie `hmi.cfg.example` (ou `--cfg FICHIER`) avec les règles du firmware et démarre un serveur factice sur le port 18200 pour vérifier que ses réponses sont celles que l'écran attend ; avec `--server HÔTE:PORT` il pose les mêmes questions à un vrai serveur, en GET uniquement. Il n'envoie rien au matériel. Ses tests tournent dans la CI (`python -I -m unittest discover -s tools -p "test_*.py"`). Les étapes manuelles sur l'écran sont dans [docs/HARDWARE_CHECKLIST.md](docs/HARDWARE_CHECKLIST.md).

## 🏗️ Compilation et publication

La version vit dans `eh3d.project.json`, et chaque version a son entrée dans [CHANGELOG.md](CHANGELOG.md). `build.sh` / `build.bat` compilent et lancent les tests sur ordinateur et `test.sh` / `test.bat` lancent les contrôles du dépôt. Les images du firmware d'une version sont compilées par le workflow `firmware-build` dans GitHub Actions et publiées avec leur SHA-256 et leur signature.

## 🩺 Dépannage

| Symptôme | Que faire |
|---|---|
| Rien ne bouge et l'écran dit que l'arrêt matériel est enfoncé ou non acquitté | Relâchez le bouton puis appuyez sur le bouton d'acquittement de l'écran : un arrêt relâché ne se lève pas tout seul. |
| L'écran dit que la machine n'est pas armée | Dans cette version il n'y a pas encore de liaison avec la machine ; la porte refuse tout déplacement tant qu'une liaison ne l'arme pas. |
| L'écran dit que l'entrée d'arrêt matériel n'est pas câblée | Câblez le bouton d'arrêt à la broche fixée dans menuconfig (`HMI_HW_STOP_GPIO`), ou désactivez `hw_stop_required` uniquement sur le banc. |
| Un ordre vocal ne fait rien | Les ordres vocaux sont désactivés par défaut : mettez `voice_orders = on`. Ceux qui déplacent ou font tourner demandent un toucher à l'écran sauf si `voice_confirm` est activé. |

## 📂 Structure du dépôt

<p align="center">
  <img src="images/repository-structure.svg" alt="Structure du dépôt EH3D-NODE-HMI-GUI" width="100%">
</p>

<details>
<summary>Version texte de l'arborescence</summary>

```text
EH3D-NODE-HMI-GUI/
├── core/
│   ├── hmi_config.hpp lang.hpp                       le fichier de réglages et ses valeurs sûres
│   ├── gate.hpp                                      la porte : confirmation, verrou d'arrêt
│   ├── machine.hpp                                   le type de machine
│   ├── voice.hpp                                     ordres et alertes vocaux en huit langues
│   ├── orientation.hpp sdfiles.hpp                   portrait et paysage, fichiers de la carte
│   ├── server_link.hpp workflow.hpp job_memory.hpp   client du serveur et déroulement d'un travail
│   ├── machine_position.hpp                          où est une CNC, lecture seule
│   ├── settings_contract.hpp settings_page.hpp       les réglages du serveur d'après son contrat
│   ├── settings_values.hpp                           la vue légère des valeurs
│   ├── job_tools.hpp                                 les outils d'un fichier et ceux désactivés
│   ├── rack.hpp stage_notice.hpp                     la barre du changeur d'outils et l'avis d'étape
│   ├── quality.hpp                                   le contrôle qualité et l'anneau de LED
│   ├── gsl3680.hpp                                   la table du tactile et ses paquets
│   ├── ui_text.hpp keyboard.hpp notices.hpp          textes, claviers et avis
│   ├── locales.hpp locales_gen.hpp font_ranges.hpp   les huit langues et plages de polices
│   └── wav.hpp                                       les enregistrements et les bips des avis
├── main/
│   ├── app_main.cpp                                  démarrage, réglages, la boucle de la porte
│   ├── ui.cpp ui.hpp                                 les écrans LVGL et le bouton d'arrêt
│   ├── fonts/                                        les polices : du latin au japonais
│   ├── board_p4.cpp board.hpp                        le module : écran, son, entrée d'arrêt
│   ├── module_p4.c module_p4.h                       les pilotes de chaque partie du module
│   ├── touch_gsl3680.cpp                             le contrôleur tactile GSL3680
│   ├── server_link.cpp server_link.hpp               les sockets du client du serveur
│   └── idf_component.yml Kconfig.projbuild           liste des composants et broches de menuconfig
├── tests/                                            tests sur ordinateur des réglages, de la porte, de la voix et des textes d'écran
├── locales/                                          les noms des huit langues
├── profiles/                                         profils de réglages d'autres écrans, comme celui de Bungard
├── docs/                                             les notes matérielles et les sources des deux images
├── tools/                                            contrôle CI, contrôle du README et outils des images
├── CMakeLists.txt                                    le projet ESP-IDF
├── partitions.csv                                    la répartition de la flash à deux emplacements
├── hmi.cfg.example                                   chaque réglage avec sa valeur par défaut et sa plage
├── sdkconfig.defaults                                réglages ESP-IDF pour le module ESP32-P4
├── sdkconfig.board.p4                                le profil de carte avec le Wi-Fi du module
├── net/                                              la radio : aucune, ou l'ESP32-C6 (p4)
├── dependencies.lock                                 les versions exactes des composants
├── images/                                           bannière et images d'Architecture et de Structure du dépôt
├── .github/                                          workflows de CI et de publication, modèles d'issues et de pull requests
├── build.sh build.bat                                compile et exécute les tests sur ordinateur dans un panneau en direct
├── eh3d.project.json                                 manifeste : version, rôle, maturité et commande de compilation
├── CHANGELOG.md                                      ce qui a changé dans chaque version
├── SECURITY.md SUPPORT.md                            signaler une vulnérabilité et poser des questions
├── CONTRIBUTING.md CODE_OF_CONDUCT.md LICENSE        contribuer, code de conduite et licence
└── bump_manifest_version.py                          utilitaire de version du manifeste
```

</details>

## 🗺️ Feuille de route et limites connues

**Limites connues aujourd'hui**

* Rien n'a tourné sur un module : le firmware se compile, mais il n'a été ni flashé ni essayé ; la temporisation de la dalle et ses commandes d'initialisation sont celles par défaut du pilote JD9365 et il faudra peut-être celles de cette dalle.
* L'écran n'atteint la machine que par un travail d'EH3D-SERVER ; ses déplacements à la main (jog, origine, un emplacement mémorisé) interrogent la porte puis, seulement avec l'interrupteur `jog_send` activé (éteint de série), partent vers le serveur comme des jogs de la machine, un axe à la fois ; une flèche maintenue n'est jamais envoyée, et un déplacement qui échoue à mi-chemin fait oublier à l'écran où est la tête. Les ordres de broche n'ont pas encore de liaison. Le client du serveur et la carte n'ont jamais tourné sur un module.
* Les broches de l'arrêt matériel, du rétroéclairage et de l'amplificateur sont à vérifier sur le schéma de l'unité. Le tactile est un GT911, ou un GSL3680 avec une table que vous fournissez vous-même (elle n'est pas distribuée ici) ; aucun n'a été essayé sur un module.
* Le reconnaisseur vocal et le haut-parleur ne sont pas encore dans le firmware ; les ordres et alertes sont testés comme du texte.
* La logique des programmes de bureau (formats, contrôleur, flotte) n'est pas réutilisée : les écrans suivent le programme de bureau, mais les règles sont réécrites en C++.

**La suite**

* Compiler le firmware et démarrer le module : écran, tactile et son.
* Écrire la liaison avec EH3D-SERVER et avec le nœud, et remplir les autres onglets des écrans.
* Ajouter le reconnaisseur vocal et le haut-parleur, et les essayer avec annulation d'écho.
* Câbler un vrai bouton d'arrêt et essayer le verrou sur une machine.

## 🌍 Langues

Le README et les textes existent en anglais, espagnol, français, italien, allemand, chinois, japonais et portugais européen.

## 🔗 Projets liés

* [EH3D-DRILLPRO](https://github.com/JuanenRac/EH3D-DRILLPRO): le programme de bureau que suivent les écrans
* [EH3D-ROUTEPRO](https://github.com/JuanenRac/EH3D-ROUTEPRO): le programme de défonçage ; partage le fichier de machine et la bibliothèque du protocole
* [EH3D-SERVER](https://github.com/JuanenRac/EH3D-SERVER): le centre de la famille : il exécute les travaux de chaque client
* [EH3D-NODE-BUNGARD](https://github.com/JuanenRac/EH3D-NODE-BUNGARD): le nœud sur le port série de l'unité de commande de la machine
* [EH3D-COMMON](https://github.com/JuanenRac/EH3D-COMMON): les parties communes de la famille (formats, contrôleur, flotte, thèmes)

## 📚 Documentation

* Les réglages : `hmi.cfg.example` liste chaque clé avec sa valeur par défaut et sa plage.
* Le matériel : les broches du module et les notes qui accompagnent la démo du fabricant, dans `docs/HARDWARE.md`.
* Les réglages du serveur sur l'écran, ce qu'il peut changer et ce qu'il ne fait jamais : `docs/SETTINGS_CONTRACT.md`.
* [Journal des modifications](CHANGELOG.md)

## 🤝 Contribuer et communauté

* Avant une pull request, lancez les tests sur ordinateur (`./build.sh` ou `build.bat`) et `python -I tools/ci_validate.py` : tout doit passer. Voir [CONTRIBUTING.md](CONTRIBUTING.md) et le [code de conduite](CODE_OF_CONDUCT.md).
* Le README existe en huit langues : une modification du texte se fait dans les huit fichiers, et les deux images sont dessinées depuis `docs/architecture.json` et `docs/structure.json` par `tools/make_architecture.py` et `tools/make_structure.py`.
* Rien de ce qui permet à l'écran de déplacer une machine ne change sans un test de la porte qui le couvre et une note de ce qui a été observé sur le matériel.
* Signalez une vulnérabilité en privé : [SECURITY.md](SECURITY.md). Questions, idées et signalements : electrohobby3d@gmail.com ([SUPPORT.md](SUPPORT.md)).

## 👤 AUTEUR

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## 📜 LICENCE

Logiciel : GPL-3.0-or-later. Voir [LICENSE](LICENSE). Les conceptions matérielles de la suite utilisent la CERN OHL-S.
