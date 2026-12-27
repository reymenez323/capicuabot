#include <Arduino.h>
#include "cinematica.h"
#include "configuracion.h"

const float L1 = ALTURA_HOMBRO;
const float L2 = ESLABON_1;
const float L3 = ESLABON_2;

// q1 = cadera, q2 = hombro, q3 = codo, q4 = muneca
// Con q2 = 0 el primer eslabon queda horizontal, y al aumentar baja.
// Con q3 = 0 el brazo queda estirado, y al aumentar el segundo eslabon baja.

Punto cinematicaDirecta(Angulos angulos) {
  float q1 = radians(angulos.cadera);
  float q2 = radians(angulos.hombro);
  float q3 = radians(angulos.codo);

  float alcance = L2 * cos(q2) + L3 * cos(q2 + q3);

  Punto punto;
  punto.x = alcance * cos(q1);
  punto.y = alcance * sin(q1);
  punto.z = L1 - L2 * sin(q2) - L3 * sin(q2 + q3) - LARGO_GRIPPER;
  punto.giro = angulos.cadera + angulos.muneca;
  return punto;
}

bool cinematicaInversa(Punto punto, Angulos &angulos) {
  // Las ecuaciones llegan a la muneca, que esta encima de la punta de los dedos
  float Px = punto.x;
  float Py = punto.y;
  float Pz = punto.z + LARGO_GRIPPER;

  float alcance = sqrt(Px * Px + Py * Py);
  float bajada = L1 - Pz;

  float cosQ3 = (alcance * alcance + bajada * bajada - L2 * L2 - L3 * L3) / (2 * L2 * L3);
  if (cosQ3 < -1 || cosQ3 > 1) {
    return false;  // muy lejos o muy cerca
  }
  float senQ3 = sqrt(1 - cosQ3 * cosQ3);

  float q1 = atan2(Py, Px);
  float q3 = atan2(senQ3, cosQ3);
  float q2 = atan2(bajada, alcance) - atan2(L3 * senQ3, L2 + L3 * cosQ3);

  angulos.cadera = degrees(q1);
  angulos.hombro = degrees(q2);
  angulos.codo = degrees(q3);
  angulos.muneca = punto.giro - angulos.cadera;  // para que la ficha quede con el giro pedido
  return true;
}
