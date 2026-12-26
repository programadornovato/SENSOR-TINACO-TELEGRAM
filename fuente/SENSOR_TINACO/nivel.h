// =====================================================================
//  nivel.h : cálculos del nivel (sin nada de Arduino: se comprueban
//            al compilar con pruebas/probar.bat)
// =====================================================================
#pragma once

#define DIST_MIN_CM      2.0f
#define DIST_MAX_CM      400.0f
#define CRITICO_PCT      10
#define HISTERESIS_PCT   5   // evita avisos repetidos cuando el nivel baila en el límite

enum EstadoNivel { CRITICO, BAJO, NORMAL, LLENO };

// El tinaco debe tener al menos 10 cm entre lleno y vacío.
static constexpr bool medidasValidas(float vacio, float lleno) {
  return lleno >= DIST_MIN_CM && vacio <= DIST_MAX_CM && vacio - lleno >= 10.0f;
}

// Distancia del sensor al agua -> porcentaje (0 a 100).
static constexpr int porcentajeNivel(float distancia, float vacio, float lleno) {
  if (!medidasValidas(vacio, lleno)) return 0;
  float p = (vacio - distancia) * 100.0f / (vacio - lleno);
  if (p < 0) p = 0;
  if (p > 100) p = 100;
  return (int)(p + 0.5f);
}

static constexpr EstadoNivel siguienteEstado(EstadoNivel actual, int pct, int bajo, int lleno) {
  if (pct <= CRITICO_PCT || (actual == CRITICO && pct <= CRITICO_PCT + HISTERESIS_PCT)) return CRITICO;
  if (pct <= bajo || ((actual == BAJO || actual == CRITICO) && pct <= bajo + HISTERESIS_PCT)) return BAJO;
  if (pct >= lleno || (actual == LLENO && pct >= lleno - HISTERESIS_PCT)) return LLENO;
  return NORMAL;
}

// Mediana de las lecturas válidas (las inválidas vienen como -1).
// Con menos de 3 lecturas buenas devuelve -1.
static constexpr float medianaLecturas(const float* lecturas, int n) {
  float v[15] = {};
  int k = 0;
  for (int i = 0; i < n && k < 15; i++) {
    float x = lecturas[i];
    if (x < DIST_MIN_CM || x > DIST_MAX_CM) continue;
    int j = k++;
    while (j > 0 && v[j - 1] > x) { v[j] = v[j - 1]; j--; }
    v[j] = x;
  }
  if (k < 3) return -1;
  return k % 2 ? v[k / 2] : (v[k / 2 - 1] + v[k / 2]) / 2.0f;
}
