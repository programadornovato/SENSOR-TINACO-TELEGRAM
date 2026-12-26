// =====================================================================
//  sensor.h : lectura del sensor ultrasónico HC-SR04 / JSN-SR04T
// =====================================================================
#pragma once
#include "nivel.h"

struct Lectura {
  bool  valida = false;
  float cm = -1;     // distancia del sensor al agua
  int   pct = 0;     // nivel de 0 a 100
};

static Lectura ultima;

static void iniciarSensor() {
  pinMode(PIN_TRIG, OUTPUT);
  digitalWrite(PIN_TRIG, LOW);
  pinMode(PIN_ECHO, INPUT_PULLDOWN);
}

static float medirUnaVez() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(4);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(20);
  digitalWrite(PIN_TRIG, LOW);
  unsigned long us = pulseIn(PIN_ECHO, HIGH, 30000);
  return us ? us * 0.01715f : -1;   // 343 m/s, ida y vuelta
}

static void medirNivel() {
  float v[7];
  for (int i = 0; i < 7; i++) {
    v[i] = medirUnaVez();
    delay(60);                      // deja que se apague el eco anterior
  }
  float cm = medianaLecturas(v, 7);
  ultima.valida = cm > 0;
  if (!ultima.valida) return;
  ultima.cm  = cm;
  ultima.pct = porcentajeNivel(cm, ajustes.vacio, ajustes.lleno);
}

static uint32_t litrosActuales() { return (uint32_t)((uint64_t)ajustes.litros * ultima.pct / 100); }
