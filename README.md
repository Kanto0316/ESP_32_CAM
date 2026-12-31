# ESP32-CAM — vidéo en direct sur téléphone

Projet prévu pour une carte **AI Thinker ESP32-CAM avec capteur OV2640**.

Le programme démarre un serveur web sur le réseau Wi-Fi. Depuis le navigateur du téléphone, on peut regarder le flux vidéo MJPEG et prendre une photo.

## Fichier
- [ESP32_CAM_Stream.ino](ESP32_CAM_Stream/ESP32_CAM_Stream.ino)

## 1. Configuration Wi-Fi
Ouvrir le fichier `ESP32_CAM_Stream.ino` et remplacer :

```cpp
const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
```

par le nom et le mot de passe du Wi-Fi 2,4 GHz. Ne publiez pas vos identifiants Wi-Fi dans un dépôt public.

## 2. Préparer Arduino IDE
1. Installer Arduino IDE.
2. Dans le gestionnaire de cartes, installer **esp32 by Espressif Systems**.
3. Choisir **AI Thinker ESP32-CAM** comme carte.
4. Ouvrir le fichier `.ino` et sélectionner le port série correspondant.

## 3. Téléverser
Avec un adaptateur USB-série :
- TX adaptateur vers U0R / RX de la carte.
- RX adaptateur vers U0T / TX de la carte.
- GND vers GND.
- Alimentation 5 V stable vers 5V (pas vers 3V3).
- Relier GPIO0 à GND pendant le téléversement.
- Après le téléversement, retirer GPIO0 de GND et appuyer sur RESET.

Utiliser une logique série 3,3 V. Vérifier le brochage de votre programmateur avant de brancher.

## 4. Regarder la vidéo sur le téléphone
1. Ouvrir le Moniteur série à **115200 bauds**.
2. Redémarrer la carte et attendre la connexion Wi-Fi.
3. Copier l'adresse affichée, par exemple `http://192.168.1.50`.
4. Connecter le téléphone au même réseau Wi-Fi 2,4 GHz.
5. Ouvrir cette adresse dans Chrome ou un autre navigateur. La vidéo démarre dans la page.
6. Le lien **Prendre une photo** ouvre une capture JPEG.

## Réglages et limites
- Le programme utilise VGA avec PSRAM, sinon QVGA, pour privilégier une diffusion stable.
- Le flux est accessible sur le réseau local uniquement. Il n'est pas exposé sur Internet.
- Le serveur simple est conçu pour un visionnage à la fois.
- Ce dépôt contient le code source ; le téléversement sur une vraie carte reste à effectuer et à tester.

## Dépannage
- Si la caméra ne démarre pas, vérifier le modèle AI Thinker, le connecteur caméra et l'alimentation.
- Si le Wi-Fi ne se connecte pas, vérifier SSID/mot de passe et utiliser un réseau 2,4 GHz.
- Si l'image se fige, rapprocher la carte du routeur et commencer avec QVGA.
