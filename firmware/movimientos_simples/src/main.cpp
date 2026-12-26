#include <Arduino.h>
#include <Servo.h>

struct Motor {
  String nombre;
  int pinDir;
  int pinPaso;
  int pinEnable;
  int micropasos;
  int reduccion;
  bool invertido;
  bool activado;
  long posicion;
};

// nombre, dir, paso, enable, micropasos, reduccion, invertido, activado, posicion
Motor motores[] = {
  {"cadera",  7,  8, 23, 8,  4, false, false, 0},
  {"hombro",  9, 10, 24, 8, 20, false, false, 0},
  {"codo",   11, 12, 25, 8,  5, false, false, 0},
};

const int ACTIVAR = LOW;
const int DESACTIVAR = HIGH;

const int PASOS_POR_VUELTA_MOTOR = 200;
const long LIMITE_PASOS = 10000;
const int VELOCIDAD_MINIMA = 20;
const int VELOCIDAD_MAXIMA = 2000;
const int PASOS_DE_RAMPA = 100;

int velocidad = 400;  // pasos por segundo

const int PIN_MUNECA = 44;
const int MS_POR_GRADO_MUNECA = 15;

Servo muneca;
int anguloMuneca = 90;

Motor *buscarMotor(String nombre) {
  for (Motor &motor : motores) {
    if (motor.nombre == nombre) {
      return &motor;
    }
  }
  return nullptr;
}

void activar(Motor &motor) {
  digitalWrite(motor.pinEnable, ACTIVAR);
  motor.activado = true;
}

void desactivar(Motor &motor) {
  digitalWrite(motor.pinEnable, DESACTIVAR);
  motor.activado = false;
}

long gradosAPasos(Motor &motor, float grados) {
  float pasosPorVuelta = PASOS_POR_VUELTA_MOTOR * motor.micropasos * motor.reduccion;
  return round(grados * pasosPorVuelta / 360.0);
}

float pasosAGrados(Motor &motor, long pasos) {
  float pasosPorVuelta = PASOS_POR_VUELTA_MOTOR * motor.micropasos * motor.reduccion;
  return pasos * 360.0 / pasosPorVuelta;
}

void esperar(long microsegundos) {
  if (microsegundos >= 1000) {
    delay(microsegundos / 1000);
  }
  delayMicroseconds(microsegundos % 1000);
}

// Arranca y frena despacio para que el motor no pierda pasos
long tiempoEntrePasos(long numeroDePaso, long totalDePasos) {
  long tiempoFinal = 1000000L / velocidad;
  long pasosDeRampa = min((long)PASOS_DE_RAMPA, totalDePasos / 2);
  long distanciaAlExtremo = min(numeroDePaso, totalDePasos - 1 - numeroDePaso);

  if (distanciaAlExtremo >= pasosDeRampa) {
    return tiempoFinal;
  }
  long extra = tiempoFinal * 3 * (pasosDeRampa - distanciaAlExtremo) / pasosDeRampa;
  return tiempoFinal + extra;
}

bool seMandoParar() {
  if (!Serial.available()) {
    return false;
  }
  while (Serial.available()) {
    Serial.read();
  }
  return true;
}

void mover(Motor &motor, long pasos) {
  if (pasos == 0) {
    return;
  }
  if (abs(pasos) > LIMITE_PASOS) {
    Serial.println("Movimiento muy largo. El maximo es " + String(LIMITE_PASOS) + " pasos.");
    return;
  }

  bool haciaAdelante = pasos > 0;
  int nivelDir = (haciaAdelante != motor.invertido) ? HIGH : LOW;

  activar(motor);
  delay(1);
  digitalWrite(motor.pinDir, nivelDir);
  delay(1);
  Serial.println("DIR (pin " + String(motor.pinDir) + ") = " + (nivelDir == HIGH ? "HIGH" : "LOW"));

  long total = abs(pasos);
  long hechos = 0;

  for (long i = 0; i < total; i++) {
    if (seMandoParar()) {
      Serial.println("Parado.");
      break;
    }
    digitalWrite(motor.pinPaso, HIGH);
    delayMicroseconds(10);
    digitalWrite(motor.pinPaso, LOW);
    esperar(tiempoEntrePasos(i, total) - 10);
    hechos++;
  }

  motor.posicion += haciaAdelante ? hechos : -hechos;
  Serial.println(motor.nombre + ": " + String(hechos) + " pasos. Posicion: " +
                 String(motor.posicion) + " pasos (" +
                 String(pasosAGrados(motor, motor.posicion), 1) + " grados)");
}

void activarMuneca() {
  muneca.write(anguloMuneca);
  muneca.attach(PIN_MUNECA);
}

void desactivarMuneca() {
  muneca.detach();
}

void moverMuneca(int destino) {
  if (destino < 0 || destino > 180) {
    Serial.println("La muneca va de 0 a 180 grados.");
    return;
  }
  activarMuneca();

  while (anguloMuneca != destino) {
    if (seMandoParar()) {
      Serial.println("Parado.");
      break;
    }
    anguloMuneca += (destino > anguloMuneca) ? 1 : -1;
    muneca.write(anguloMuneca);
    delay(MS_POR_GRADO_MUNECA);
  }
  Serial.println("muneca: " + String(anguloMuneca) + " grados");
}

void mostrarAyuda() {
  Serial.println("mover <motor> <pasos>    ejemplo: mover hombro 200  (negativo = otro sentido)");
  Serial.println("grados <motor> <grados>  ejemplo: grados codo -15");
  Serial.println("muneca <0-180>           ejemplo: muneca 90");
  Serial.println("velocidad <pasos/s>      ejemplo: velocidad 300");
  Serial.println("on / off [motor]         activa o desactiva los motores");
  Serial.println("cero <motor>             marca la posicion actual como cero");
  Serial.println("estado                   muestra velocidad y posiciones");
  Serial.println("Para detener un movimiento, manda cualquier caracter.");
  Serial.println("Motores: cadera, hombro, codo, muneca");
}

void mostrarEstado() {
  Serial.println("Velocidad: " + String(velocidad) + " pasos/s");
  for (Motor &motor : motores) {
    Serial.println(motor.nombre + (motor.activado ? ": activado" : ": desactivado") +
                   ", posicion " + String(motor.posicion) + " pasos (" +
                   String(pasosAGrados(motor, motor.posicion), 1) + " grados)");
  }
  Serial.println(String("muneca") + (muneca.attached() ? ": activado" : ": desactivado") +
                 ", " + String(anguloMuneca) + " grados");
}

void encenderOApagar(String nombre, bool encender) {
  if (nombre == "") {
    for (Motor &motor : motores) {
      encender ? activar(motor) : desactivar(motor);
    }
    encender ? activarMuneca() : desactivarMuneca();
    Serial.println(encender ? "Todos activados." : "Todos desactivados.");
    return;
  }
  if (nombre == "muneca") {
    encender ? activarMuneca() : desactivarMuneca();
    Serial.println(nombre + (encender ? ": activado" : ": desactivado"));
    return;
  }
  Motor *motor = buscarMotor(nombre);
  if (motor == nullptr) {
    Serial.println("Ese motor no existe.");
    return;
  }
  encender ? activar(*motor) : desactivar(*motor);
  Serial.println(nombre + (encender ? ": activado" : ": desactivado"));
}

void ejecutar(String linea) {
  linea.trim();
  linea.toLowerCase();
  if (linea == "") {
    return;
  }

  int espacio1 = linea.indexOf(' ');
  String comando = (espacio1 < 0) ? linea : linea.substring(0, espacio1);
  String resto = (espacio1 < 0) ? "" : linea.substring(espacio1 + 1);
  resto.trim();

  int espacio2 = resto.indexOf(' ');
  String primero = (espacio2 < 0) ? resto : resto.substring(0, espacio2);
  String segundo = (espacio2 < 0) ? "" : resto.substring(espacio2 + 1);
  segundo.trim();

  if (comando == "estado") {
    mostrarEstado();
  } else if (comando == "ayuda") {
    mostrarAyuda();
  } else if (comando == "on" || comando == "off") {
    encenderOApagar(primero, comando == "on");
  } else if (comando == "muneca") {
    if (primero == "") {
      Serial.println("Falta el angulo. Ejemplo: muneca 90");
    } else {
      moverMuneca(primero.toInt());
    }
  } else if (comando == "velocidad") {
    int nueva = primero.toInt();
    if (nueva < VELOCIDAD_MINIMA || nueva > VELOCIDAD_MAXIMA) {
      Serial.println("La velocidad va de " + String(VELOCIDAD_MINIMA) + " a " +
                     String(VELOCIDAD_MAXIMA) + " pasos/s.");
    } else {
      velocidad = nueva;
      Serial.println("Velocidad: " + String(velocidad) + " pasos/s");
    }
  } else if (comando == "mover" || comando == "grados" || comando == "cero") {
    Motor *motor = buscarMotor(primero);
    if (motor == nullptr) {
      Serial.println("Ese motor no existe.");
    } else if (comando == "cero") {
      motor->posicion = 0;
      Serial.println(motor->nombre + ": posicion en cero.");
    } else if (segundo == "") {
      Serial.println("Falta la cantidad. Escribe: ayuda");
    } else if (comando == "mover") {
      mover(*motor, segundo.toInt());
    } else {
      mover(*motor, gradosAPasos(*motor, segundo.toFloat()));
    }
  } else {
    Serial.println("Comando desconocido. Escribe: ayuda");
  }
}

void setup() {
  for (Motor &motor : motores) {
    digitalWrite(motor.pinEnable, DESACTIVAR);
    pinMode(motor.pinEnable, OUTPUT);

    pinMode(motor.pinDir, OUTPUT);
    pinMode(motor.pinPaso, OUTPUT);
    digitalWrite(motor.pinDir, LOW);
    digitalWrite(motor.pinPaso, LOW);
  }

  Serial.begin(115200);
  Serial.setTimeout(200);

  Serial.println("Movimientos simples listos. Todos los motores estan desactivados.");
  mostrarAyuda();
}

void loop() {
  if (Serial.available()) {
    ejecutar(Serial.readStringUntil('\n'));
  }
}
