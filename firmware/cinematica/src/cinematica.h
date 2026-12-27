#pragma once

// Donde esta la punta de los dedos (mm) y cuanto esta girada la ficha (grados)
struct Punto {
  float x, y, z, giro;
};

// Angulo de cada articulacion, en grados
struct Angulos {
  float cadera, hombro, codo, muneca;
};

// Directa: de los angulos al punto
Punto cinematicaDirecta(Angulos angulos);

// Inversa: del punto a los angulos. Devuelve false si el brazo no llega
bool cinematicaInversa(Punto punto, Angulos &angulos);
