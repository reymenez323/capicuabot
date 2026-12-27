#include <Arduino.h>
#include "cinematica.h"
#include "configuracion.h"

// Trigonometria en grados
float seno(float grados) { return sin(radians(grados)); }
float coseno(float grados) { return cos(radians(grados)); }
float arcocoseno(float valor) { return degrees(acos(valor)); }
float arcotangente2(float y, float x) { return degrees(atan2(y, x)); }

// Medidas con los nombres de la tabla DH
const float d1 = ALTURA_HOMBRO;
const float a1 = DISTANCIA_HOMBRO;
const float a2 = ESLABON_1;
const float a3 = ESLABON_2;
const float h = LARGO_GRIPPER;  // el gripper cuelga, se resta en z

Punto cinematicaDirecta(Angulos angulos) {
  float t1 = angulos.cadera;
  float t2 = angulos.hombro;
  float t3 = angulos.codo;
  float t4 = angulos.muneca;

  Punto punto = {0, 0, 0, 0};

  // ===== ECUACIONES DE LA DIRECTA =====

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

  // ===== ECUACIONES DE LA INVERSA =====
  // Si el brazo no llega a ese punto: return false;

  // angulos.cadera =
  // angulos.hombro =
  // angulos.codo =
  // angulos.muneca =

  // ====================================

  return true;
}
