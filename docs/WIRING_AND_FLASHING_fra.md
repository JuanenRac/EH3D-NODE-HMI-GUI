# EH3D-NODE-HMI-GUI: guide de câblage et de flashage

[English](WIRING_AND_FLASHING.md) · [Español](WIRING_AND_FLASHING_spa.md) · [Deutsch](WIRING_AND_FLASHING_deu.md) · **Français** · [Italiano](WIRING_AND_FLASHING_ita.md) · [日本語](WIRING_AND_FLASHING_jpn.md) · [中文](WIRING_AND_FLASHING_zho.md) · [Português](WIRING_AND_FLASHING_por.md)

[Manuel d'utilisation](USER_MANUAL_fra.md)

> **Rien de ce qui est décrit ici n'a été essayé sur une carte, un module ou une machine.** Tout vient du code source, de ses réglages et des fichiers publiés. Vérifiez chaque broche avec le schéma de votre carte et un multimètre, retirez l'outil et gardez une main sur l'interrupteur général. Rien de cela n'est un système de sécurité.

*Traduction non relue par un locuteur natif ; la page anglaise fait référence.*

L'écran tactile générique de 10,1 pouces pour une CNC, un laser ou une machine de placement ; client d'EH3D-SERVER.

## 1. Ce qu'il faut

- Le module Guition JC8012P4A1C (ESP32-P4, 10,1 pouces, nouvelle variante de dalle).
- Un câble USB de données et un ordinateur avec Python. En option une carte microSD.

## 2. Carte et alimentation

**Vérifiez d'abord la révision de la puce.** L'image publiée déclare dans son en-tête une ESP32-P4 de révision **v3.1 à v3.99** ; un module avec une puce plus ancienne (v1.x) ne peut pas l'exécuter. Cette commande affiche la révision :

```powershell
py -m esptool --chip esp32p4 -p COM5 flash_id
```

Alimentez le module par sa prise USB. Le courant nécessaire et l'usage du connecteur de batterie n'ont pas été vérifiés.

## 3. Câblage : entrées et sorties

Écran, tactile et son sont câblés dans le module ; on n'ajoute que l'entrée d'arrêt facultative. Les broches viennent de la démo du fabricant et ne sont pas vérifiées :

| Signal | GPIO |
|---|---|
| I2C SDA / SCL | 7 / 8 |
| I2S MCLK / SCLK / LRCK / DOUT / DIN | 13 / 12 / 10 / 9 / 11 |
| Reset de l'écran | 27 |
| Reset / interruption tactile | 22 / 21 |
| Rétroéclairage (HMI_BACKLIGHT_GPIO) | 23 |
| Activation de l'amplificateur (HMI_AMP_GPIO) | 20 |
| Entrée d'arrêt (HMI_HW_STOP_GPIO) | -1 |

**Réseau.** Le module n'a pas de port Ethernet (le schéma du fabricant n'en montre aucun) : la seule liaison est donc le Wi-Fi de son ESP32-C6. L'image de la carte `p4` rejoint le réseau Wi-Fi indiqué sur l'écran (Réglages, `Wi-Fi: Configurer`) ou sur la console série (`wifi set "nom" "mot de passe"`, `wifi status`, `wifi forget`). Cette image compile mais n'a jamais tourné sur un module. Le mot de passe est conservé non chiffré dans la flash de l'écran, jamais dans `hmi.cfg`.

## 4. Arrêt physique

Les images publiées sont compilées avec `HMI_HW_STOP_GPIO = -1` : **aucun arrêt câblé**, donc avec `hw_stop_required = on` (défaut) l'écran refuse de commander la machine. Pour lire un bouton, compilez depuis les sources actuelles :

1. `idf.py set-target esp32p4`, puis `idf.py menuconfig`, menu `EH3D HMI` : fixez `HMI_HW_STOP_GPIO`. On ignore quelle broche du connecteur du module est libre : consultez son schéma.
2. Câblez un contact **normalement fermé (NC)** entre cette broche et la masse (la broche a une résistance de rappel).
3. `idf.py build`, puis `idf.py -p COM5 flash`.
4. Essai : acquittez boucle fermée, débranchez un fil (arrêt immédiat, déplacements refusés), redémarrez fil débranché (toujours arrêté).

- Les releases jusqu'à la 0.2.1 lisent le contact comme normalement **ouvert**, et un fil coupé n'est alors pas vu. À partir de la 0.2.2, il est lu comme normalement fermé.
- Avec un bouton NO, mettez `hw_stop_normally_open = on` ; un fil coupé n'est alors pas détecté.
- L'écran ne fait pas partie de la chaîne d'arrêt : le bouton doit couper le variateur par lui-même.

## 5. Flashage

Téléchargez `eh3d-node-hmi-gui-0.2.1-p4-complete.bin` et `eh3d-node-hmi-gui-0.2.1-p4-complete.bin.sha256` dans un même dossier depuis la [dernière release](https://github.com/JuanenRac/EH3D-NODE-HMI-GUI/releases/latest) (0.2.1 à la rédaction ; prenez les noms les plus récents).

Vérifiez le téléchargement dans PowerShell. Les deux valeurs doivent être égales ; sinon, n'utilisez pas le fichier.

```powershell
(Get-FileHash .\eh3d-node-hmi-gui-0.2.1-p4-complete.bin -Algorithm SHA256).Hash.ToLower()
Get-Content .\eh3d-node-hmi-gui-0.2.1-p4-complete.bin.sha256
```

Installez esptool, branchez la carte avec un câble USB de données et trouvez son port dans le Gestionnaire de périphériques (`COM5` est un exemple). Si le port n'apparaît pas, maintenez BOOT, appuyez sur RESET puis relâchez BOOT. `flash_id` doit répondre avant toute écriture.

```powershell
py -m pip install esptool
py -m esptool --chip esp32p4 -p COM5 flash_id
py -m esptool --chip esp32p4 -p COM5 write_flash 0x0 eh3d-node-hmi-gui-0.2.1-p4-complete.bin
```

L'image complète s'écrit à l'adresse `0x0` ; elle efface ce que l'écran avait enregistré (pas la partition des réglages à `0xC20000`). `-app.bin` est prévu pour les mises à jour par réseau, que cet écran ne fait pas encore.

Les fichiers `.sig` sont les signatures de la publication. Le firmware n'a pas de mise à jour propre et n'en vérifie aucune, le flashage par câble non plus : contrôlez donc le SHA-256.

Réglages : placez `hmi.cfg` dans la partition des réglages avec le générateur SPIFFS d'ESP-IDF (ESP-IDF requis ; cette voie n'a pas été essayée) :

```powershell
mkdir cfg
Copy-Item hmi.cfg.example cfg\hmi.cfg
notepad cfg\hmi.cfg
py $env:IDF_PATH\components\spiffs\spiffsgen.py 0x100000 cfg config.bin
py -m esptool --chip esp32p4 -p COM5 write_flash 0xC20000 config.bin
```

Dans `hmi.cfg`, les commentaires vont sur leurs propres lignes. `config.bin` contient votre jeton ou mot de passe : ne le partagez pas. Un module à contrôleur tactile GSL3680 a aussi besoin de `gsl3680.fw` (créé avec `python tools/gsl3680_table.py` à partir d'une table du fabricant non distribuée) sur la carte ou dans le dossier `cfg`.

Mettez `machine_kind` à `cnc`, `laser` ou `pnp` ; pour une Bungard, ajoutez les lignes de `profiles/bungard.cfg`.

### HTTPS : le certificat

**À partir de la prochaine version, un `server_host` en `.local` exige HTTPS.** Un écran réglé avec un tel nom sans TLS ne parle plus au serveur après la mise à jour, bouton d'arrêt compris, tant qu'il n'a pas le pin (ou qu'une adresse privée n'est pas écrite, ou `server_plain_local = on`). Gardez l'arrêt matériel à portée de main. Ces étapes n'ont pas été essayées sur un module réel.

1. Sur l'ordinateur du serveur, dans le dossier d'EH3D-SERVER, créez le certificat et placez le proxy HTTPS devant (détails dans `docs/DEPLOY.md` d'EH3D-SERVER ; mettez votre nom et votre adresse). Modifiez `/etc/caddy/Caddyfile` avec le même nom et la même adresse avant de recharger. Le script affiche le **pin de la clé** (44 caractères) :

```bash
sudo apt install caddy
sudo sh deploy/eh3d-cert.sh cm5.local 192.0.2.10
sudo cp deploy/Caddyfile.example /etc/caddy/Caddyfile
sudo systemctl reload caddy
```

2. Écrivez `tls_cert_file = /etc/eh3d-server/eh3d.crt` dans `server.cfg` et redémarrez le serveur. La page de sécurité de Studio (Clés) affiche aussi le pin.
3. Écrivez dans le `hmi.cfg` de l'écran :

```text
server_host = cm5.local
server_port = 443
server_tls = on
server_pin = <pin>
```

4. Écrivez `hmi.cfg` dans la partition des réglages avec les commandes ci-dessus (l'image remplace toute la partition : mettez `gsl3680.fw` dans le même dossier si le module en a besoin) et redémarrez l'écran.

Une ligne inutilisable est affichée sous la barre du haut. Le renouvellement du certificat garde la clé, le pin ne change donc pas.

## 6. Premier démarrage

1. Mettez le module sous tension. L'écran doit s'allumer ; sans `hmi.cfg` il utilise les valeurs sûres par défaut.
2. Une ligne de `hmi.cfg` inutilisable est affichée sous la barre du haut.
3. Touchez une page pour vérifier le tactile ; la langue se choisit dans `hmi.cfg`.
4. Lisez le journal série pour les avertissements (115200 bauds). La prise du module qui le porte n'est pas confirmée.

## 7. Comment vérifier

- L'écran s'allume, affiche la version du firmware et réagit au toucher.
- Avec une carte microSD, ses fichiers de travail sont listés.
- Le journal n'a ni `the display does not start` ni `no sound`.
- Sans arrêt câblé, tout ordre à la machine est refusé.
- Le fichier de réglages se vérifie sur un ordinateur, dans une copie du dépôt :

```powershell
python tools/selftest.py --cfg hmi.cfg
```

## 8. Ce qui n'est pas connu

- Les broches libres du connecteur du module, la broche de l'amplificateur et la prise de la console.
- Si les broches de rétroéclairage et de tactile correspondent à votre exemplaire et quel contrôleur tactile il porte.
- Si le Wi-Fi de l'image `p4` fonctionne : avec le firmware livré dans l'ESP32-C6 et avec la carte microSD utilisée en même temps.
