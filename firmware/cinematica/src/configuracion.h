#pragma once

// Cambien estos dos a true cuando terminen cada parte.
// Mientras tanto el robot no se mueve.
const bool ECUACIONES_LISTAS = false;
const bool MEDIDAS_LISTAS = false;

// Medidas del brazo en milimetros
const float ALTURA_HOMBRO = 0;     // MEDIR: de la mesa al hombro
const float DISTANCIA_HOMBRO = 0;  // MEDIR: horizontal, de la cadera al hombro
const float ESLABON_1 = 150;       // del hombro al codo
const float ESLABON_2 = 100;       // del codo a la muneca
const float LARGO_GRIPPER = 0;     // MEDIR: de la muneca a la punta de los dedos

// Angulo (el de las ecuaciones) que tiene cada eje cuando toca su switch
const float CADERA_EN_SWITCH = 0;  // MEDIR
const float HOMBRO_EN_SWITCH = 0;  // MEDIR
const float CODO_EN_SWITCH = 0;    // MEDIR
const float MUNECA_EN_CERO = 0;    // MEDIR: no tiene switch, es con "muneca 0"

// 1 si ese angulo sube al alejarse del switch, -1 si baja
const int SENTIDO_CADERA = 1;      // MEDIR
const int SENTIDO_HOMBRO = 1;      // MEDIR
const int SENTIDO_CODO = 1;        // MEDIR
const int SENTIDO_MUNECA = 1;      // MEDIR: al pasar de "muneca 0" a "muneca 90"

// Cuantos grados puede girar cada eje desde su switch
const int RECORRIDO_CADERA = 200;  // MEDIR
const int RECORRIDO_HOMBRO = 120;  // MEDIR
const int RECORRIDO_CODO = 150;    // MEDIR
const int RECORRIDO_MUNECA = 90;

// Pasos por segundo
const int VELOCIDAD_LENTA = 100;
const int VELOCIDAD_NORMAL = 400;
