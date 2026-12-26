// =====================================================================
//  portal.h : portal de configuración (punto de acceso Tinaco-XXXX)
//             y página local para ver el nivel desde la red de la casa
// =====================================================================
#pragma once
#include <WebServer.h>
#include <DNSServer.h>

static WebServer servidor(80);
static DNSServer dns;
static bool   enPortal = false;
static String redesHtml;          // <option> con las redes encontradas
static unsigned long portalDesde = 0;

static const char ESTILO[] PROGMEM = R"CSS(
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<style>
body{font-family:Arial,Helvetica,sans-serif;background:#0b1728;color:#eaf6ff;margin:0;padding:18px}
.c{max-width:460px;margin:auto;background:#12243a;border:1px solid #2c4a66;border-radius:14px;padding:20px}
h1{font-size:22px;margin:0 0 4px}p{color:#9eb5cb;font-size:14px;line-height:1.4}
label{display:block;margin:14px 0 5px;font-weight:bold;font-size:14px}
input,select{width:100%;box-sizing:border-box;padding:11px;border-radius:8px;border:1px solid #3b5a77;background:#0b1a2b;color:#fff;font-size:16px}
button{width:100%;margin-top:20px;padding:13px;border:0;border-radius:9px;background:#19b6d6;color:#04121d;font-size:17px;font-weight:bold}
small{color:#7f98b0}a{color:#5fe0ff}.t{position:relative;height:260px;border:4px solid #4d6d8a;border-radius:26px 26px 14px 14px;overflow:hidden;margin:16px 0;background:#0b1a2b}
.a{position:absolute;left:0;right:0;bottom:0;height:0;background:linear-gradient(#3fb6ff,#1669c9);transition:height 1s}
.n{position:absolute;inset:0;display:flex;align-items:center;justify-content:center;font-size:58px;font-weight:bold;text-shadow:0 2px 8px #000}
</style>
)CSS";

static String escaparHtml(const String& s) {
  String o;
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '<') o += "&lt;"; else if (c == '>') o += "&gt;";
    else if (c == '"') o += "&quot;"; else if (c == '&') o += "&amp;"; else o += c;
  }
  return o;
}

static void paginaPortal() {
  String h = FPSTR(ESTILO);
  h += F("<title>Configurar tinaco</title><div class=c><h1>💧 Configurar tinaco</h1>"
         "<p>Elige tu red Wi-Fi (2.4 GHz) y pega el token de tu bot de Telegram.</p>"
         "<form method=post action=/guardar>"
         "<label>Red Wi-Fi</label><select name=ssid_lista onchange=\"document.getElementById('s').value=this.value\">"
         "<option value=''>-- elige una red --</option>");
  h += redesHtml;
  h += F("</select><input id=s name=ssid placeholder='o escribe el nombre' value='");
  h += escaparHtml(ajustes.ssid);
  h += F("'><label>Contraseña del Wi-Fi</label><input name=clave type=password placeholder='");
  h += ajustes.clave.length() ? F("(déjala vacía para no cambiarla)") : F("contraseña");
  h += F("'><label>Token del bot de Telegram</label><input name=token placeholder='123456789:AA...' value='");
  h += escaparHtml(ajustes.token);
  h += F("'><small>Te lo da <b>@BotFather</b> al crear el bot con /newbot.</small>"
         "<label>Tu chat ID (opcional)</label><input name=chat inputmode=numeric placeholder='vacío = el primero que mande /start' value='");
  h += escaparHtml(ajustes.chatId);
  h += F("'><small>Si lo dejas vacío, la primera persona que le escriba <b>/start</b> al bot queda como dueña.</small>"
         "<label>Distancia del sensor al FONDO (cm)</label><input name=vacio type=number min=12 max=400 step=0.1 value='");
  h += String(ajustes.vacio, 1);
  h += F("'><label>Distancia del sensor al AGUA con el tinaco LLENO (cm)</label><input name=lleno type=number min=2 max=390 step=0.1 value='");
  h += String(ajustes.lleno, 1);
  h += F("'><small>¿No las sabes? Déjalas así y calibra después con /lleno y /vacio en Telegram.</small>"
         "<label>Capacidad del tinaco (litros)</label><input name=litros type=number min=1 max=100000 value='");
  h += String(ajustes.litros);
  h += F("'><button type=submit>Guardar y reiniciar</button></form>"
         "<p><small>Firmware " VERSION_FIRMWARE "</small></p></div>");
  servidor.send(200, "text/html", h);
}

static void guardarPortal() {
  String ssid = servidor.arg("ssid");
  ssid.trim();
  if (ssid.isEmpty()) ssid = servidor.arg("ssid_lista");
  String token = servidor.arg("token");
  token.trim();
  if (ssid.isEmpty() || token.indexOf(':') < 0) {
    servidor.send(400, "text/html", String(FPSTR(ESTILO)) +
      "<div class=c><h1>⚠️ Faltan datos</h1><p>Escribe la red Wi-Fi y un token válido (tiene la forma 123456789:AA...).</p>"
      "<a href=/>Volver</a></div>");
    return;
  }
  float vacio = servidor.arg("vacio").toFloat(), lleno = servidor.arg("lleno").toFloat();
  long litros = servidor.arg("litros").toInt();
  if (!medidasValidas(vacio, lleno) || litros < 1 || litros > 100000) {
    servidor.send(400, "text/html", String(FPSTR(ESTILO)) +
      "<div class=c><h1>⚠️ Revisa las medidas</h1><p>La distancia al fondo debe ser al menos 10 cm mayor que la distancia "
      "con el tinaco lleno (máximo 400 cm), y la capacidad debe ser mayor que cero.</p><a href=/>Volver</a></div>");
    return;
  }
  String chat = servidor.arg("chat");
  chat.trim();
  if (ssid != ajustes.ssid || servidor.arg("clave").length()) ajustes.clave = servidor.arg("clave");
  ajustes.ssid = ssid;
  ajustes.token = token;
  ajustes.chatId = chat;
  ajustes.vacio = vacio;
  ajustes.lleno = lleno;
  ajustes.litros = litros;
  guardarAjustes();
  servidor.send(200, "text/html", String(FPSTR(ESTILO)) +
    "<div class=c><h1>✅ Guardado</h1><p>El sensor se reinicia y se conecta a <b>" + escaparHtml(ssid) +
    "</b>.</p><p>Ahora abre tu bot en Telegram y mándale <b>/start</b>.</p></div>");
  Serial.println("[PORTAL] Configuracion guardada. Reiniciando...");
  delay(1500);
  ESP.restart();
}

static String nombrePuntoAcceso() {
  uint8_t mac[6];
  WiFi.macAddress(mac);
  char n[20];
  snprintf(n, sizeof(n), "Tinaco-%02X%02X", mac[4], mac[5]);
  return n;
}

static void iniciarPortal() {
  enPortal = true;
  portalDesde = millis();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_AP_STA);
  delay(100);
  Serial.println("[PORTAL] Buscando redes Wi-Fi...");
  int n = WiFi.scanNetworks();
  redesHtml = "";
  for (int i = 0; i < n && i < 20; i++) {
    String s = WiFi.SSID(i);
    if (s.isEmpty() || redesHtml.indexOf("'" + escaparHtml(s) + "'") >= 0) continue;
    redesHtml += "<option value='" + escaparHtml(s) + "'>" + escaparHtml(s) + " (" + String(WiFi.RSSI(i)) + " dBm)</option>";
  }
  WiFi.scanDelete();

  String ap = nombrePuntoAcceso();
  WiFi.softAP(ap.c_str());
  delay(200);
  dns.start(53, "*", WiFi.softAPIP());

  servidor.on("/", HTTP_GET, paginaPortal);
  servidor.on("/guardar", HTTP_POST, guardarPortal);
  // Celulares que buscan "internet" al conectarse: los mandamos al formulario.
  servidor.onNotFound([]() {
    servidor.sendHeader("Location", "http://192.168.4.1/", true);
    servidor.send(302, "text/plain", "");
  });
  servidor.begin();

  Serial.println();
  Serial.println("**************************************************************");
  Serial.println("*  MODO CONFIGURACION");
  Serial.printf ("*  1) Conecta tu celular a la red Wi-Fi:  %s\n", ap.c_str());
  Serial.println("*  2) Abre en el navegador:  http://192.168.4.1");
  Serial.println("*  3) Elige tu Wi-Fi y pega el token de tu bot de Telegram");
  Serial.println("**************************************************************");
  Serial.println();
}

static void atenderPortal() {
  dns.processNextRequest();
  servidor.handleClient();
  // Parpadeo rápido del LED mientras se espera la configuración.
  digitalWrite(PIN_LED, (millis() / 150) % 2 ? HIGH : LOW);
  if (ajustes.configurado() && millis() - portalDesde > PORTAL_TIMEOUT_MS) {
    Serial.println("[PORTAL] Nadie configuro en 5 minutos: reintento con la configuracion guardada.");
    ESP.restart();
  }
}

// ---------- Página local (red de la casa): http://IP/ ----------
static void paginaLocal() {
  String h = FPSTR(ESTILO);
  h += F("<title>Tinaco</title><div class=c><h1>💧 Nivel del tinaco</h1>"
         "<div class=t><div class=a id=a></div><div class=n id=n>--</div></div><p id=d>Midiendo...</p></div>"
         "<script>async function v(){try{const r=await(await fetch('/datos')).json();"
         "n.textContent=r.valida?r.nivel+'%':'¿?';a.style.height=(r.valida?r.nivel:0)+'%';"
         "d.textContent=r.valida?'Quedan unos '+r.litros+' litros. El agua está a '+r.cm+' cm del sensor.':'El sensor no responde: revisa los cables.'}"
         "catch(e){d.textContent='Sin conexión con el sensor'}}"
         "const n=document.getElementById('n'),a=document.getElementById('a'),d=document.getElementById('d');v();setInterval(v,3000)</script>");
  servidor.send(200, "text/html", h);
}

static void datosLocal() {
  String j = String("{\"valida\":") + (ultima.valida ? "true" : "false") + ",\"nivel\":" + String(ultima.pct) +
             ",\"litros\":" + String(litrosActuales()) + ",\"cm\":" + String(ultima.cm, 1) + "}";
  servidor.sendHeader("Cache-Control", "no-store");
  servidor.send(200, "application/json", j);
}

static void iniciarPaginaLocal() {
  servidor.on("/", HTTP_GET, paginaLocal);
  servidor.on("/datos", HTTP_GET, datosLocal);
  servidor.begin();
}
