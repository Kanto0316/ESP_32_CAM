/*
  ESP32-CAM Live Video
  Board: AI-Thinker ESP32-CAM + OV2640
  Access:
    - Connect phone to the same 2.4 GHz Wi-Fi network
    - Open the IP printed in Serial Monitor
    - Live MJPEG stream: http://<IP>:81/stream
    - Still JPEG:         http://<IP>/capture

  Arduino IDE:
    Board package: "esp32" by Espressif Systems
    Board: AI Thinker ESP32-CAM
    Upload speed: 115200
    Serial Monitor: 115200 baud
*/

#include "esp_camera.h"
#include <WiFi.h>
#include <WebServer.h>

const char* WIFI_SSID     = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22
#define FLASH_LED_PIN      4

WebServer webServer(80);
WiFiServer streamServer(81);

const char INDEX_HTML[] PROGMEM = R"HTML(
<!doctype html>
<html lang="fr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#101827">
<title>ESP32-CAM | Vidéo en direct</title>
<style>
*{box-sizing:border-box}
body{margin:0;background:#101827;color:#f4f7fb;font-family:Arial,sans-serif}
header{padding:18px 16px;background:#182438;border-bottom:1px solid #2b3b53}
h1{font-size:20px;margin:0 0 5px}
.sub{color:#aab8ca;font-size:13px}
main{max-width:850px;margin:auto;padding:16px}
.viewer{background:#05080d;border:1px solid #34445b;border-radius:14px;overflow:hidden}
.viewer img{display:block;width:100%;height:auto;min-height:190px;object-fit:contain}
.status{display:flex;align-items:center;gap:8px;color:#aab8ca;font-size:13px;padding:12px 2px}
.dot{width:9px;height:9px;border-radius:50%;background:#25c77a}
.actions{display:flex;gap:10px;flex-wrap:wrap;margin:12px 0}
button{border:0;border-radius:10px;padding:12px 16px;font-weight:700;background:#2563eb;color:white}
button.secondary{background:#334155}
.info{color:#aab8ca;font-size:13px;line-height:1.6;margin-top:18px}
</style>
</head>
<body>
<header><h1>ESP32-CAM</h1><div class="sub">Caméra vidéo en direct</div></header>
<main>
<div class="viewer"><img id="video" alt="Flux vidéo de la caméra"></div>
<div class="status"><span class="dot"></span><span id="state">Prêt à diffuser</span></div>
<div class="actions">
<button onclick="startStream()">Démarrer la vidéo</button>
<button class="secondary" onclick="stopStream()">Arrêter</button>
<button class="secondary" onclick="capture()">Photo JPEG</button>
</div>
<div class="info">Caméra connectée au réseau local.<br>Pour regarder la vidéo, le téléphone doit être connecté au même Wi-Fi que l'ESP32-CAM.</div>
</main>
<script>
const video=document.getElementById('video');
const state=document.getElementById('state');
function startStream(){video.src='http://'+location.hostname+':81/stream?t='+Date.now();state.textContent='Diffusion en direct';}
function stopStream(){video.removeAttribute('src');video.src='';state.textContent='Vidéo arrêtée';}
function capture(){window.open('/capture','_blank');}
startStream();
</script>
</body>
</html>
)HTML";

void handleRoot() { webServer.send_P(200, "text/html; charset=utf-8", INDEX_HTML); }

void handleCapture() {
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) {
    webServer.send(503, "text/plain; charset=utf-8", "Erreur: capture impossible");
    return;
  }
  webServer.setContentLength(fb->len);
  webServer.sendHeader("Cache-Control", "no-store");
  webServer.sendHeader("Content-Disposition", "inline; filename=esp32cam.jpg");
  webServer.send(200, "image/jpeg", "");
  webServer.sendContent((const char*)fb->buf, fb->len);
  esp_camera_fb_return(fb);
}

void handleNotFound() { webServer.send(404, "text/plain; charset=utf-8", "Page introuvable"); }

bool startCamera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM; config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM; config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM; config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM; config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM; config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM; config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM; config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM; config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size = FRAMESIZE_VGA;
  config.jpeg_quality = 12;
  config.fb_count = psramFound() ? 2 : 1;
  config.grab_mode = CAMERA_GRAB_LATEST;
  config.fb_location = psramFound() ? CAMERA_FB_IN_PSRAM : CAMERA_FB_IN_DRAM;
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Erreur initialisation camera: 0x%x\n", err);
    return false;
  }
  sensor_t* sensor = esp_camera_sensor_get();
  if (sensor) { sensor->set_framesize(sensor, FRAMESIZE_VGA); sensor->set_quality(sensor, 12); }
  return true;
}

// Envoi de texte sans utiliser les methodes Stream/Print de WiFiClient.
bool writeClientText(WiFiClient& client, const char* text) {
  size_t length = strlen(text);
  return client.write((const uint8_t*)text, length) == length;
}

// Lecture d'une ligne HTTP avec read() pour rester compatible avec
// les versions recentes du core Arduino-ESP32.
String readClientLine(WiFiClient& client) {
  String line;
  unsigned long started = millis();
  while (client.connected() && millis() - started < 2000) {
    if (client.available()) {
      int ch = client.read();
      if (ch < 0) continue;
      if (ch == '\n') break;
      if (ch != '\r') line += (char)ch;
    } else {
      delay(1);
    }
  }
  return line;
}

void streamOneClient() {
  WiFiClient client = streamServer.available();
  if (!client) return;

  String request = readClientLine(client);
  while (client.connected()) {
    String line = readClientLine(client);
    if (line.length() == 0) break;
  }

  if (request.indexOf("GET /stream") < 0) {
    writeClientText(client, "HTTP/1.1 404 Not Found\r\nConnection: close\r\n\r\n");
    client.stop();
    return;
  }

  writeClientText(client,
    "HTTP/1.1 200 OK\r\n"
    "Access-Control-Allow-Origin: *\r\n"
    "Cache-Control: no-store, no-cache, must-revalidate\r\n"
    "Pragma: no-cache\r\n"
    "Connection: close\r\n"
    "Content-Type: multipart/x-mixed-replace; boundary=frame\r\n\r\n");

  Serial.println("Client video connecte");
  while (client.connected()) {
    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("Erreur lecture image camera");
      break;
    }

    char partHeader[128];
    int headerLength = snprintf(partHeader, sizeof(partHeader),
      "--frame\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n",
      (unsigned int)fb->len);
    bool headerSent = headerLength > 0 &&
      client.write((const uint8_t*)partHeader, (size_t)headerLength) == (size_t)headerLength;
    size_t written = headerSent ? client.write(fb->buf, fb->len) : 0;
    writeClientText(client, "\r\n");
    esp_camera_fb_return(fb);

    if (written == 0) break;
    delay(30);
    yield();
  }

  client.stop();
  Serial.println("Client video deconnecte");
}

void setup() {
  Serial.begin(115200); delay(1000);
  Serial.println("\nDemarrage ESP32-CAM Live Video...");
  pinMode(FLASH_LED_PIN, OUTPUT); digitalWrite(FLASH_LED_PIN, LOW);
  if (!startCamera()) {
    Serial.println("ERREUR: verifier la camera et son branchement.");
    while (true) delay(1000);
  }
  WiFi.mode(WIFI_STA); WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connexion Wi-Fi");
  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 30000) { delay(500); Serial.print("."); }
  Serial.println();
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("ERREUR: connexion Wi-Fi impossible. Verifier SSID/mot de passe.");
    while (true) delay(1000);
  }
  Serial.println("Wi-Fi connecte !");
  Serial.print("Adresse de la camera: http://"); Serial.println(WiFi.localIP());
  Serial.print("Flux video: http://"); Serial.print(WiFi.localIP()); Serial.println(":81/stream");
  webServer.on("/", HTTP_GET, handleRoot);
  webServer.on("/capture", HTTP_GET, handleCapture);
  webServer.onNotFound(handleNotFound);
  webServer.begin(); streamServer.begin(); streamServer.setNoDelay(true);
  Serial.println("Serveur web pret. Ouvrir l'adresse IP sur le telephone.");
}

void loop() { webServer.handleClient(); streamOneClient(); delay(1); }
