/*
  ESP32-CAM Live Video - Wi-Fi Access Point (AP)
  Phone connects directly to the Wi-Fi network created by the ESP32-CAM.
  SSID: ESP32_CAM | Password: 12345678
  Camera page: http://192.168.4.1/
  MJPEG stream: http://192.168.4.1:81/stream
  JPEG capture: http://192.168.4.1/capture
  Serial Monitor: 115200 baud
*/

#include "esp_camera.h"
#include <WiFi.h>
#include <WebServer.h>

const char* AP_SSID = "ESP32_CAM";
const char* AP_PASSWORD = "12345678"; // At least 8 characters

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
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#101827">
<title>ESP32-CAM PRO</title>
<style>
:root{color-scheme:dark}*{box-sizing:border-box}
body{margin:0;background:#0b1220;color:#f4f7fb;font-family:system-ui,Arial,sans-serif}
header{padding:18px 16px;background:#172438;border-bottom:1px solid #2b3b53}
.head{max-width:900px;margin:auto;display:flex;align-items:center;justify-content:space-between;gap:12px}
h1{font-size:21px;margin:0 0 4px}.sub{color:#aab8ca;font-size:13px}
.pill{font-size:12px;color:#5ee0a0;background:#123729;padding:7px 10px;border-radius:20px;white-space:nowrap}
main{width:min(100%,900px);margin:auto;padding:16px}
.viewer{position:relative;background:#02050a;border:1px solid #34445b;border-radius:16px;overflow:hidden;min-height:190px;display:grid;place-items:center}
.viewer img{display:block;width:100%;height:auto;max-height:70vh;object-fit:contain}.face-overlay{position:absolute;inset:0;width:100%;height:100%;pointer-events:none}.ai-badge{font-size:12px;color:#aab8ca;padding:4px 2px 10px}.ai-badge.active{color:#5ee0a0}
.placeholder{position:absolute;color:#9aabc0;text-align:center;padding:20px;pointer-events:none}
.status{display:flex;align-items:center;justify-content:space-between;gap:10px;color:#aab8ca;font-size:13px;padding:12px 2px}
.dot{display:inline-block;width:9px;height:9px;border-radius:50%;background:#64748b;margin-right:7px}
.dot.live{background:#25c77a;box-shadow:0 0 10px #25c77a}
.actions{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px;margin:12px 0}
button,select{width:100%;border:0;border-radius:11px;padding:13px 12px;font:600 14px system-ui;min-height:46px}
button{background:#2563eb;color:white}button.secondary{background:#334155}button:disabled{opacity:.55}
.settings{background:#172438;border:1px solid #2b3b53;border-radius:14px;padding:14px;margin-top:14px}
label{display:block;color:#cbd5e1;font-size:13px;margin-bottom:8px}
select{background:#26364a;color:white;border:1px solid #40516a}
.info{color:#9eafc4;font-size:12px;line-height:1.6;margin:16px 2px}
@media(min-width:600px){main{padding:24px}.actions{grid-template-columns:repeat(3,minmax(0,1fr))}}
</style>
</head>
<body>
<header><div class="head"><div><h1>ESP32-CAM PRO</h1><div class="sub">Surveillance vidéo locale</div></div><div class="pill">● Wi-Fi autonome</div></div></header>
<main>
<div class="viewer" id="viewer"><img id="video" crossorigin="anonymous" alt="Vidéo en direct"><canvas class="face-overlay" id="faceOverlay"></canvas><div class="placeholder" id="placeholder">Connexion à la caméra…</div></div><div class="ai-badge" id="faceStatus">Détection IA : chargement du modèle…</div>
<div class="status"><span><i class="dot" id="dot"></i><span id="state">Connexion…</span></span><span id="qualityLabel">QVGA</span></div>
<div class="actions">
<button id="startBtn" onclick="startStream()">▶ Démarrer / Reprendre</button>
<button class="secondary" onclick="stopStream()">■ Arrêter</button>
<button class="secondary" onclick="toggleFullscreen()">⛶ Plein écran</button>
<button class="secondary" onclick="capturePhoto()">📷 Enregistrer une photo</button>
</div>
<section class="settings">
<label for="quality">Qualité vidéo</label>
<select id="quality" onchange="changeQuality()">
<option value="QVGA">QVGA — 320 × 240 (plus fluide)</option>
<option value="VGA" selected>VGA — 640 × 480 (équilibré)</option>
<option value="SVGA">SVGA — 800 × 600 (plus détaillé)</option>
</select>
</section>
<p class="info">Connectez le téléphone au réseau ESP32_CAM (mot de passe : 12345678). Le flux vidéo fonctionne en local sans routeur. La détection IA télécharge sa bibliothèque et son modèle lors du premier chargement : une connexion Internet est nécessaire à cette étape. Gardez la caméra alimentée pendant l'utilisation.</p>
</main>
<script src="https://cdn.jsdelivr.net/npm/face-api.js@0.22.2/dist/face-api.min.js"></script>
<script>
const video=document.getElementById('video'),state=document.getElementById('state');
const dot=document.getElementById('dot'),placeholder=document.getElementById('placeholder');
const quality=document.getElementById('quality');
const viewer=document.getElementById('viewer'),faceOverlay=document.getElementById('faceOverlay'),faceCtx=faceOverlay.getContext('2d'),faceStatus=document.getElementById('faceStatus');
let streamRunning=false,retryTimer=null,faceReady=false,faceTimer=null,faceBusy=false;
async function initFaceDetection(){
 try{
  if(!window.faceapi)throw new Error('Bibliothèque IA indisponible');
  await faceapi.nets.tinyFaceDetector.loadFromUri('https://justadudewhohacks.github.io/face-api.js/models');
  faceReady=true;faceStatus.textContent='Détection IA active — recherche de visages';faceStatus.className='ai-badge active';
  clearInterval(faceTimer);faceTimer=setInterval(detectFaces,350);
 }catch(e){faceStatus.textContent='Détection visage indisponible : connexion Internet nécessaire au chargement initial du modèle.';faceStatus.className='ai-badge';}
}
async function detectFaces(){
 if(!faceReady||!streamRunning||faceBusy||!video.naturalWidth||!video.naturalHeight)return;
 faceBusy=true;
 try{
  const detections=await faceapi.detectAllFaces(video,new faceapi.TinyFaceDetectorOptions({inputSize:224,scoreThreshold:0.5}));
  const w=viewer.clientWidth,h=viewer.clientHeight;
  if(faceOverlay.width!==w||faceOverlay.height!==h){faceOverlay.width=w;faceOverlay.height=h;}
  faceCtx.clearRect(0,0,w,h);
  const sx=w/video.naturalWidth,sy=h/video.naturalHeight;
  faceCtx.lineWidth=Math.max(2,Math.round(w/240));faceCtx.strokeStyle='#00ff66';faceCtx.shadowColor='#00ff66';faceCtx.shadowBlur=8;
  detections.forEach(d=>{const b=d.box;faceCtx.strokeRect(b.x*sx,b.y*sy,b.width*sx,b.height*sy);});
  faceStatus.textContent=detections.length?`${detections.length} visage(s) détecté(s)`:'Détection IA active — aucun visage';
 }catch(e){faceCtx.clearRect(0,0,faceOverlay.width,faceOverlay.height);}
 finally{faceBusy=false;}
}

function setStatus(message,live){state.textContent=message;dot.className=live?'dot live':'dot';}
function startStream(){
 clearTimeout(retryTimer);
 video.src='http://'+location.hostname+':81/stream?size='+quality.value+'&t='+Date.now();
 placeholder.style.display='none';streamRunning=true;setStatus('Démarrage du flux vidéo…',true);
}
function stopStream(){
 clearTimeout(retryTimer);video.removeAttribute('src');video.src='';streamRunning=false;
 placeholder.style.display='block';placeholder.textContent='Vidéo arrêtée';setStatus('Vidéo arrêtée',false);
}
video.onload=()=>{if(streamRunning)setStatus('Diffusion en direct',true);};
video.onerror=()=>{if(streamRunning){setStatus('Flux interrompu — reconnexion…',false);retryTimer=setTimeout(startStream,1800);}};
async function changeQuality(){
 document.getElementById('qualityLabel').textContent=quality.value;
 try{
  const response=await fetch('/settings?size='+quality.value,{cache:'no-store'});
  if(!response.ok)throw new Error('Réglage refusé');
  if(streamRunning)startStream();
 }catch(e){setStatus('Impossible de modifier la qualité',false);}
}
async function capturePhoto(){
 try{
  const response=await fetch('/capture?ts='+Date.now(),{cache:'no-store'});
  if(!response.ok)throw new Error('Capture impossible');
  const blob=await response.blob(),url=URL.createObjectURL(blob);
  const a=document.createElement('a');a.href=url;
  a.download='ESP32-CAM-'+new Date().toISOString().replace(/[:.]/g,'-')+'.jpg';
  document.body.appendChild(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(url),3000);
 }catch(e){alert('Échec de la capture. Réessayez.');}
}
function toggleFullscreen(){
 const target=document.getElementById('viewer');
 if(document.fullscreenElement){document.exitFullscreen?.();}
 else if(target.requestFullscreen){target.requestFullscreen();}
 else{video.style.maxHeight=video.style.maxHeight?'':'100vh';}
}
startStream();
initFaceDetection();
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

void handleSettings() {
  String requested = webServer.arg("size");
  framesize_t size = FRAMESIZE_VGA;
  if (requested == "QVGA") size = FRAMESIZE_QVGA;
  else if (requested == "VGA") size = FRAMESIZE_VGA;
  else if (requested == "SVGA") size = FRAMESIZE_SVGA;
  else {
    webServer.send(400, "application/json", "{\"ok\":false,\"error\":\"size invalide\"}");
    return;
  }
  sensor_t* sensor = esp_camera_sensor_get();
  if (!sensor || sensor->set_framesize(sensor, size) != 0) {
    webServer.send(500, "application/json", "{\"ok\":false}");
    return;
  }
  webServer.sendHeader("Cache-Control", "no-store");
  webServer.send(200, "application/json", "{\"ok\":true}");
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
  config.frame_size = psramFound() ? FRAMESIZE_VGA : FRAMESIZE_QVGA;
  config.jpeg_quality = psramFound() ? 12 : 15;
  config.fb_count = psramFound() ? 2 : 1;
  config.grab_mode = CAMERA_GRAB_LATEST;
  config.fb_location = psramFound() ? CAMERA_FB_IN_PSRAM : CAMERA_FB_IN_DRAM;
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Erreur initialisation camera: 0x%x\n", err);
    return false;
  }
  sensor_t* sensor = esp_camera_sensor_get();
  if (sensor) {
    sensor->set_framesize(sensor, psramFound() ? FRAMESIZE_VGA : FRAMESIZE_QVGA);
    sensor->set_quality(sensor, psramFound() ? 12 : 15);
  }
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

WiFiClient streamClient;
bool streamHeadersSent = false;

void streamOneClient() {
  if (!streamClient || !streamClient.connected()) {
    streamClient.stop();
    streamHeadersSent = false;
    WiFiClient incoming = streamServer.available();
    if (!incoming) return;
    String request = readClientLine(incoming);
    while (incoming.connected()) {
      String line = readClientLine(incoming);
      if (line.length() == 0) break;
    }
    if (request.indexOf("GET /stream") < 0) {
      writeClientText(incoming, "HTTP/1.1 404 Not Found\r\nConnection: close\r\n\r\n");
      incoming.stop();
      return;
    }
    int sizePos = request.indexOf("size=");
    if (sizePos >= 0) {
      String requested = request.substring(sizePos + 5);
      int amp = requested.indexOf('&');
      if (amp >= 0) requested = requested.substring(0, amp);
      sensor_t* sensor = esp_camera_sensor_get();
      if (sensor) {
        if (requested == "QVGA") sensor->set_framesize(sensor, FRAMESIZE_QVGA);
        else if (requested == "VGA") sensor->set_framesize(sensor, FRAMESIZE_VGA);
        else if (requested == "SVGA") sensor->set_framesize(sensor, FRAMESIZE_SVGA);
      }
    }
    streamClient = incoming;
    streamClient.setNoDelay(true);
    writeClientText(streamClient,
      "HTTP/1.1 200 OK\r\n"
      "Access-Control-Allow-Origin: *\r\n"
      "Cache-Control: no-store, no-cache, must-revalidate\r\n"
      "Pragma: no-cache\r\n"
      "Connection: close\r\n"
      "Content-Type: multipart/x-mixed-replace; boundary=frame\r\n\r\n");
    streamHeadersSent = true;
    Serial.println("Client video connecte");
  }

  if (!streamHeadersSent || !streamClient.connected()) return;
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) return;
  char partHeader[128];
  int headerLength = snprintf(partHeader, sizeof(partHeader),
    "--frame\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n",
    (unsigned int)fb->len);
  bool headerSent = headerLength > 0 &&
    streamClient.write((const uint8_t*)partHeader, (size_t)headerLength) == (size_t)headerLength;
  size_t written = headerSent ? streamClient.write(fb->buf, fb->len) : 0;
  if (written > 0) writeClientText(streamClient, "\r\n");
  esp_camera_fb_return(fb);
  if (written == 0) {
    streamClient.stop();
    streamHeadersSent = false;
    Serial.println("Client video deconnecte");
  }
  delay(25);
}
void setup() {
  Serial.begin(115200); delay(1000);
  Serial.println("\nDemarrage ESP32-CAM Live Video...");
  pinMode(FLASH_LED_PIN, OUTPUT); digitalWrite(FLASH_LED_PIN, LOW);
  if (!startCamera()) {
    Serial.println("ERREUR: verifier la camera et son branchement.");
    while (true) delay(1000);
  }
  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);
  bool apStarted = WiFi.softAP(AP_SSID, AP_PASSWORD, 6, false, 1);
  if (!apStarted) {
    Serial.println("ERREUR: impossible de demarrer le point d acces Wi-Fi.");
    while (true) delay(1000);
  }
  IPAddress cameraIP = WiFi.softAPIP();
  Serial.println("Point d acces Wi-Fi ESP32-CAM actif !");
  Serial.print("Nom du reseau (SSID): "); Serial.println(AP_SSID);
  Serial.print("Mot de passe: "); Serial.println(AP_PASSWORD);
  Serial.print("Page camera: http://"); Serial.println(cameraIP);
  Serial.print("Flux video: http://"); Serial.print(cameraIP); Serial.println(":81/stream");
  webServer.on("/", HTTP_GET, handleRoot);
  webServer.on("/capture", HTTP_GET, handleCapture);
  webServer.on("/settings", HTTP_GET, handleSettings);
  webServer.onNotFound(handleNotFound);
  webServer.begin(); streamServer.begin(); streamServer.setNoDelay(true);
  Serial.println("Serveur web pret. Ouvrir l'adresse IP sur le telephone.");
}

void loop() { webServer.handleClient(); streamOneClient(); delay(1); }
