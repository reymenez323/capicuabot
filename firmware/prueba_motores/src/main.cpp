/*
 * CapicuaBot - Prueba de motores (activar / desactivar y mantener estaticos)
 *
 * Placa: Arduino Mega 2560
 * Monitor serie: 115200 baudios
 *
 * Este codigo NO mueve los motores: nunca envia pulsos de paso. Solo controla
 * la senal ENABLE de cada driver.
 *   - Activado    -> bobinas energizadas, el eje se queda fijo
 *   - Desactivado -> bobinas sin corriente, el eje queda libre
 *
 * OJO: al desactivar, o al reiniciar el Arduino (abrir el monitor serie lo
 * reinicia), hombro y codo pueden caer. Sostener el brazo o dejarlo apoyado.
 */

#include <Arduino.h>

struct Motor {
  const char *nombre;
  byte pinDir;
  byte pinPaso;
  byte pinEnable;
  bool activo;
};

// Pines segun el diagrama electrico
Motor motores[] = {
  // nombre    DIR  PUL/STEP  ENA
  {"CADERA",    7,     8,     23, false},  // TB6600  (DM1)
  {"HOMBRO",    9,    10,     24, false},  // TB6600  (DM2)
  {"CODO",     11,    12,     25, false},  // TB6600  (DM3)
  {"MUNECA",   22,    13,     26, false},  // DRV8825 (DM4)
};
const byte N = sizeof(motores) / sizeof(motores[0]);

// TB6600 en catodo comun (ENA- a GND): ENA+ en HIGH libera el motor.
// DRV8825: EN es activo en bajo. En ambos casos LOW = activado.
// Si algun driver responde al reves, intercambiar estos dos valores.
const byte NIVEL_ACTIVADO    = LOW;
const byte NIVEL_DESACTIVADO = HIGH;

char buffer[32];
byte largo = 0;
unsigned long ultimoCaracter = 0;

void poner(Motor &m, bool activar) {
  digitalWrite(m.pinEnable, activar ? NIVEL_ACTIVADO : NIVEL_DESACTIVADO);
  m.activo = activar;
  Serial.print(F("  "));
  Serial.print(m.nombre);
  Serial.println(activar ? F(": ACTIVADO (fijo)") : F(": desactivado (libre)"));
}

void mostrarEstado() {
  Serial.println(F("Estado:"));
  for (byte i = 0; i < N; i++) {
    Serial.print(F("  "));
    Serial.print(i + 1);
    Serial.print(F(". "));
    Serial.print(motores[i].nombre);
    Serial.println(motores[i].activo ? F("  ACTIVADO") : F("  desactivado"));
  }
}

void mostrarAyuda() {
  Serial.println(F("Comandos:"));
  Serial.println(F("  on           activa todos los motores"));
  Serial.println(F("  off          desactiva todos los motores"));
  Serial.println(F("  on hombro    activa uno (cadera, hombro, codo, muneca o 1-4)"));
  Serial.println(F("  off 3        desactiva uno"));
  Serial.println(F("  estado       muestra que motores estan activados"));
  Serial.println(F("  ayuda        muestra esta lista"));
}

int buscarMotor(const char *texto) {
  if (texto[0] >= '1' && texto[0] < '1' + N && texto[1] == '\0') {
    return texto[0] - '1';
  }
  for (byte i = 0; i < N; i++) {
    if (strcasecmp(texto, motores[i].nombre) == 0) return i;
  }
  return -1;
}

void procesar(char *linea) {
  char *comando = strtok(linea, " \t");
  if (!comando) return;
  char *argumento = strtok(NULL, " \t");
  if (strtok(NULL, " \t")) {
    Serial.println(F("Demasiadas palabras. Escribe 'ayuda'."));
    return;
  }

  bool esOn  = strcasecmp(comando, "on") == 0;
  bool esOff = strcasecmp(comando, "off") == 0;

  if (esOn || esOff) {
    if (!argumento || strcasecmp(argumento, "todos") == 0) {
      for (byte i = 0; i < N; i++) {
        poner(motores[i], esOn);
        if (esOn) delay(150);  // escalonado, para no cargar la fuente de golpe
      }
    } else {
      int i = buscarMotor(argumento);
      if (i < 0) Serial.println(F("Motor desconocido. Usa cadera, hombro, codo, muneca o 1-4."));
      else poner(motores[i], esOn);
    }
  } else if (strcasecmp(comando, "estado") == 0 && !argumento) {
    mostrarEstado();
  } else if (strcasecmp(comando, "ayuda") == 0 && !argumento) {
    mostrarAyuda();
  } else {
    Serial.println(F("Comando desconocido. Escribe 'ayuda'."));
  }
}

void setup() {
  for (byte i = 0; i < N; i++) {
    // Se fija el nivel antes de poner el pin como salida: arranca desactivado
    digitalWrite(motores[i].pinEnable, NIVEL_DESACTIVADO);
    pinMode(motores[i].pinEnable, OUTPUT);
    digitalWrite(motores[i].pinDir, LOW);
    pinMode(motores[i].pinDir, OUTPUT);
    digitalWrite(motores[i].pinPaso, LOW);
    pinMode(motores[i].pinPaso, OUTPUT);
  }

  Serial.begin(115200);
  Serial.println(F("\nCapicuaBot - prueba de motores"));
  Serial.println(F("Todos los motores arrancan DESACTIVADOS."));
  mostrarAyuda();
}

void loop() {
  bool finDeLinea = false;

  while (Serial.available() && !finDeLinea) {
    char c = Serial.read();
    ultimoCaracter = millis();
    if (c == '\n' || c == '\r') finDeLinea = true;
    else if (largo < sizeof(buffer) - 1) buffer[largo++] = c;
  }

  // Tambien funciona con el monitor serie en "Sin ajuste de linea"
  if (largo > 0 && (finDeLinea || millis() - ultimoCaracter > 200)) {
    buffer[largo] = '\0';
    procesar(buffer);
    largo = 0;
  }
}
