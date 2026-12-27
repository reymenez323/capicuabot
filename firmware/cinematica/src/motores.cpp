#include "motores.h"
#include "configuracion.h"
#include <EEPROM.h>
#include <Servo.h>

struct Eje {
  String nombre;
  int pinDir;
  int pinPaso;
  int pinEnable;
  int pinSwitch;
  int reduccion;
  int recorrido;
  float anguloEnSwitch;
  int sentido;
  long posicion;  // pasos desde el switch
};

const int CANTIDAD_EJES = 3;
Eje ejes[CANTIDAD_EJES] = {
  {"cadera", 7, 8, 23, 2, 4, RECORRIDO_CADERA, ANGULO_CADERA, SENTIDO_CADERA, 0},
  {"hombro", 9, 10, 24, 3, 20, RECORRIDO_HOMBRO, ANGULO_HOMBRO, SENTIDO_HOMBRO, 0},
  {"codo", 11, 12, 25, 4, 5, RECORRIDO_CODO, ANGULO_CODO, SENTIDO_CODO, 0},
};
const int ORDEN_CERO[CANTIDAD_EJES] = {1, 2, 0};

const float PASOS_POR_VUELTA = 200.0 * 8;
const int GRADOS_RETROCESO = 5;
const int GRADOS_PARA_SOLTAR = 60;
const float TOLERANCIA = 0.5;  // grados, por el redondeo de las ecuaciones

const int PIN_DEDOS = 6;
const int PIN_MUNECA = 44;
const int MS_POR_GRADO_SERVO = 15;

// Las dos calibraciones se hacen con prueba_cero y aqui solo se leen
struct Calibracion {
  int version;
  bool invertido[CANTIDAD_EJES];
  bool verificado[CANTIDAD_EJES];
  int muneca0;
  int muneca90;
};

struct CalibracionDedos {
  int version;
  int cerrado;
  int abierto;
  int agarre;
};

const int DIRECCION_DEDOS = 100;
const int VERSION_CALIBRACION = 1201;
const int VERSION_DEDOS = 1301;

Calibracion calibracion;
CalibracionDedos calDedos;

Servo servoMuneca;
Servo servoDedos;
int posicionMuneca;
int posicionDedos;

bool ceroHecho = false;

// ---------- Generales ----------

bool seMandoParar() {
  if (!Serial.available()) {
    return false;
  }
  delay(20);
  while (Serial.available()) {
    Serial.read();
  }
  Serial.println("Parado.");
  return true;
}

long gradosAPasos(const Eje &eje, float grados) {
  return round(grados * PASOS_POR_VUELTA * eje.reduccion / 360);
}

float pasosAGrados(const Eje &eje, long pasos) {
  return pasos * 360 / (PASOS_POR_VUELTA * eje.reduccion);
}

void ponerSentido(int i, bool haciaSwitch) {
  digitalWrite(ejes[i].pinDir, (haciaSwitch != calibracion.invertido[i]) ? HIGH : LOW);
}

void darPaso(Eje &eje, bool haciaSwitch) {
  digitalWrite(eje.pinPaso, HIGH);
  delayMicroseconds(10);
  digitalWrite(eje.pinPaso, LOW);
  eje.posicion += haciaSwitch ? -1 : 1;
}

void esperarPaso(int velocidad) {
  delayMicroseconds(1000000L / velocidad);
}

void prepararMotores() {
  for (Eje &eje : ejes) {
    digitalWrite(eje.pinEnable, HIGH);
    pinMode(eje.pinEnable, OUTPUT);
    pinMode(eje.pinDir, OUTPUT);
    pinMode(eje.pinPaso, OUTPUT);
    pinMode(eje.pinSwitch, INPUT_PULLUP);
  }
  EEPROM.get(0, calibracion);
  EEPROM.get(DIRECCION_DEDOS, calDedos);
  posicionMuneca = calibracion.muneca0;
  posicionDedos = calDedos.cerrado;
}

void activarMotores() {
  for (Eje &eje : ejes) {
    digitalWrite(eje.pinEnable, LOW);
  }
  delay(5);
}

void desactivarMotores() {
  for (Eje &eje : ejes) {
    digitalWrite(eje.pinEnable, HIGH);
  }
  ceroHecho = false;
}

bool tienenCero() {
  return ceroHecho;
}

bool motoresCalibrados() {
  bool listos = calibracion.version == VERSION_CALIBRACION;
  for (int i = 0; i < CANTIDAD_EJES; i++) {
    listos = listos && calibracion.verificado[i];
  }
  if (!listos) {
    Serial.println("Falta calibrar. Sube prueba_cero y usa: probar");
  }
  return listos;
}

// ---------- Cero ----------

bool switchPresionado(const Eje &eje) {
  for (int lectura = 0; lectura < 5; lectura++) {
    if (digitalRead(eje.pinSwitch) == HIGH) {
      return false;
    }
    delayMicroseconds(100);
  }
  return true;
}

bool buscarSwitch(int i, float gradosMaximos, int velocidad) {
  Eje &eje = ejes[i];
  ponerSentido(i, true);
  for (long n = gradosAPasos(eje, gradosMaximos); n > 0; n--) {
    if (switchPresionado(eje)) {
      return true;
    }
    if (seMandoParar()) {
      return false;
    }
    darPaso(eje, true);
    esperarPaso(velocidad);
  }
  Serial.println("ERROR: " + eje.nombre + " no toco su switch.");
  return false;
}

bool alejarse(int i, float grados) {
  Eje &eje = ejes[i];
  ponerSentido(i, false);
  for (long n = gradosAPasos(eje, grados); n > 0; n--) {
    if (seMandoParar()) {
      return false;
    }
    darPaso(eje, false);
    esperarPaso(VELOCIDAD_MAXIMA);
  }
  return true;
}

bool soltarSwitch(int i) {
  for (int grados = 0; switchPresionado(ejes[i]); grados++) {
    if (grados == GRADOS_PARA_SOLTAR) {
      Serial.println("ERROR: el switch de " + ejes[i].nombre + " sigue presionado.");
      return false;
    }
    if (!alejarse(i, 1)) {
      return false;
    }
  }
  return alejarse(i, GRADOS_RETROCESO);
}

bool hacerCeroEje(int i) {
  Eje &eje = ejes[i];
  Serial.println("Cero de " + eje.nombre);

  if (switchPresionado(eje) && !soltarSwitch(i)) {
    return false;
  }
  if (!buscarSwitch(i, eje.recorrido, VELOCIDAD_MAXIMA) || !soltarSwitch(i)) {
    return false;
  }
  if (!buscarSwitch(i, GRADOS_PARA_SOLTAR + 2 * GRADOS_RETROCESO, VELOCIDAD_CERO_LENTA)) {
    return false;
  }
  eje.posicion = 0;
  return true;
}

bool hacerCero() {
  ceroHecho = false;
  if (!motoresCalibrados()) {
    return false;
  }
  activarMotores();
  for (int i : ORDEN_CERO) {
    if (!hacerCeroEje(i)) {
      Serial.println("Cero cancelado. Los motores siguen activados.");
      return false;
    }
  }
  ceroHecho = true;
  Serial.println("Los tres ejes tienen cero.");
  return true;
}

// ---------- Servos ----------

bool moverServo(Servo &servo, int pin, int &posicion, int destino) {
  servo.write(posicion);
  if (!servo.attached()) {
    servo.attach(pin);
  }
  while (posicion != destino) {
    if (seMandoParar()) {
      return false;
    }
    posicion += (destino > posicion) ? 1 : -1;
    servo.write(posicion);
    delay(MS_POR_GRADO_SERVO);
  }
  return true;
}

void moverDedos(int destino) {
  if (calDedos.version != VERSION_DEDOS || destino < 0 || destino > 180) {
    Serial.println("Falta calibrar los dedos con prueba_cero.");
    return;
  }
  moverServo(servoDedos, PIN_DEDOS, posicionDedos, destino);
}

void abrirDedos() { moverDedos(calDedos.abierto); }
void cerrarDedos() { moverDedos(calDedos.cerrado); }
void agarrarFicha() { moverDedos(calDedos.agarre); }

// ---------- Mover el brazo ----------

// Pasa un angulo de las ecuaciones a grados desde el switch, entre 0 y 360
float desdeSwitch(float angulo, float anguloEnSwitch, int sentido) {
  float grados = fmod((angulo - anguloEnSwitch) * sentido, 360);
  if (grados < 0) {
    grados += 360;
  }
  return (grados > 360 - TOLERANCIA) ? 0 : grados;
}

float desdeSwitch(const Eje &eje, float angulo) {
  return desdeSwitch(angulo, eje.anguloEnSwitch, eje.sentido);
}

float munecaDesdeCero(float angulo) {
  return desdeSwitch(angulo, ANGULO_MUNECA, SENTIDO_MUNECA);
}

float anguloActual(const Eje &eje) {
  return eje.anguloEnSwitch + eje.sentido * pasosAGrados(eje, eje.posicion);
}

Angulos angulosActuales() {
  float muneca = 90.0 * (posicionMuneca - calibracion.muneca0) / (calibracion.muneca90 - calibracion.muneca0);
  return {anguloActual(ejes[0]), anguloActual(ejes[1]), anguloActual(ejes[2]),
          ANGULO_MUNECA + SENTIDO_MUNECA * muneca};
}

bool revisarRecorrido(String nombre, float grados, int recorrido) {
  if (grados <= recorrido + TOLERANCIA) {
    return true;
  }
  Serial.println("Fuera del recorrido de " + nombre + ".");
  return false;
}

bool dentroDelRecorrido(Angulos a) {
  return revisarRecorrido("cadera", desdeSwitch(ejes[0], a.cadera), RECORRIDO_CADERA) &&
         revisarRecorrido("hombro", desdeSwitch(ejes[1], a.hombro), RECORRIDO_HOMBRO) &&
         revisarRecorrido("codo", desdeSwitch(ejes[2], a.codo), RECORRIDO_CODO) &&
         revisarRecorrido("muneca", munecaDesdeCero(a.muneca), RECORRIDO_MUNECA);
}

// Los tres motores arrancan y terminan juntos
bool moverEjes(Angulos a) {
  float angulos[CANTIDAD_EJES] = {a.cadera, a.hombro, a.codo};
  long pasos[CANTIDAD_EJES];
  long acumulado[CANTIDAD_EJES] = {0, 0, 0};
  bool haciaSwitch[CANTIDAD_EJES];
  long total = 0;

  for (int i = 0; i < CANTIDAD_EJES; i++) {
    long destino = gradosAPasos(ejes[i], desdeSwitch(ejes[i], angulos[i]));
    haciaSwitch[i] = destino < ejes[i].posicion;
    pasos[i] = labs(destino - ejes[i].posicion);
    total = max(total, pasos[i]);
    ponerSentido(i, haciaSwitch[i]);
  }
  delay(1);

  for (long n = 0; n < total; n++) {
    if (seMandoParar()) {
      return false;
    }
    for (int i = 0; i < CANTIDAD_EJES; i++) {
      acumulado[i] += pasos[i];
      if (acumulado[i] >= total) {
        acumulado[i] -= total;
        darPaso(ejes[i], haciaSwitch[i]);
      }
    }
    // Acelera al empezar y frena al terminar, para que el gripper no se balancee
    long distanciaAlExtremo = min(n, total - n);
    esperarPaso(min(VELOCIDAD_INICIAL + distanciaAlExtremo, (long)VELOCIDAD_MAXIMA));
  }
  return true;
}

bool moverMuneca(float angulo) {
  float grados = munecaDesdeCero(angulo);
  int destino = round(calibracion.muneca0 + grados * (calibracion.muneca90 - calibracion.muneca0) / 90);
  return moverServo(servoMuneca, PIN_MUNECA, posicionMuneca, destino);
}

bool moverA(Angulos destino) {
  return dentroDelRecorrido(destino) && moverMuneca(destino.muneca) && moverEjes(destino);
}
