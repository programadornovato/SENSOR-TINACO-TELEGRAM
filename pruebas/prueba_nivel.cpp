// Pruebas de los cálculos de nivel.h. Las ejecuta el compilador del ESP32
// (constexpr): si algo falla, no compila y dice en qué línea. Usa probar.bat
#include "../fuente/SENSOR_TINACO/nivel.h"
#define ES(a, b) do { if ((a) != (b)) return __LINE__; } while (0)

// Devuelve 0 si todo está bien, o el número de línea que falló.
constexpr int probar() {
  ES(porcentajeNivel(120, 120, 20), 0);   ES(porcentajeNivel(20, 120, 20), 100);
  ES(porcentajeNivel(70, 120, 20), 50);   ES(porcentajeNivel(5, 120, 20), 100);
  ES(porcentajeNivel(300, 120, 20), 0);   ES(porcentajeNivel(50, 20, 120), 0);
  ES(medidasValidas(120, 20), true);      ES(medidasValidas(25, 20), false);
  ES(medidasValidas(120, 0), false);      ES(medidasValidas(500, 20), false);
  float a[] = {50, 51, -1, 300, 52, -1, 51}; ES(medianaLecturas(a, 7), 51.0f);
  float b[] = {50, -1, -1, -1, 52, -1, -1};  ES(medianaLecturas(b, 7), -1.0f);
  float c[] = {40, 42, 44, 46};              ES(medianaLecturas(c, 4), 43.0f);
  // Vaciado y llenado: un solo cambio por cada límite
  EstadoNivel e = NORMAL; int cambios = 0;
  for (int p = 80; p >= 0; p--) { EstadoNivel n = siguienteEstado(e, p, 25, 95); if (n != e) cambios++; e = n; }
  ES(e, CRITICO); ES(cambios, 2);
  cambios = 0;
  for (int p = 0; p <= 100; p++) { EstadoNivel n = siguienteEstado(e, p, 25, 95); if (n != e) cambios++; e = n; }
  ES(e, LLENO); ES(cambios, 3);
  // Olas alrededor del límite: no debe rebotar
  e = NORMAL; cambios = 0;
  for (int i = 0; i < 50; i++) { EstadoNivel n = siguienteEstado(e, i % 2 ? 24 : 28, 25, 95); if (n != e) cambios++; e = n; }
  ES(cambios, 1);
  // Límites extremos que acepta el bot
  e = LLENO;  ES(siguienteEstado(e, 64, 60, 70), NORMAL);
  ES(siguienteEstado(NORMAL, 100, 60, 100), LLENO); ES(siguienteEstado(CRITICO, 15, 15, 70), CRITICO);
  return 0;
}

template <int linea> struct FallaEnLaLinea { static_assert(linea == 0, "fallo una prueba de nivel.h"); };
template struct FallaEnLaLinea<probar()>;
