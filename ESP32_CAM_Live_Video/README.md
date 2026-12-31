# ESP32-CAM Live Video

Projet Arduino pour AI-Thinker ESP32-CAM avec caméra OV2640.

## Fonctions
- Page web adaptée au téléphone
- Flux vidéo MJPEG en direct
- Capture JPEG
- Accès depuis un téléphone connecté au même Wi-Fi

## Configuration
Dans `ESP32_CAM_Live_Video.ino`, remplacer :
- `YOUR_WIFI_NAME`
- `YOUR_WIFI_PASSWORD`

## Téléversement
1. Installer le paquet de cartes **esp32 by Espressif Systems** dans Arduino IDE.
2. Choisir **AI Thinker ESP32-CAM**.
3. Relier GPIO0 à GND pour le mode téléversement.
4. Téléverser le sketch.
5. Retirer GPIO0 de GND puis appuyer sur RESET.
6. Ouvrir le Moniteur série à 115200 bauds.
7. Sur le téléphone, connecté au même Wi-Fi, ouvrir l'adresse IP affichée.

La page d'accueil lance automatiquement le flux vidéo. Le flux direct est disponible sur le port 81 (`/stream`) et la photo sur `/capture`.

## Remarques
- Ce code cible le brochage AI-Thinker ESP32-CAM.
- Une alimentation 5 V stable est recommandée.
- Le flux est accessible sur le réseau local uniquement; aucune connexion cloud ni mot de passe web n'est configuré.
- Le code n'a pas encore été compilé ni testé sur une carte physique.
