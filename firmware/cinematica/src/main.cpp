#include <Arduino.h>
#include "cinematica.h"
#include "configuracion.h"
#include "motores.h"

const float ERROR_PERMITIDO = 1;  // milimetros y grados

void mostrar(Punto p) {
  Serial.println("x = " + String(p.x, 1) + ", y = " + String(p.y, 1) +
                 ", z = " + String(p.z, 1) + ", giro = " + String(p.giro, 1));
}

void mostrar(Angulos a) {
  Serial.println("cadera = " + String(a.cadera, 1) + ", hombro = " + String(a.hombro, 1) +
                 ", codo = " + String(a.codo, 1) + ", muneca = " + String(a.muneca, 1));
}

bool ecuacionesListas() {
  if (!ECUACIONES_LISTAS) {
    Serial.println("Faltan las ecuaciones en cinematica.cpp (ECUACIONES_LISTAS en configuracion.h).");
  }
  return ECUACIONES_LISTAS;
}

bool listoParaMover() {
  if (!MEDIDAS_LISTAS) {
    Serial.println("Faltan las medidas en configuracion.h (MEDIDAS_LISTAS).");
    return false;
  }
  if (!tienenCero()) {
    Serial.println("Primero haz cero.");
    return false;
  }
  return true;
}

float diferenciaDeGiro(float a, float b) {
  float diferencia = fmod(fabs(a - b), 360);
  return min(diferencia, 360 - diferencia);
}

// Resuelve la inversa y la comprueba con la directa
bool resolver(Punto destino, Angulos &angulos) {
  angulos = {0, 0, 0, 0};
  if (!cinematicaInversa(destino, angulos)) {
    Serial.println("Punto fuera de alcance.");
    return false;
  }
  mostrar(angulos);

  Punto comprobacion = cinematicaDirecta(angulos);
  bool coincide = fabs(comprobacion.x - destino.x) <= ERROR_PERMITIDO &&
                  fabs(comprobacion.y - destino.y) <= ERROR_PERMITIDO &&
                  fabs(comprobacion.z - destino.z) <= ERROR_PERMITIDO &&
                  diferenciaDeGiro(comprobacion.giro, destino.giro) <= ERROR_PERMITIDO;
  if (!coincide) {
    Serial.println("Punto fuera de alcance o ecuaciones con error. La directa da:");
    mostrar(comprobacion);
  }
  return coincide;
}

void calcular(Punto destino) {
  Angulos angulos;
  if (ecuacionesListas() && resolver(destino, angulos)) {
    Serial.println("La directa y la inversa coinciden.");
  }
}

void irA(Punto destino) {
  Angulos angulos;
  if (!ecuacionesListas() || !listoParaMover()) {
    return;
  }
  if (destino.z < Z_MINIMA) {
    Serial.println("Ese punto esta por debajo de la mesa.");
    return;
  }
  if (resolver(destino, angulos) && moverA(angulos)) {
    Serial.println("Llego.");
  }
}

void irAAngulos(Angulos angulos) {
  if (listoParaMover() && moverA(angulos)) {
    Serial.println("Llego.");
  }
}

void mostrarPosicion() {
  if (!listoParaMover()) {
    return;
  }
  mostrar(angulosActuales());
  if (ecuacionesListas()) {
    mostrar(cinematicaDirecta(angulosActuales()));
  }
}

void mostrarAyuda() {
  Serial.println();
  Serial.println("cero                                    hacer cero de los tres ejes");
  Serial.println("ir <x> <y> <z> <giro>                   mover la punta de los dedos (mm y grados)");
  Serial.println("angulos <cadera> <hombro> <codo> <muneca>   mover por angulos");
  Serial.println("inversa <x> <y> <z> <giro>              calcular sin mover");
  Serial.println("directa <cadera> <hombro> <codo> <muneca>   calcular sin mover");
  Serial.println("donde                                   posicion actual");
  Serial.println("abrir | cerrar | agarrar | on | off | ayuda");
  Serial.println("Cualquier tecla detiene un movimiento.");
}

bool esNumero(String texto) {
  bool tieneDigito = false;
  for (unsigned int i = 0; i < texto.length(); i++) {
    if (isDigit(texto[i])) {
      tieneDigito = true;
    } else if (texto[i] != '.' && !(texto[i] == '-' && i == 0)) {
      return false;
    }
  }
  return tieneDigito;
}

// Lee los cuatro numeros que siguen al comando
bool leerNumeros(String texto, float numeros[4]) {
  for (int i = 0; i < 4; i++) {
    texto.trim();
    int espacio = texto.indexOf(' ');
    String numero = (espacio < 0) ? texto : texto.substring(0, espacio);
    texto = (espacio < 0) ? "" : texto.substring(espacio);
    if (!esNumero(numero)) {
      Serial.println("Se necesitan cuatro numeros. Escribe: ayuda");
      return false;
    }
    numeros[i] = numero.toFloat();
  }
  return true;
}

void ejecutar(String linea) {
  int espacio = linea.indexOf(' ');
  String comando = (espacio < 0) ? linea : linea.substring(0, espacio);
  String resto = (espacio < 0) ? "" : linea.substring(espacio);
  float n[4];

  if (comando == "") {
    return;
  } else if (comando == "cero") {
    hacerCero();
  } else if (comando == "ir") {
    if (leerNumeros(resto, n)) irA({n[0], n[1], n[2], n[3]});
  } else if (comando == "angulos") {
    if (leerNumeros(resto, n)) irAAngulos({n[0], n[1], n[2], n[3]});
  } else if (comando == "inversa") {
    if (leerNumeros(resto, n)) calcular({n[0], n[1], n[2], n[3]});
  } else if (comando == "directa") {
    if (leerNumeros(resto, n) && ecuacionesListas()) mostrar(cinematicaDirecta({n[0], n[1], n[2], n[3]}));
  } else if (comando == "donde") {
    mostrarPosicion();
  } else if (comando == "abrir") {
    abrirDedos();
  } else if (comando == "cerrar") {
    cerrarDedos();
  } else if (comando == "agarrar") {
    agarrarFicha();
  } else if (comando == "on") {
    activarMotores();
  } else if (comando == "off") {
    desactivarMotores();
    Serial.println("Motores sueltos. Hay que volver a hacer cero.");
  } else if (comando == "ayuda") {
    mostrarAyuda();
  } else {
    Serial.println("Comando desconocido. Escribe: ayuda");
  }
}

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(200);
  prepararMotores();
  Serial.println("Cinematica. Los motores estan sueltos.");
  mostrarAyuda();
}

void loop() {
  if (Serial.available()) {
    String linea = Serial.readStringUntil('\n');
    linea.trim();
    linea.toLowerCase();
    ejecutar(linea);
  }
}
