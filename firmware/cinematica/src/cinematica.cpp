#include "cinematica.h"
#include "configuracion.h"

// Funciones en grados, para escribir las ecuaciones igual que en el papel
float seno(float grados) { return sin(radians(grados)); }
float coseno(float grados) { return cos(radians(grados)); }
float arcocoseno(float valor) { return degrees(acos(valor)); }
float arcotangente2(float y, float x) { return degrees(atan2(y, x)); }

// El gripper cuelga siempre vertical, asi que la punta de los dedos
// queda LARGO_GRIPPER por debajo de la muneca.

Punto cinematicaDirecta(Angulos angulos) {
  float t1 = angulos.cadera;
  float t2 = angulos.hombro;
  float t3 = angulos.codo;
  float t4 = angulos.muneca;

  float d1 = ALTURA_HOMBRO;
  float a1 = DISTANCIA_HOMBRO;
  float a2 = ESLABON_1;
  float a3 = ESLABON_2;
  float h = LARGO_GRIPPER;

  Punto punto = {0, 0, 0, 0};

  // ===== ECUACIONES DE LA DIRECTA =====
  // Datos: t1, t2, t3, t4, d1, a1, a2, a3, h

  // punto.x =
  // punto.y =
  // punto.z =
  // punto.giro =

  // ====================================

  return punto;
}

bool cinematicaInversa(Punto punto, Angulos &angulos) {
  float x = punto.x;
  float y = punto.y;
  float z = punto.z;
  float giro = punto.giro;

  float d1 = ALTURA_HOMBRO;
  float a1 = DISTANCIA_HOMBRO;
  float a2 = ESLABON_1;
  float a3 = ESLABON_2;
  float h = LARGO_GRIPPER;

  // ===== ECUACIONES DE LA INVERSA =====
  // Datos: x, y, z, giro, d1, a1, a2, a3, h
  // Si el punto queda fuera de alcance: return false;

  // angulos.cadera =
  // angulos.hombro =
  // angulos.codo =
  // angulos.muneca =

  // ====================================

  return true;
}
