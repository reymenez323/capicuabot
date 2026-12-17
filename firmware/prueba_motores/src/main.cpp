/*
  CapicuaBot - Prueba de motores

  Activa y desactiva los motores. No los hace girar.
    on          -> activa todos (quedan fijos)
    off         -> desactiva todos (quedan libres)
    on hombro   -> activa solo uno
    off hombro  -> desactiva solo uno
    estado      -> muestra cuales estan activados

  Motores: cadera, hombro, codo, muneca

  CUIDADO: al desactivar, o al reiniciar el Arduino, el brazo puede caerse.
*/

#include <Arduino.h>

// ---------- Pines (segun el diagrama electrico) ----------

struct Motor {
  String nombre;
  int pinDir;
  int pinPaso;
  int pinEnable;
  bool activado;
};

Motor motores[] = {
  // nombre   DIR  PASO  ENABLE
  {"cadera",   7,    8,    23,   false},  // TB6600
  {"hombro",   9,   10,    24,   false},  // TB6600
  {"codo",    11,   12,    25,   false},  // TB6600
  {"muneca",  22,   13,    26,   false},  // DRV8825
};

const int CANTIDAD_MOTORES = 4;

// Con nuestro cableado, los dos tipos de driver se activan en LOW
const int ACTIVAR    = LOW;
const int DESACTIVAR = HIGH;

// ---------- Control de los motores ----------

void activar(Motor &motor) {
  digitalWrite(motor.pinEnable, ACTIVAR);
  motor.activado = true;
  Serial.println(motor.nombre + ": activado");
}

void desactivar(Motor &motor) {
  digitalWrite(motor.pinEnable, DESACTIVAR);
  motor.activado = false;
  Serial.println(motor.nombre + ": desactivado");
}

void activarTodos() {
  for (Motor &motor : motores) {
    activar(motor);
    delay(150);  // uno por uno, para no cargar la fuente de golpe
  }
}

void desactivarTodos() {
  for (Motor &motor : motores) {
    desactivar(motor);
  }
}

void mostrarEstado() {
  for (Motor &motor : motores) {
    Serial.println(motor.nombre + (motor.activado ? ": activado" : ": desactivado"));
  }
}

// Devuelve el motor con ese nombre, o nullptr si no existe
Motor *buscarMotor(String nombre) {
  for (Motor &motor : motores) {
    if (motor.nombre == nombre) {
      return &motor;
    }
  }
  return nullptr;
}

// ---------- Comandos ----------

void mostrarAyuda() {
  Serial.println("Comandos: on, off, on <motor>, off <motor>, estado, ayuda");
  Serial.println("Motores:  cadera, hombro, codo, muneca");
}

void ejecutar(String texto) {
  texto.trim();
  texto.toLowerCase();

  if (texto == "") {
    return;
  }
  if (texto == "on") {
    activarTodos();
    return;
  }
  if (texto == "off") {
    desactivarTodos();
    return;
  }
  if (texto == "estado") {
    mostrarEstado();
    return;
  }
  if (texto == "ayuda") {
    mostrarAyuda();
    return;
  }

  bool quiereActivar = texto.startsWith("on ");
  bool quiereDesactivar = texto.startsWith("off ");

  if (!quiereActivar && !quiereDesactivar) {
    Serial.println("Comando desconocido. Escribe: ayuda");
    return;
  }

  String nombre = texto.substring(texto.indexOf(' ') + 1);
  nombre.trim();

  Motor *motor = buscarMotor(nombre);
  if (motor == nullptr) {
    Serial.println("Ese motor no existe. Escribe: ayuda");
  } else if (quiereActivar) {
    activar(*motor);
  } else {
    desactivar(*motor);
  }
}

// ---------- Programa principal ----------

void setup() {
  for (Motor &motor : motores) {
    // Se pone el nivel antes del pinMode para que arranque desactivado
    digitalWrite(motor.pinEnable, DESACTIVAR);
    pinMode(motor.pinEnable, OUTPUT);

    pinMode(motor.pinDir, OUTPUT);
    pinMode(motor.pinPaso, OUTPUT);
    digitalWrite(motor.pinDir, LOW);
    digitalWrite(motor.pinPaso, LOW);
  }

  Serial.begin(115200);
  Serial.setTimeout(200);

  Serial.println("Prueba de motores lista. Todos estan desactivados.");
  mostrarAyuda();
}

void loop() {
  if (Serial.available()) {
    ejecutar(Serial.readStringUntil('\n'));
  }
}
