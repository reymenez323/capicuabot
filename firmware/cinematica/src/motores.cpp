#include <Arduino.h>
#include <EEPROM.h>
#include <Servo.h>
#include "configuracion.h"
#include "motores.h"

struct Motor {
  String nombre;
  int pinDir, pinPaso, pinEnable, pinSwitch;
  int reduccion;
  float anguloEnSwitch;
  int sentido;
  int recorrido;
  long posicion;  // en pasos, 0 es donde toca el switch
};

Motor motores[3] = {
  {"cadera", 7, 8, 23, 2, 4, CADERA_EN_SWITCH, SENTIDO_CADERA, RECORRIDO_CADERA, 0},
  {"hombro", 9, 10, 24, 3, 20, HOMBRO_EN_SWITCH, SENTIDO_HOMBRO, RECORRIDO_HOMBRO, 0},
  {"codo", 11, 12, 25, 4, 5, CODO_EN_SWITCH, SENTIDO_CODO, RECORRIDO_CODO, 0},
};
const int CADERA = 0;
const int HOMBRO = 1;
const int CODO = 2;

const float PASOS_POR_VUELTA = 1600;  // 200 pasos con micropaso de 1/8

Servo servoMuneca;
Servo servoDedos;
const int PIN_MUNECA = 44;
const int PIN_DEDOS = 6;
int anguloMuneca;
int anguloDedos;

bool ceroListo = false;

// Lo que se guardo en la EEPROM con prueba_cero.
// No cambien el orden de estos datos o se leeran mal.
struct {
  int version;
  bool invertido[3];
  bool verificado[3];
  int muneca0;
  int muneca90;
} guardado;

struct {
  int version;
  int cerrado;
  int abierto;
  int agarre;
} guardadoDedos;

void prepararMotores() {
  for (Motor &motor : motores) {
    digitalWrite(motor.pinEnable, HIGH);
    pinMode(motor.pinEnable, OUTPUT);
    pinMode(motor.pinDir, OUTPUT);
    pinMode(motor.pinPaso, OUTPUT);
    pinMode(motor.pinSwitch, INPUT_PULLUP);
  }
  EEPROM.get(0, guardado);
  EEPROM.get(100, guardadoDedos);
  anguloMuneca = guardado.muneca0;
  anguloDedos = guardadoDedos.cerrado;
}

// El TB6600 se activa con LOW
void activarMotores() {
  for (Motor &motor : motores) {
    digitalWrite(motor.pinEnable, LOW);
  }
  delay(5);
}

void soltarMotores() {
  for (Motor &motor : motores) {
    digitalWrite(motor.pinEnable, HIGH);
  }
  ceroListo = false;
}

bool tieneCero() {
  return ceroListo;
}

// Cualquier cosa que se escriba durante un movimiento lo detiene
bool seMandoParar() {
  if (!Serial.available()) {
    return false;
  }
  Serial.readString();
  Serial.println("Parado.");
  return true;
}

long gradosAPasos(int i, float grados) {
  return round(grados / 360 * PASOS_POR_VUELTA * motores[i].reduccion);
}

float pasosAGrados(int i, long pasos) {
  return pasos * 360 / (PASOS_POR_VUELTA * motores[i].reduccion);
}

void darPaso(int i, bool haciaSwitch) {
  Motor &motor = motores[i];
  digitalWrite(motor.pinDir, haciaSwitch != guardado.invertido[i]);
  delayMicroseconds(10);
  digitalWrite(motor.pinPaso, HIGH);
  delayMicroseconds(10);
  digitalWrite(motor.pinPaso, LOW);
  motor.posicion += haciaSwitch ? -1 : 1;
}

void esperar(int pasosPorSegundo) {
  delayMicroseconds(1000000 / pasosPorSegundo);
}

// ---------- Hacer cero ----------

// Lee cinco veces porque los motores meten ruido
bool switchPresionado(int i) {
  for (int lectura = 0; lectura < 5; lectura++) {
    if (digitalRead(motores[i].pinSwitch) == HIGH) {
      return false;
    }
    delayMicroseconds(100);
  }
  return true;
}

bool acercarseAlSwitch(int i, int gradosMaximos, int velocidad) {
  long pasosMaximos = gradosAPasos(i, gradosMaximos);

  for (long paso = 0; paso < pasosMaximos; paso++) {
    if (switchPresionado(i)) {
      return true;
    }
    if (seMandoParar()) {
      return false;
    }
    darPaso(i, true);
    esperar(velocidad);
  }
  Serial.println("No encontro el switch de " + motores[i].nombre);
  return false;
}

// Se aleja hasta que el switch se suelte, y luego 5 grados mas
bool alejarseDelSwitch(int i) {
  long pasosMaximos = gradosAPasos(i, 60);
  long pasosExtra = gradosAPasos(i, 5);

  while (pasosExtra > 0) {
    if (switchPresionado(i)) {
      pasosMaximos--;
    } else {
      pasosExtra--;
    }
    if (pasosMaximos == 0) {
      Serial.println("El switch de " + motores[i].nombre + " no se suelta");
      return false;
    }
    if (seMandoParar()) {
      return false;
    }
    darPaso(i, false);
    esperar(VELOCIDAD_NORMAL);
  }
  return true;
}

// Toca el switch rapido, se aleja y lo vuelve a tocar lento
bool hacerCeroDe(int i) {
  Serial.println("Cero de " + motores[i].nombre);

  if (switchPresionado(i) && !alejarseDelSwitch(i)) return false;
  if (!acercarseAlSwitch(i, motores[i].recorrido, VELOCIDAD_NORMAL)) return false;
  if (!alejarseDelSwitch(i)) return false;
  if (!acercarseAlSwitch(i, 70, VELOCIDAD_LENTA)) return false;

  motores[i].posicion = 0;
  return true;
}

bool sentidosVerificados() {
  return guardado.version == 1201 && guardado.verificado[CADERA] &&
         guardado.verificado[HOMBRO] && guardado.verificado[CODO];
}

void hacerCero() {
  ceroListo = false;
  if (!sentidosVerificados()) {
    Serial.println("Primero suban prueba_cero y usen el comando probar.");
    return;
  }

  activarMotores();
  ceroListo = hacerCeroDe(HOMBRO) && hacerCeroDe(CODO) && hacerCeroDe(CADERA);
  Serial.println(ceroListo ? "Cero listo." : "No se completo el cero.");
}

// ---------- Servos ----------

// Va grado por grado para que no se mueva de golpe
bool moverServo(Servo &servo, int pin, int &angulo, int destino) {
  servo.write(angulo);
  if (!servo.attached()) {
    servo.attach(pin);
  }
  while (angulo != destino) {
    if (seMandoParar()) {
      return false;
    }
    angulo += (destino > angulo) ? 1 : -1;
    servo.write(angulo);
    delay(15);
  }
  return true;
}

void moverDedos(int destino) {
  if (guardadoDedos.version != 1301 || destino < 0) {
    Serial.println("Primero calibren los dedos con prueba_cero.");
    return;
  }
  moverServo(servoDedos, PIN_DEDOS, anguloDedos, destino);
}

void abrirDedos() { moverDedos(guardadoDedos.abierto); }
void cerrarDedos() { moverDedos(guardadoDedos.cerrado); }
void agarrarFicha() { moverDedos(guardadoDedos.agarre); }

bool moverMuneca(float grados) {
  float gradosDeServo = guardado.muneca90 - guardado.muneca0;
  int destino = round(guardado.muneca0 + grados / 90 * gradosDeServo);
  return moverServo(servoMuneca, PIN_MUNECA, anguloMuneca, destino);
}

// ---------- Mover el brazo ----------

// Las ecuaciones pueden dar -170 o 190 para la misma posicion.
// Esto lo deja como grados desde el switch, de 0 a 360.
float gradosDesdeSwitch(float angulo, float anguloEnSwitch, int sentido) {
  float grados = fmod((angulo - anguloEnSwitch) * sentido, 360);
  if (grados < 0) {
    grados += 360;
  }
  if (grados > 359.5) {
    grados = 0;  // era 0 con error de redondeo
  }
  return grados;
}

bool puedeGirar(String nombre, float grados, int recorrido) {
  if (grados <= recorrido + 0.5) {
    return true;
  }
  Serial.println("No puede: " + nombre + " se sale de su recorrido.");
  return false;
}

// Mueve los tres motores a la vez. El que da mas pasos marca el ritmo
bool moverMotores(float grados[3]) {
  long pasos[3];
  bool haciaSwitch[3];
  long masLargo = 0;

  for (int i = 0; i < 3; i++) {
    long faltan = gradosAPasos(i, grados[i]) - motores[i].posicion;
    haciaSwitch[i] = faltan < 0;
    pasos[i] = abs(faltan);
    masLargo = max(masLargo, pasos[i]);
  }

  long cuenta[3] = {0, 0, 0};
  for (long paso = 0; paso < masLargo; paso++) {
    if (seMandoParar()) {
      return false;
    }
    for (int i = 0; i < 3; i++) {
      cuenta[i] += pasos[i];
      if (cuenta[i] >= masLargo) {
        cuenta[i] -= masLargo;
        darPaso(i, haciaSwitch[i]);
      }
    }

    // Arranca y frena suave para que el gripper no se balancee
    long pasosAlExtremo = min(paso, masLargo - paso);
    esperar(min(VELOCIDAD_LENTA + pasosAlExtremo, VELOCIDAD_NORMAL));
  }
  return true;
}

bool moverBrazo(Angulos destino) {
  float muneca = gradosDesdeSwitch(destino.muneca, MUNECA_EN_CERO, SENTIDO_MUNECA);
  float grados[3] = {
    gradosDesdeSwitch(destino.cadera, CADERA_EN_SWITCH, SENTIDO_CADERA),
    gradosDesdeSwitch(destino.hombro, HOMBRO_EN_SWITCH, SENTIDO_HOMBRO),
    gradosDesdeSwitch(destino.codo, CODO_EN_SWITCH, SENTIDO_CODO),
  };

  for (int i = 0; i < 3; i++) {
    if (!puedeGirar(motores[i].nombre, grados[i], motores[i].recorrido)) return false;
  }
  if (!puedeGirar("muneca", muneca, RECORRIDO_MUNECA)) return false;

  return moverMuneca(muneca) && moverMotores(grados);
}

float anguloDe(int i) {
  return motores[i].anguloEnSwitch + motores[i].sentido * pasosAGrados(i, motores[i].posicion);
}

Angulos dondeEstaElBrazo() {
  float gradosDeServo = guardado.muneca90 - guardado.muneca0;
  float muneca = (anguloMuneca - guardado.muneca0) / gradosDeServo * 90;

  return {anguloDe(CADERA), anguloDe(HOMBRO), anguloDe(CODO), MUNECA_EN_CERO + SENTIDO_MUNECA * muneca};
}
