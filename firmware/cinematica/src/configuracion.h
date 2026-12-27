#pragma once
#include <Arduino.h>

// Cambiar a true cuando esten puestas las ecuaciones en cinematica.cpp
const bool ECUACIONES_LISTAS = false;

// Cambiar a true cuando esten medidos todos los valores marcados con MEDIR
const bool MEDIDAS_LISTAS = false;

// ---------- Medidas del brazo, en milimetros ----------
const float ALTURA_HOMBRO = 0;     // MEDIR: de la mesa al eje del hombro
const float DISTANCIA_HOMBRO = 0;  // MEDIR: horizontal, del eje de la cadera al del hombro
const float ESLABON_1 = 150;       // del hombro al codo
const float ESLABON_2 = 100;       // del codo a la muneca
const float LARGO_GRIPPER = 0;     // MEDIR: vertical, de donde cuelga el gripper a la punta de los dedos

const float Z_MINIMA = 0;          // la mesa esta en z = 0

// ---------- Relacion entre el robot y las ecuaciones ----------
// ANGULO: cuanto vale el angulo de la ecuacion cuando el eje toca su switch
// SENTIDO: 1 si ese angulo aumenta al alejarse del switch, -1 si disminuye
const float ANGULO_CADERA = 0;     // MEDIR
const float ANGULO_HOMBRO = 0;     // MEDIR
const float ANGULO_CODO = 0;       // MEDIR
const float ANGULO_MUNECA = 0;     // MEDIR: con la muneca en su posicion 0

const int SENTIDO_CADERA = 1;      // MEDIR
const int SENTIDO_HOMBRO = 1;      // MEDIR
const int SENTIDO_CODO = 1;        // MEDIR
const int SENTIDO_MUNECA = 1;      // MEDIR: al ir de su posicion 0 a la 90

// ---------- Recorrido desde el switch, en grados ----------
const int RECORRIDO_CADERA = 200;  // MEDIR
const int RECORRIDO_HOMBRO = 120;  // MEDIR
const int RECORRIDO_CODO = 150;    // MEDIR
const int RECORRIDO_MUNECA = 90;

// ---------- Velocidades, en pasos por segundo ----------
const int VELOCIDAD_INICIAL = 100;
const int VELOCIDAD_MAXIMA = 400;
const int VELOCIDAD_CERO_LENTA = 100;
