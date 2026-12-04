# 💊 Pilulier automatique

Pilulier à carrousel de 21 cases (7 jours × matin, midi, soir) qui s'ouvre tout seul à l'heure de chaque prise.
L'écran affiche les médicaments à prendre, une alarme sonne jusqu'à ce qu'on touche la touche « Pris ».

![Vue du pilulier](images/apercu_montage.png)

## Fonctions
- **Carrousel motorisé** (24BYJ48 + module ULN2003), mise en butée automatique au démarrage.
- **Écran TFT 1,8"** : jour, prise, liste des médicaments, état de l'accu.
- **Alarme sonore** (MAX98357A) et touche tactile TTP223.
- **Page web** (http://pilulier.local) : médicaments, horaires, modes, calage des cases, réglages.
- **Application Android** : modes en grosses tuiles (matin-midi-soir, matin-soir, matin, midi, soir, pause), bouton « J'ai pris », rappel **« Tu viens d'arriver, il faut que tu prennes ton médicament »** grâce à la présence du téléphone (Bluetooth).
- **Secteur USB-C ou accu 18650**, avec interrupteur d'accu.
- **Mises à jour automatiques** depuis ce dépôt (voir plus bas).

## Contenu
| Dossier | Contenu |
|---|---|
| `boitier/` | Modèle OpenSCAD réglable et pièces STL / 3MF (carrousel en 2 couleurs) |
| `firmware/Pilulier/` | Programme Arduino (`Pilulier.ino` + `page.h`) |
| `firmware/Test_*` | Petits programmes de test (écran, moteur) |
| `cablage/` | Schéma de câblage et guide de montage (PDF) |
| `application/source/` | Code de l'application Android |
| `release/` | Dernières versions : `Pilulier.apk`, `firmware.bin`, `version.json` |

## Installation
1. **Programme** : IDE Arduino, carte « ESP32S3 Dev Module », *USB CDC On Boot : Enabled*,
   *Partition Scheme : Minimal SPIFFS (1.9MB APP with OTA)*, *PSRAM : enabled*.
   Bibliothèques : Adafruit ST7735 and ST7789, Adafruit GFX, U8g2_for_Adafruit_GFX, NimBLE-Arduino.
   Mot de passe de téléversement par Wi-Fi : `pilulier`.
2. **Application** : installer [`release/Pilulier.apk`](release/Pilulier.apk) sur le téléphone
   (autoriser les sources inconnues), accepter Bluetooth et notifications.

## Mises à jour automatiques
- **Le pilulier** lit `release/version.json` toutes les 6 heures. Si `firmware` est plus récent que sa version,
  il télécharge `release/firmware.bin` et redémarre dessus. Jamais pendant une alarme ni 15 minutes autour d'une prise.
  Bouton « Mettre à jour maintenant » dans la page web (Réglages).
- **L'application** lit le même fichier au démarrage. Si `app_code` est plus grand que le sien, elle affiche
  « Nouvelle version » avec un bouton **Installer** (Android demande toujours une confirmation).

### Publier une nouvelle version
1. Augmenter `FW_VERSION` dans `Pilulier.ino` et/ou `versionCode` / `versionName` dans `AndroidManifest.xml`.
2. Remplacer `release/firmware.bin` (le `.bin` exporté par l'IDE : Croquis > Exporter les binaires compilés)
   et/ou `release/Pilulier.apk` (signé avec la **même clé** que la version installée).
3. Mettre à jour `release/version.json`.

Licence : CC BY-NC 4.0.
