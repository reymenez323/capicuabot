#pragma once

// Punta de los dedos, en milimetros. El giro es el de la ficha, en grados
struct Punto {
  float x;
  float y;
  float z;
  float giro;
};

// En grados
struct Angulos {
  float cadera;
  float hombro;
  float codo;
  float muneca;
};

Punto cinematicaDirecta(Angulos angulos);

// Devuelve false si el punto no se puede alcanzar
bool cinematicaInversa(Punto punto, Angulos &angulos);
