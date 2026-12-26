// =====================================================================
//  Sensor de nivel del tinaco -> aviso a Telegram
//  config.h : pines y valores por defecto
// =====================================================================
#pragma once

#define VERSION_FIRMWARE "1.0.0"

// ---------- Sensor ultrasónico (HC-SR04 o JSN-SR04T) ----------
#define PIN_TRIG   25   // directo al TRIG del sensor
#define PIN_ECHO   26   // con divisor 1k / 2k: el ECHO entrega 5 V

// ---------- LED azul de la placa ----------
#define PIN_LED    2    // activo en HIGH (algunas placas no lo traen)

// ---------- Medidas del tinaco por defecto (se cambian desde el celular) ----------
#define DIST_VACIO_CM   120  // del sensor al fondo
#define DIST_LLENO_CM   20   // del sensor al agua con el tinaco lleno
#define LITROS_TINACO   1100
#define AVISO_BAJO_PCT  25
#define AVISO_LLENO_PCT 95

// ---------- Tiempos ----------
#define MEDIR_CADA_MS         5000
#define LECTURAS_CONFIRMAR    3      // lecturas seguidas antes de avisar (olas al llenarse)
#define SENSOR_FALLA_MS       (5UL * 60UL * 1000UL)
#define SONDEO_TELEGRAM_MS    1500
#define WIFI_TIMEOUT_MS       30000
#define PORTAL_TIMEOUT_MS     (5UL * 60UL * 1000UL) // solo si ya había configuración
#define REINICIOS_PARA_PORTAL 3      // presionar EN 3 veces seguidas abre el portal
