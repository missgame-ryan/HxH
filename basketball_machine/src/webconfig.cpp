#include "webconfig.h"
#include "settings.h"
#include "audio.h"
#include <WiFi.h>
#include <WebServer.h>

static WebServer server(80);

static const char* AP_SSID = "Basketball";
static const char* AP_PASS = "12345678";

// Debounced NVS save: applying a slider updates RAM + live gain immediately,
// but we only write flash once the user stops dragging (avoids flash thrash).
static bool          saveDirty = false;
static unsigned long lastChange = 0;
static constexpr unsigned long SAVE_DELAY_MS = 1000;

static const char PAGE[] PROGMEM = R"HTML(
<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Basketball Audio</title>
<style>
body{font-family:sans-serif;background:#111;color:#eee;padding:20px;max-width:480px;margin:auto}
h2{text-align:center}
.row{margin:22px 0}
label{display:block;margin-bottom:8px;font-size:18px}
.v{float:right;color:#0f0;font-weight:bold}
input[type=range]{width:100%;height:34px}
</style></head><body>
<h2>🏀 音量設定</h2>
<div class=row><label>背景 BG<span class=v id=vbg></span></label>
<input type=range min=0 max=0.2 step=0.005 id=bg></div>
<div class=row><label>進球 Ball In<span class=v id=vballin></span></label>
<input type=range min=0 max=0.2 step=0.005 id=ballin></div>
<div class=row><label>成功 Win<span class=v id=vwin></span></label>
<input type=range min=0 max=0.2 step=0.005 id=win></div>
<div class=row><label>失敗 Lose<span class=v id=vlose></span></label>
<input type=range min=0 max=0.2 step=0.005 id=lose></div>
<script>
const ids=['bg','ballin','win','lose'];
function upd(n,v){document.getElementById('v'+n).textContent=Number(v).toFixed(3);}
function send(n,v){fetch('/set?name='+n+'&val='+v);}
ids.forEach(n=>{let el=document.getElementById(n);
 el.oninput=()=>{upd(n,el.value);send(n,el.value);};});
fetch('/get').then(r=>r.json()).then(d=>{ids.forEach(n=>{
 let el=document.getElementById(n);el.value=d[n];upd(n,d[n]);});});
</script></body></html>
)HTML";

static void handleRoot() {
    server.send_P(200, "text/html", PAGE);
}

static void handleGet() {
    Settings& s = settings();
    char buf[128];
    snprintf(buf, sizeof(buf),
             "{\"bg\":%.3f,\"ballin\":%.3f,\"win\":%.3f,\"lose\":%.3f}",
             s.gainBg, s.gainBallin, s.gainWin, s.gainLose);
    server.send(200, "application/json", buf);
}

static void handleSet() {
    if (!server.hasArg("name") || !server.hasArg("val")) {
        server.send(400, "text/plain", "missing args");
        return;
    }
    String name = server.arg("name");
    float  val  = server.arg("val").toFloat();
    if (val < 0) val = 0;
    if (val > 0.2f) val = 0.2f;

    Settings& s = settings();
    if      (name == "bg")     { s.gainBg = val; audioUpdateBgGain(val); }
    else if (name == "ballin") { s.gainBallin = val; }
    else if (name == "win")    { s.gainWin = val; }
    else if (name == "lose")   { s.gainLose = val; }
    else { server.send(400, "text/plain", "bad name"); return; }

    saveDirty  = true;
    lastChange = millis();
    server.send(200, "text/plain", "ok");
}

void webconfigBegin() {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASS);
    Serial.printf("[web] AP \"%s\" up, http://%s\n",
                  AP_SSID, WiFi.softAPIP().toString().c_str());

    server.on("/", handleRoot);
    server.on("/get", handleGet);
    server.on("/set", handleSet);
    server.begin();
}

void webconfigLoop() {
    server.handleClient();

    // Persist to NVS once the user stops dragging.
    if (saveDirty && (millis() - lastChange) >= SAVE_DELAY_MS) {
        settingsSave();
        saveDirty = false;
    }
}
