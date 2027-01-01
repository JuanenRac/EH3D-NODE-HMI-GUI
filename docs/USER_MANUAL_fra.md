# EH3D-NODE-HMI-GUI: manuel d'utilisation

[English](USER_MANUAL.md) · [Español](USER_MANUAL_spa.md) · [Deutsch](USER_MANUAL_deu.md) · **Français** · [Italiano](USER_MANUAL_ita.md) · [日本語](USER_MANUAL_jpn.md) · [中文](USER_MANUAL_zho.md) · [Português](USER_MANUAL_por.md)

**[Guide de câblage et de flashage](WIRING_AND_FLASHING_fra.md)**

L'écran tactile générique de 10,1 pouces (Guition JC8012P4A1C, ESP32-P4) pour CNC, laser ou machine de placement. Client d'EH3D-SERVER avec le même code que l'écran Bungard ; `machine_kind` et les profils de réglages choisissent l'affichage. Seule une CNC a la broche et le contrôle visuel ; l'écran ne tire jamais un laser ni ne démarre une tête de placement.

État : règles testées sur ordinateur contre un serveur simulé ; les images se construisent. **Jamais écrit ni exécuté sur un module, ni relié à un vrai serveur ou une machine.**

## Câblage

**Toutes les broches et liaisons ci-dessous sont celles que définit le code. Aucune n'a été vérifiée sur une carte réelle : les considérer comme non confirmées et les contrôler avec le schéma de la carte et un multimètre.**

Broches tirées de la démo du fabricant du module (nouvelle variante de dalle). Rien n'est relié à la machine hormis une entrée d'arrêt facultative.

| Signal | GPIO |
|---|---|
| I2C SDA / SCL | 7 / 8 |
| I2S MCLK / SCLK / LRCK / DOUT / DIN | 13 / 12 / 10 / 9 / 11 |
| LCD reset | 27 |
| Touch reset / INT | 22 / 21 |
| Backlight (HMI_BACKLIGHT_GPIO) | 23 |
| Amplifier (HMI_AMP_GPIO) | 20 |
| Stop (HMI_HW_STOP_GPIO) | -1 |

- Entrée d'arrêt : d'usine un contact **normalement fermé** vers la masse (rappel) : appui ou fil coupé = arrêt. Avec un bouton normalement ouvert, mettez `hw_stop_normally_open = on` ; un fil coupé n'est alors pas vu. Les releases jusqu'à la 0.2.1 la lisent comme normalement ouverte ; à partir de la 0.2.2, elle est lue comme normalement fermée. Le bouton qui coupe l'entraînement doit être un circuit séparé, indépendant de l'écran.
- Un module à contrôleur tactile GSL3680 exige une table que vous fournissez : la convertir avec `python tools/gsl3680_table.py` en `gsl3680.fw` et la placer sur la carte ou dans la partition config. Elle n'est pas distribuée.

## Première mise en service

1. Prendre l'image de la release ou construire avec `idf.py set-target esp32p4` puis `idf.py build`.
2. Dans menuconfig, fixer `HMI_HW_STOP_GPIO`. Avec `hw_stop_required = on` (défaut) et sans broche, l'écran refuse de commander la machine.
3. Copier `hmi.cfg.example` en `hmi.cfg` et l'écrire dans la partition `config`. Les commentaires sur des lignes à part. Le dépôt n'a pas d'outil qui écrive cette partition.
4. Renseigner `server_host`, puis `token` ou `server_user` et `server_password` ; pour HTTPS `server_tls = on` et `server_pin`. Un nom en `.local` exige HTTPS : voir [le certificat](WIRING_AND_FLASHING_fra.md).
5. Une microSD porte les fichiers de travail (et des voix facultatives).
6. Fixer `machine_kind` (`cnc`, `laser` ou `pnp`) et ajouter un profil comme `profiles/bungard.cfg` s'il convient.

**Réseau.** Le module n'a pas de port Ethernet (le schéma du fabricant n'en montre aucun) : la seule liaison est donc le Wi-Fi de son ESP32-C6. L'image de la carte `p4` rejoint le réseau Wi-Fi indiqué sur l'écran (Réglages, `Wi-Fi: Configurer`) ou sur la console série (`wifi set "nom" "mot de passe"`, `wifi status`, `wifi forget`). Cette image compile mais n'a jamais tourné sur un module. Le mot de passe est conservé non chiffré dans la flash de l'écran, jamais dans `hmi.cfg`.

## Écrans

| Page | Signification |
|---|---|
| Machines et postes | La flotte lue sur le serveur toutes les `poll_s` secondes. |
| Travail | Fichiers de la carte, celui choisi, sa taille face à la table, envoi en travail en attente. |
| Machine | Démarrer, pause, arrêt, progression ; en CNC aussi la fiche du travail, la barre d'outils et les mouvements manuels. En placement, aussi le nœud de tête, le doseur et les actionneurs, en lecture seule. |
| Réglages | Langue, voix, luminosité, valeurs de `hmi.cfg` et réglages du serveur (lecture seule sauf activation). |
| Visionneuse | Encore une fiche vide. |

La barre du haut montre la liaison et signale les données anciennes. Un mouvement ou ordre de broche ouvre une confirmation à compte à rebours. Une ligne de `hmi.cfg` inutilisable s'affiche sous la barre.

## Interfaces

L'écran n'offre pas d'API. Il appelle EH3D-SERVER (port 18200) pour la flotte, les travaux et les arrêts ; entre autres :

```text
POST /auth/login
POST /work/machines/{id}/jog
GET  /api/v1/settings/contract
GET  /api/v1/settings/values
```

## Réglages

Une ligne `clé = valeur` dans `hmi.cfg` ; une valeur fausse est signalée et le défaut sûr reste. `hmi.cfg.example` liste toutes les clés et plages.

| Clé | Défaut | Signification |
|---|---|---|
| `machine_kind` | `cnc` | `cnc`, `laser` ou `pnp`. |
| `language / theme` | `en / forge` | Langue et thème. |
| `orientation` | `auto` | `auto`, `landscape`, `portrait` (`auto` est en paysage tant qu'il n'y a pas de capteur d'inclinaison). |
| `brightness_percent / idle_dim_s` | `80 / 120` | Luminosité et atténuation. |
| `server_host / server_port` | `— / 18200` | Le serveur ; vide : rien n'est commandé. Sans TLS, seulement une adresse privée ; un nom `.local` exige TLS. |
| `server_tls / server_pin` | `off / —` | HTTPS avec clé publique épinglée. |
| `server_plain_local` | `off` | On : HTTP en clair vers un nom `.local` (le jeton circule en clair). |
| `server_machine` | — | Machine du serveur. |
| `token` | — | Jeton, écriture seule. |
| `server_user / server_password` | — | Connexion en tant qu'application `hmi`. Avec la seconde étape activée, l'écran demande le code à six chiffres sur un pavé (pas sur un poste avec `login_without_code` ; un code de secours ne peut pas y être saisi). |
| `server_station_key` | — | Clé de poste, pour qu'un démarrage compte comme fait à la machine. |
| `confirm_moves / confirm_timeout_ms` | `on / 8000` | Confirmation des mouvements et de la broche. |
| `jog_max_mm` | `20` | Jog maximal, mm. |
| `jog_send` | `off` | Envoyer au serveur les mouvements manuels. |
| `spindle_max_rpm / spindle_rpm / spindle_over` | `24000 / 12000 / clip` | Vitesse maximale (0 : jamais), demandée, `clip` ou `refuse`. |
| `drill_format` | `ask` | Format des fichiers de perçage qui n'en déclarent pas. |
| `hw_stop_required` | `on` | Exiger l'entrée d'arrêt câblée. |
| `hw_stop_gpio` | `-1` | GPIO du bouton d'arrêt (2..5, 28..33, 46..53) ; `-1` : la broche choisie à la compilation de l'image. La liste des broches n'est pas confirmée : la vérifier sur une carte avec le schéma du module. |
| `hw_stop_normally_open` | `off` | Contact du bouton d'arrêt normalement ouvert au lieu de fermé. |
| `link_idle_ms / stale_after_s` | `3000 / 15` | Liaison inactive et âge des données. |
| `stop_retries / stop_retry_ms` | `10 / 1000` | Nouvelles tentatives d'un arrêt non parvenu. |
| `settings_write / settings_write_keys` | `off / —` | Autoriser la modification des réglages serveur (administrateur). |
| `voice_alerts / voice_orders / voice_confirm` | `on / off / off` | Annonces, ordres et « oui » vocaux. |
| `jog_block_running / jog_limits / jog_safe_z` | `on / on / on` | Pas de mouvement pendant un travail, limites, lever Z d'abord. |
| `jog_board_z_mm` | `0` | Profondeur de la plaque sous l'origine ; 0 : Z ne bouge pas à la main. |
| `rack_places / rack_check` | `1-14 / on` | Places du changeur et leur contrôle. |
| `table_width_mm / table_depth_mm` | `0 / 0` | Taille de la table ; 0 : celle du serveur. |
| `server_timeout_s / server_retries` | `15 / 2` | Durée d'un essai et essais après une panne réseau. |
| `tool_bar / rack_chain / stage_window` | `on / on / on` | Fiche du travail, enchaînement de la barre, fenêtre entre les programmes. |
| `clock_utc_offset_min` | `0` | Minutes depuis UTC de l'heure de fin. |
| `volume_percent` | `60` | Volume des avis. |
| `sound_finish / sound_tool_change / sound_stage` | `off / off / off` | Avis : fin du travail, changement d'outil, fin du perçage. |
| `sound_check_ok / sound_check_bad` | `off / off` | Avis du contrôle visuel. |
| `jog_steps / jog_step / jog_continuous` | `0.01, 0.1, 1, 10, 50 / 1 / off` | Pas du déplacement manuel, le premier, flèche maintenue. |
| `jog_speed_slow / jog_speed_medium / jog_speed_fast / jog_speed` | `300 / 1200 / 3000 / medium` | Vitesses du déplacement manuel, mm/min. |
| `jog_chunk_mm / jog_clearance_mm / jog_below_board_mm` | `2 / 5 / 0` | Tronçon d'une flèche maintenue, hauteur pour traverser la carte, profondeur dessous (mm). |
| `settings_contract / settings_poll_s` | `on / 600` | Lire les réglages du serveur. |
| `settings_values / settings_values_poll_s / settings_block_running` | `on / 30 / on` | Vue légère de ces réglages ; aucun changement pendant un travail. |
| `theme`, `idle_dim_s`, `link_idle_ms`, `voice_alerts`, `mic_gain_percent`, `server_mdns` | — | Lus, mais **encore sans effet** : l'écran ne s'assombrit pas. |

## Sécurité et comportement à l'arrêt

- Arrêt, pause et information passent toujours. Un arrêt depuis l'écran, la voix ou l'entrée verrouille jusqu'à acquittement à l'écran, bouton relâché.
- L'arrêt a sa propre tâche et est réessayé (`stop_retries`) ; s'il ne peut être transmis, l'écran le dit. **Un arrêt par réseau peut échouer : utiliser le bouton matériel.**
- Ce que l'écran dit d'un arrêt est ce que le serveur a répondu : envoyé, rien à arrêter, refusé ou non transmis. Une requête acceptée ne prouve pas que la machine s'est arrêtée. Une ligne rouge reste tant qu'aucun arrêt n'est arrivé à coup sûr.
- Un arrêt annule aussi les ordres qui attendaient dans l'écran : un démarrage, une reprise ou un « outil changé » donnés avant et pas encore envoyés (la liaison était occupée) ne sont pas envoyés, et l'écran le dit. Si l'un d'eux était déjà en route, l'arrêt est renvoyé derrière lui.
- Une liaison sans TLS (`server_tls = off`, d'origine) porte une marque fixe en haut, un œil et `HTTP` : le jeton et le mot de passe circulent en clair sur le réseau local.
- Les réglages montrent, sous la version, la mémoire libre de l'écran ; elle est relue à chaque ouverture de la page.
- Une machine que le serveur dit n'être qu'un modèle (rien de réel ne bouge) met une seule marque en haut, un `S`, tant qu'elle est la machine de l'écran.
- Mouvements et broche demandent confirmation ; un ordre vocal toujours, et les ordres vocaux sont coupés.
- Sans entrée d'arrêt câblée (avec `hw_stop_required`) rien ne commande la machine.
- Une flèche maintenue n'est jamais envoyée ; un mouvement interrompu fait oublier la position à l'écran.
- Les réglages du serveur ne changent qu'avec `settings_write`, une clé listée et un administrateur ; jamais à la voix.
- **Cet écran n'est pas un système de sécurité.**

## Codes d'erreur

Raisons pour lesquelles l'écran refuse un ordre (affichées traduites) :

| Code | Signification |
|---|---|
| `HardwareStop` | Arrêt enfoncé ou non acquitté. |
| `NoHardwareStop` | Aucune entrée d'arrêt câblée. |
| `NotArmed` | Machine non armée. |
| `VoiceOrdersOff` | Ordres vocaux coupés. |
| `SpindleDisabled` | `spindle_max_rpm = 0`. |
| `NoSpindleHere` | Ce type de machine n'a pas de broche. |
| `SpindleTooFast` | Au-delà de la limite et `spindle_over = refuse`. |
| `JobRunning` | Un travail tourne : pas de mouvement manuel. |

Un refus du serveur s'affiche dans votre langue quand le code est connu ; un problème de `hmi.cfg` nomme ligne, clé et motif.

## Dépannage

| Symptôme | Que vérifier ou faire |
|---|---|
| Écran allumé sans tactile. | Module GSL3680 sans `gsl3680.fw` ; voir le journal. La table d'une autre dalle donne de fausses positions. |
| Pas de connexion. | Vérifier ce que dit la ligne Wi-Fi des Réglages (voir Première mise en service) ; puis `server_host`, port, règle d'adresse locale, empreinte. |
| Tout mouvement refusé. | Lire la raison : souvent la broche d'arrêt ou l'armement manquent. |
| Un réglage semble ignoré. | Lire la ligne sous la barre ; pas de commentaire `#` après une valeur. |
| Réglages serveur en lecture seule. | Il faut un administrateur avec `admin:policy` et `settings_write` ici et au serveur. |
| Fichier de perçage refusé. | Fixer `drill_format` ; le fichier ne déclare aucun format. |
| Données marquées anciennes. | Le serveur n'a rien mis à jour depuis `stale_after_s` ; le vérifier. |

## Limites

- Fichiers de 512 Ko au plus depuis la carte.
- Reconnaissance vocale et chemin haut-parleur absents du firmware.
- La liaison directe au nœud de la machine et les ordres de broche ne sont pas écrits.
- Pas de capteur d'inclinaison ; visionneuse vide.
- Le Wi-Fi de l'image n'a jamais été essayé sur un module, et il n'y a pas d'Ethernet.
- Le remplacement de l'écran Bungard par cet écran avec `profiles/bungard.cfg` n'a pas été essayé sur une dalle.

## Pas essayé sur du matériel

Affichage, tactile, son, carte, entrée d'arrêt, réseau, liaison serveur, mise à jour et retour arrière : rien n'a tourné sur un module.

Suivre HARDWARE_CHECKLIST.md ; `python tools/selftest.py` vérifie `hmi.cfg` sans aucun matériel.
