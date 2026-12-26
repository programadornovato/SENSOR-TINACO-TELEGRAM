// =====================================================================
//  ajustes.h : configuración guardada en la memoria flash (NVS)
// =====================================================================
#pragma once
#include <Preferences.h>

struct Ajustes {
  String ssid;
  String clave;
  String token;       // token del bot de Telegram (de @BotFather)
  String chatId;      // vacío = el primero que mande /start queda como dueño
  bool     avisos = true;
  float    vacio  = DIST_VACIO_CM;    // cm del sensor al fondo
  float    lleno  = DIST_LLENO_CM;    // cm del sensor al agua, lleno
  uint32_t litros = LITROS_TINACO;
  uint8_t  avisoBajo  = AVISO_BAJO_PCT;
  uint8_t  avisoLleno = AVISO_LLENO_PCT;

  bool configurado() const { return ssid.length() > 0 && token.length() > 0; }
};

static Ajustes ajustes;
static Preferences prefs;
static const char* NS_AJUSTES = "tinaco";

static void cargarAjustes() {
  prefs.begin(NS_AJUSTES, false);
  ajustes.ssid       = prefs.getString("ssid", "");
  ajustes.clave      = prefs.getString("clave", "");
  ajustes.token      = prefs.getString("token", "");
  ajustes.chatId     = prefs.getString("chat", "");
  ajustes.avisos     = prefs.getBool("avisos", true);
  ajustes.vacio      = prefs.getFloat("vacio", DIST_VACIO_CM);
  ajustes.lleno      = prefs.getFloat("lleno", DIST_LLENO_CM);
  ajustes.litros     = prefs.getUInt("litros", LITROS_TINACO);
  ajustes.avisoBajo  = prefs.getUChar("abajo", AVISO_BAJO_PCT);
  ajustes.avisoLleno = prefs.getUChar("alleno", AVISO_LLENO_PCT);
  prefs.end();
}

static void guardarAjustes() {
  prefs.begin(NS_AJUSTES, false);
  prefs.putString("ssid", ajustes.ssid);
  prefs.putString("clave", ajustes.clave);
  prefs.putString("token", ajustes.token);
  prefs.putString("chat", ajustes.chatId);
  prefs.putBool("avisos", ajustes.avisos);
  prefs.putFloat("vacio", ajustes.vacio);
  prefs.putFloat("lleno", ajustes.lleno);
  prefs.putUInt("litros", ajustes.litros);
  prefs.putUChar("abajo", ajustes.avisoBajo);
  prefs.putUChar("alleno", ajustes.avisoLleno);
  prefs.end();
}

static void borrarAjustes() {
  prefs.begin(NS_AJUSTES, false);
  prefs.clear();
  prefs.end();
}

// Contador de reinicios rápidos: 3 resets seguidos (antes de 8 s) abren el portal.
static int contarReinicioRapido() {
  prefs.begin("reinicios", false);
  int n = prefs.getInt("n", 0) + 1;
  prefs.putInt("n", n);
  prefs.end();
  return n;
}

static void limpiarReinicioRapido() {
  prefs.begin("reinicios", false);
  prefs.putInt("n", 0);
  prefs.end();
}
