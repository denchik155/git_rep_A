#pragma once
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>

#define AP_SSID   "espOS"
#define AP_PASS   "12345678"     
#define AP_CHAN   6
#define TEXT_MAX  4000
#define NET_AUTOSTART 1

static WebServer  httpServer(80);
static DNSServer  dnsServer;
static bool       netEnabled = false;
static String     netText    = "";
static bool       textIsNew  = false;
static uint32_t   textVer    = 0;
static String     uploadBuf  = "";

static const char PAGE_HTML[] PROGMEM = R"HTML(<!DOCTYPE html><html lang="ru"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>espOS - Text</title><style>
body{font-family:system-ui,sans-serif;background:#111;color:#eee;margin:0;padding:16px}
h1{font-size:20px;margin:0 0 12px}
.card{background:#1c1c1c;border:1px solid #333;border-radius:12px;padding:12px;margin-bottom:12px}
textarea{width:100%;height:170px;box-sizing:border-box;background:#000;color:#0f0;border:1px solid #444;border-radius:8px;padding:10px;font-size:16px;font-family:monospace}
button{background:#0a84ff;color:#fff;border:0;border-radius:8px;padding:12px 16px;font-size:16px;margin:8px 6px 0 0}
button.sec{background:#444}
#st{margin-top:10px;font-size:14px;color:#8f8}
small{color:#888}
</style></head><body>
<h1>espOS - отправить текст на OLED</h1>
<div class="card">
<textarea id="t" maxlength="4000" placeholder="Введите текст..."></textarea>
<button onclick="snd()">Отправить</button>
<button class="sec" onclick="clr()">Очистить экран</button>
<div id="st"></div><small>Макс. 4000 симв.</small>
</div>
<div class="card"><b>Загрузить .txt файл</b><br><input type="file" id="f" accept=".txt,text/plain">
<button onclick="upl()">Загрузить</button></div>
<script>
const $=i=>document.getElementById(i);
async function stat(){try{const r=await fetch('/api/status');const j=await r.json();$('st').textContent='На устройстве: '+j.len+' симв., версия '+j.ver;}catch(e){}}
async function load(){try{const r=await fetch('/api/text');$('t').value=await r.text();}catch(e){} stat();}
async function snd(){const b=new URLSearchParams();b.append('text',$('t').value);const r=await fetch('/send',{method:'POST',body:b});$('st').textContent=r.ok?'Отправлено!':'Ошибка';stat();}
async function clr(){await fetch('/clear');$('t').value='';$('st').textContent='Экран очищен';stat();}
async function upl(){const f=$('f').files[0];if(!f){alert('Выберите файл');return;}const d=new FormData();d.append('file',f);const r=await fetch('/upload',{method:'POST',body:d});$('st').textContent=r.ok?'Файл загружен':'Ошибка';load();}
load();
</script></body></html>)HTML";

static void commitText(const String& t) {
  netText = t.substring(0, TEXT_MAX);
  textVer++;
  textIsNew = true;
  
  Preferences tempPrefs;
  tempPrefs.begin("espos", false);
  tempPrefs.putString("lastText", netText);
  tempPrefs.end();
  
  Serial.printf("[WEB] Текст получен: %u байт\n", (unsigned)netText.length());
}

static void redirectRoot() {
  httpServer.sendHeader("Location", "http://192.168.4.1/", true);
  httpServer.send(302, "text/plain", "");
}

static void handleUpload() {
  HTTPUpload& up = httpServer.upload();
  if (up.status == UPLOAD_FILE_START) uploadBuf = "";
  else if (up.status == UPLOAD_FILE_WRITE) {
    for (size_t i = 0; i < up.currentSize && uploadBuf.length() < TEXT_MAX; i++) uploadBuf += (char)up.buf[i];
  }
  else if (up.status == UPLOAD_FILE_END) commitText(uploadBuf);
}

static void netRoutes() {
  httpServer.on("/", HTTP_GET, []() { httpServer.send_P(200, "text/html; charset=utf-8", PAGE_HTML); });
  httpServer.on("/send", HTTP_POST, []() {
    if (!httpServer.hasArg("text")) { httpServer.send(400, "text/plain", "no text"); return; }
    commitText(httpServer.arg("text"));
    httpServer.send(200, "text/plain; charset=utf-8", "OK");
  });
  httpServer.on("/send", HTTP_GET, []() { commitText(httpServer.arg("text")); redirectRoot(); });
  httpServer.on("/clear", HTTP_GET, []() { commitText(""); httpServer.send(200, "text/plain", "OK"); });
  httpServer.on("/api/text", HTTP_GET, []() { httpServer.send(200, "text/plain; charset=utf-8", netText); });
  httpServer.on("/api/status", HTTP_GET, []() {
    char b[160];
    snprintf(b, sizeof(b), "{\"len\":%u,\"ver\":%lu,\"ssid\":\"%s\",\"heap\":%u}",
             (unsigned)netText.length(), (unsigned long)textVer, AP_SSID, (unsigned)ESP.getFreeHeap());
    httpServer.send(200, "application/json", b);
  });
  httpServer.on("/upload", HTTP_POST, []() { httpServer.send(200, "text/plain", "OK"); }, handleUpload);

  const char* probes[] = {"/generate_204", "/gen_204", "/hotspot-detect.html", "/connecttest.txt", "/ncsi.txt", "/canonical.html", "/success.txt", "/fwlink", "/redirect"};
  for (auto p : probes) httpServer.on(p, HTTP_GET, redirectRoot);
  httpServer.onNotFound(redirectRoot);
}

static void netBegin() {
#if NET_AUTOSTART
  Preferences tempPrefs;
  tempPrefs.begin("espos", false);
  netText = tempPrefs.getString("lastText", "");
  tempPrefs.end();

  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS, AP_CHAN, 0, 4);
  delay(100);
  netRoutes();
  httpServer.begin();
  dnsServer.start(53, "*", WiFi.softAPIP());
  netEnabled = true;
  Serial.print("[NET] AP запущен: "); Serial.print(AP_SSID);
  Serial.print(" | IP: "); Serial.println(WiFi.softAPIP());
#endif
}

static inline void netTask() {
  if (!netEnabled) return;
  dnsServer.processNextRequest();
  httpServer.handleClient();
}