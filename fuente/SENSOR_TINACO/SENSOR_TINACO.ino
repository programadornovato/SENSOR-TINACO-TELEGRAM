// =====================================================================
//  Sensor de nivel del tinaco con ESP32: mide el agua y te avisa por
//  Telegram antes de que te quedes sin agua. Sin mensualidad y sin programar.
//
//  Placa:   ESP32 DevKit V1 (30 pines, ESP32-WROOM-32)
//  Sensor:  HC-SR04 o JSN-SR04T (a prueba de agua)
//           TRIG -> GPIO25 · ECHO -> 1k -> GPIO26 (y 2k de GPIO26 a GND)
//  Arduino: core esp32 3.3.x · Placa "ESP32 Dev Module"
//           Partition Scheme: "Huge APP (3MB No OTA/1MB SPIFFS)"
//
//  Primera vez: crea la red Wi-Fi "Tinaco-XXXX". Conéctate con el celular,
//  abre http://192.168.4.1 y escribe tu Wi-Fi y el token de tu bot.
//  Para volver a configurar: presiona EN (RST) 3 veces seguidas.
// =====================================================================
#include <WiFi.h>
#include <ESPmDNS.h>
#include "config.h"
#include "ajustes.h"
#include "sensor.h"
#include "telegram.h"
#include "portal.h"

static unsigned long ultimoSondeo = 0;
static unsigned long ultimaMedicion = 0;
static unsigned long wifiPerdidoDesde = 0;
static unsigned long sensorFallaDesde = 0;
static bool sensorAvisado = false;
static bool reinicioRapidoLimpio = false;
static uint32_t avisosEnviados = 0;

static EstadoNivel estado = NORMAL;      // último estado avisado
static EstadoNivel candidato = NORMAL;   // estado nuevo, esperando confirmación
static int confirmaciones = 0;

// ---------------------------------------------------------------------
static String tiempoEncendido() {
  unsigned long s = millis() / 1000;
  char b[32];
  snprintf(b, sizeof(b), "%lud %02lu:%02lu:%02lu", s / 86400, (s / 3600) % 24, (s / 60) % 60, s % 60);
  return b;
}

static String textoNivel() {
  if (!ultima.valida) return "❌ El sensor no responde. Revisa los cables y que nada tape el sensor.";
  String s = "💧 Tinaco al " + String(ultima.pct) + "%\n";
  int cuadros = (ultima.pct + 5) / 10;
  for (int i = 0; i < 10; i++) s += i < cuadros ? "🟦" : "⬜";
  return s + "\nQuedan unos " + String(litrosActuales()) + " de " + String(ajustes.litros) + " litros";
}

static String textoAyuda() {
  return String("💧 Sensor del tinaco\n\n") +
    "/nivel - ver cuánta agua queda\n"
    "/lleno - calibrar: el tinaco está LLENO ahora\n"
    "/vacio - calibrar: el tinaco está VACÍO ahora\n"
    "(también con medidas: /lleno 20 y /vacio 120, en cm)\n"
    "/litros 1100 - capacidad del tinaco\n"
    "/avisobajo 25 - avisar al bajar de este %\n"
    "/avisolleno 95 - avisar al llegar a este %\n"
    "/activar - encender los avisos\n"
    "/desactivar - apagar los avisos\n"
    "/estado - ver cómo está el sensor\n"
    "/reiniciar - reiniciar el sensor\n"
    "/borrar_config SI - borrar Wi-Fi y bot";
}

static String textoEstado() {
  String s = "📊 Estado\n";
  s += ultima.valida ? "Nivel: " + String(ultima.pct) + "% (agua a " + String(ultima.cm, 1) + " cm)\n" : String("Sensor: NO RESPONDE ❌\n");
  s += String("Avisos: ") + (ajustes.avisos ? "ACTIVADOS ✅" : "desactivados ⏸️") + "\n";
  s += "Aviso de agua baja: " + String(ajustes.avisoBajo) + "%\n";
  s += "Aviso de lleno: " + String(ajustes.avisoLleno) + "%\n";
  s += "Lleno: " + String(ajustes.lleno, 1) + " cm · Vacío: " + String(ajustes.vacio, 1) + " cm\n";
  s += "Capacidad: " + String(ajustes.litros) + " litros\n";
  s += "Avisos enviados: " + String(avisosEnviados) + "\n";
  s += "Wi-Fi: " + WiFi.SSID() + " (" + String(WiFi.RSSI()) + " dBm)\n";
  s += "IP local: http://" + WiFi.localIP().toString() + "\n";
  s += "Encendido: " + tiempoEncendido() + "\n";
  s += "Memoria libre: " + String(ESP.getFreeHeap() / 1024) + " KB\n";
  s += "Firmware " VERSION_FIRMWARE;
  return s;
}

// ---------------------------------------------------------------------
// /lleno y /vacio: usan la medida escrita o, si no hay, la lectura actual.
static void calibrar(const String& chat, const String& arg, bool esLleno) {
  float cm;
  if (arg.length()) {
    cm = arg.toFloat();
  } else {
    medirNivel();
    if (!ultima.valida) { enviarMensaje(chat, textoNivel()); return; }
    cm = ultima.cm;
  }
  float vacio = esLleno ? ajustes.vacio : cm;
  float lleno = esLleno ? cm : ajustes.lleno;
  if (!medidasValidas(vacio, lleno)) {
    enviarMensaje(chat, "⚠️ No se guardó: con " + String(cm, 1) + " cm quedaría lleno a " + String(lleno, 1) +
      " cm y vacío a " + String(vacio, 1) + " cm.\nLa distancia al fondo debe ser al menos 10 cm mayor que la de lleno (entre 2 y 400 cm).");
    return;
  }
  ajustes.vacio = vacio;
  ajustes.lleno = lleno;
  guardarAjustes();
  medirNivel();
  enviarMensaje(chat, String("✅ Guardado: ") + (esLleno ? "LLENO" : "VACÍO") + " = " + String(cm, 1) + " cm\n\n" + textoNivel());
}

static void procesarComando(const MensajeTelegram& m) {
  String txt = m.texto;
  txt.trim();
  Serial.printf("[TELEGRAM] Mensaje de %s (%s): %s\n", m.nombre.c_str(), m.chatId.c_str(), txt.c_str());

  // Sin dueño todavía: el primero que mande /start se queda con el sensor.
  if (ajustes.chatId.isEmpty()) {
    if (txt.startsWith("/start")) {
      ajustes.chatId = m.chatId;
      guardarAjustes();
      Serial.printf("[TELEGRAM] Dueno registrado: %s (chat %s)\n", m.nombre.c_str(), m.chatId.c_str());
      enviarMensaje(m.chatId, "✅ Listo " + m.nombre + ", este sensor ahora es tuyo.\nTe avisaré cuando quede poca agua y cuando se llene.\n\n" + textoAyuda());
    } else {
      enviarMensaje(m.chatId, "Manda /start para vincular este sensor contigo.");
    }
    return;
  }
  if (m.chatId != ajustes.chatId) {
    Serial.printf("[TELEGRAM] Rechazado: el chat %s no es el dueno\n", m.chatId.c_str());
    enviarMensaje(m.chatId, "⛔ Este sensor es privado.");
    return;
  }

  // Comandos: sin distinguir mayúsculas y quitando el @NombreDelBot.
  String cmd = txt, arg = "";
  int esp = txt.indexOf(' ');
  if (esp > 0) { cmd = txt.substring(0, esp); arg = txt.substring(esp + 1); arg.trim(); }
  int arroba = cmd.indexOf('@');
  if (arroba > 0) cmd = cmd.substring(0, arroba);
  cmd.toLowerCase();

  const String& chat = m.chatId;
  if (cmd == "/start" || cmd == "/ayuda" || cmd == "/help") {
    enviarMensaje(chat, textoAyuda());
  } else if (cmd == "/nivel") {
    medirNivel();
    enviarMensaje(chat, textoNivel());
  } else if (cmd == "/lleno") {
    calibrar(chat, arg, true);
  } else if (cmd == "/vacio") {
    calibrar(chat, arg, false);
  } else if (cmd == "/litros") {
    long l = arg.toInt();
    if (l < 1 || l > 100000) { enviarMensaje(chat, "Usa: /litros 1100   (de 1 a 100000)"); return; }
    ajustes.litros = l; guardarAjustes();
    enviarMensaje(chat, "✅ Capacidad: " + String(l) + " litros");
  } else if (cmd == "/avisobajo") {
    long p = arg.toInt();
    if (p < 15 || p > 60) { enviarMensaje(chat, "Usa: /avisobajo 25   (de 15 a 60)"); return; }
    ajustes.avisoBajo = p; guardarAjustes();
    enviarMensaje(chat, "✅ Te aviso cuando el tinaco baje a " + String(p) + "%");
  } else if (cmd == "/avisolleno") {
    long p = arg.toInt();
    if (p < 70 || p > 100) { enviarMensaje(chat, "Usa: /avisolleno 95   (de 70 a 100)"); return; }
    ajustes.avisoLleno = p; guardarAjustes();
    enviarMensaje(chat, "✅ Te aviso cuando el tinaco llegue a " + String(p) + "%");
  } else if (cmd == "/activar") {
    ajustes.avisos = true; guardarAjustes();
    enviarMensaje(chat, "✅ Avisos activados.");
  } else if (cmd == "/desactivar") {
    ajustes.avisos = false; guardarAjustes();
    enviarMensaje(chat, "⏸️ Avisos desactivados. Puedes consultar con /nivel.");
  } else if (cmd == "/estado") {
    medirNivel();
    enviarMensaje(chat, textoEstado());
  } else if (cmd == "/reiniciar") {
    enviarMensaje(chat, "🔁 Reiniciando...");
    confirmarMensajes();
    delay(500);
    ESP.restart();
  } else if (cmd == "/borrar_config") {
    if (arg != "SI") { enviarMensaje(chat, "⚠️ Esto borra el Wi-Fi y el bot. Para confirmar manda:\n/borrar_config SI"); return; }
    enviarMensaje(chat, "🧹 Configuración borrada. Conéctate a la red Tinaco-XXXX para configurarlo de nuevo.");
    confirmarMensajes();
    borrarAjustes();
    delay(500);
    ESP.restart();
  } else {
    enviarMensaje(chat, "No conozco ese comando.\n\n" + textoAyuda());
  }
}

// ---------------------------------------------------------------------
static bool avisar(const String& texto) {
  if (!enviarMensaje(ajustes.chatId, texto)) return false;
  avisosEnviados++;
  return true;
}

static String avisoDeCambio(EstadoNivel antes, EstadoNivel ahora) {
  if (ahora == CRITICO) return "🚨 ¡Casi no hay agua!\n" + textoNivel();
  if (ahora == BAJO && antes != CRITICO) return "⚠️ Tinaco bajo\n" + textoNivel();
  if (ahora == LLENO) return "✅ ¡Tinaco lleno! Ya puedes apagar la bomba.\n" + textoNivel();
  if (ahora == NORMAL && antes != LLENO) return "👍 El tinaco se está recuperando\n" + textoNivel();
  return "";   // cambios que no hace falta avisar
}

static void vigilarNivel() {
  medirNivel();
  bool puedeAvisar = ajustes.avisos && ajustes.chatId.length();

  if (!ultima.valida) {
    confirmaciones = 0;
    if (!sensorFallaDesde) { sensorFallaDesde = millis(); Serial.println("[SENSOR] Sin lectura. Revisa los cables."); }
    if (!sensorAvisado && puedeAvisar && millis() - sensorFallaDesde > SENSOR_FALLA_MS)
      sensorAvisado = avisar("🔧 Llevo 5 minutos sin poder medir el tinaco. Revisa los cables y el sensor.");
    return;
  }
  sensorFallaDesde = 0;
  if (sensorAvisado && avisar("🔧 El sensor volvió a medir.\n" + textoNivel())) sensorAvisado = false;
  Serial.printf("[SENSOR] %.1f cm -> %d%%\n", ultima.cm, ultima.pct);

  EstadoNivel nuevo = siguienteEstado(estado, ultima.pct, ajustes.avisoBajo, ajustes.avisoLleno);
  if (nuevo == estado) { confirmaciones = 0; return; }
  if (nuevo != candidato || confirmaciones == 0) { candidato = nuevo; confirmaciones = 1; }
  else confirmaciones++;
  if (confirmaciones < LECTURAS_CONFIRMAR) return;

  confirmaciones = 0;
  String texto = avisoDeCambio(estado, nuevo);
  // Si el mensaje no salió (sin internet), no se cambia el estado y se reintenta.
  if (puedeAvisar && texto.length() && !avisar(texto)) return;
  estado = nuevo;
}

// ---------------------------------------------------------------------
static bool conectarWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname("tinaco");
  WiFi.begin(ajustes.ssid.c_str(), ajustes.clave.c_str());
  Serial.printf("[WIFI] Conectando a %s", ajustes.ssid.c_str());
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < WIFI_TIMEOUT_MS) {
    digitalWrite(PIN_LED, (millis() / 500) % 2 ? HIGH : LOW);
    Serial.print('.');
    delay(250);
  }
  Serial.println();
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[WIFI] No se pudo conectar. Revisa la contrasena y que la red sea de 2.4 GHz.");
    return false;
  }
  WiFi.setAutoReconnect(true);
  WiFi.setSleep(false);  // respuesta más rápida del bot
  Serial.printf("[WIFI] Conectado. IP: %s (senal %d dBm)\n", WiFi.localIP().toString().c_str(), WiFi.RSSI());
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(300);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);

  Serial.println();
  Serial.println("==============================================");
  Serial.println("  SENSOR DE NIVEL DEL TINACO  v" VERSION_FIRMWARE);
  Serial.println("==============================================");

  cargarAjustes();
  iniciarSensor();
  int reinicios = contarReinicioRapido();
  bool forzarPortal = false;
  if (reinicios >= REINICIOS_PARA_PORTAL) {
    Serial.println("[INICIO] 3 reinicios seguidos: abriendo el modo configuracion.");
    limpiarReinicioRapido();
    forzarPortal = true;
  }

  if (!ajustes.configurado() || forzarPortal || !conectarWiFi()) {
    iniciarPortal();
    return;
  }

  if (MDNS.begin("tinaco")) Serial.println("[WIFI] Tambien en http://tinaco.local");
  iniciarPaginaLocal();
  iniciarTelegram();
  descartarMensajesViejos();
  digitalWrite(PIN_LED, HIGH);   // encendido fijo = conectado

  medirNivel();
  if (ajustes.chatId.isEmpty()) {
    Serial.println();
    Serial.println("**************************************************************");
    Serial.println("*  FALTA VINCULAR TU TELEGRAM");
    Serial.println("*  Abre tu bot en Telegram y mandale  /start");
    Serial.println("**************************************************************");
  } else {
    bool enviado = enviarMensaje(ajustes.chatId, "✅ Sensor del tinaco encendido\n" + textoNivel() +
      "\nVer en tu red: http://" + WiFi.localIP().toString() + "\n/ayuda para ver los comandos");
    // Ese mensaje ya dice el nivel: no se repite como aviso.
    if (enviado && ultima.valida) estado = siguienteEstado(NORMAL, ultima.pct, ajustes.avisoBajo, ajustes.avisoLleno);
  }
}

void loop() {
  if (!reinicioRapidoLimpio && millis() > 8000) {
    limpiarReinicioRapido();
    reinicioRapidoLimpio = true;
  }

  if (enPortal) { atenderPortal(); return; }

  servidor.handleClient();

  // Wi-Fi caído más de 5 minutos: reiniciar.
  if (WiFi.status() != WL_CONNECTED) {
    if (!wifiPerdidoDesde) { wifiPerdidoDesde = millis(); Serial.println("[WIFI] Conexion perdida, reintentando..."); }
    if (millis() - wifiPerdidoDesde > 5UL * 60UL * 1000UL) ESP.restart();
    digitalWrite(PIN_LED, (millis() / 500) % 2 ? HIGH : LOW);
    delay(20);
    return;
  }
  if (wifiPerdidoDesde) { wifiPerdidoDesde = 0; digitalWrite(PIN_LED, HIGH); Serial.println("[WIFI] Reconectado"); }

  if (millis() - ultimaMedicion > MEDIR_CADA_MS) {
    ultimaMedicion = millis();
    vigilarNivel();
  }

  if (millis() - ultimoSondeo > SONDEO_TELEGRAM_MS) {
    ultimoSondeo = millis();
    MensajeTelegram m;
    if (leerMensaje(m) && m.texto.length()) procesarComando(m);
  }
  delay(10);
}
