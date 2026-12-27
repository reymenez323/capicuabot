#include <Arduino.h>
#include "cinematica.h"
#include "configuracion.h"
#include "motores.h"

String linea;  // lo que se escribio en el monitor

void mostrarPunto(Punto p) {
  Serial.println("x " + String(p.x) + "  y " + String(p.y) + "  z " + String(p.z) + "  giro " + String(p.giro));
}

void mostrarAngulos(Angulos a) {
  Serial.println("cadera " + String(a.cadera) + "  hombro " + String(a.hombro) +
                 "  codo " + String(a.codo) + "  muneca " + String(a.muneca));
}

void mostrarAyuda() {
  Serial.println();
  Serial.println("cero                         buscar los switches");
  Serial.println("ir x y z giro                llevar los dedos a un punto");
  Serial.println("angulos c h k m              mover cadera, hombro, codo y muneca");
  Serial.println("donde                        ver donde esta el brazo");
  Serial.println("abrir, cerrar, agarrar       mover los dedos");
  Serial.println("on, off                      activar o soltar los motores");
  Serial.println("directa c h k m              probar la ecuacion sin mover");
  Serial.println("inversa x y z giro           probar la ecuacion sin mover");
  Serial.println("Para detener un movimiento, escriban cualquier cosa.");
}

bool hayEcuaciones() {
  if (!ECUACIONES_LISTAS) {
    Serial.println("Faltan las ecuaciones en cinematica.cpp");
  }
  return ECUACIONES_LISTAS;
}

bool sePuedeMover() {
  if (!MEDIDAS_LISTAS) {
    Serial.println("Faltan las medidas en configuracion.h");
    return false;
  }
  if (!tieneCero()) {
    Serial.println("Primero hagan cero.");
    return false;
  }
  return true;
}

// Calcula los angulos y los mete en la directa para ver si da el mismo punto
bool calcularAngulos(Punto destino, Angulos &angulos) {
  if (!cinematicaInversa(destino, angulos)) {
    Serial.println("El brazo no llega a ese punto.");
    return false;
  }
  mostrarAngulos(angulos);

  Punto p = cinematicaDirecta(angulos);
  float error = fabs(p.x - destino.x) + fabs(p.y - destino.y) + fabs(p.z - destino.z);
  bool mismoGiro = cos(radians(p.giro - destino.giro)) > 0.999;

  if (error < 1 && mismoGiro) {
    return true;
  }
  Serial.println("La inversa y la directa no coinciden. La directa da:");
  mostrarPunto(p);
  return false;
}

void irAlPunto(Punto destino) {
  if (destino.z < 0) {
    Serial.println("Ese punto esta debajo de la mesa.");
    return;
  }
  Angulos angulos = {0, 0, 0, 0};
  if (calcularAngulos(destino, angulos) && moverBrazo(angulos)) {
    Serial.println("Llego.");
  }
}

void probarInversa(Punto destino) {
  Angulos angulos = {0, 0, 0, 0};
  if (calcularAngulos(destino, angulos)) {
    Serial.println("La inversa y la directa coinciden.");
  }
}

void mostrarDondeEsta() {
  Angulos angulos = dondeEstaElBrazo();
  mostrarAngulos(angulos);
  if (hayEcuaciones()) {
    mostrarPunto(cinematicaDirecta(angulos));
  }
}

// Saca la primera palabra de la linea
String siguientePalabra() {
  linea.trim();
  int fin = linea.indexOf(' ');
  if (fin < 0) {
    fin = linea.length();
  }
  String palabra = linea.substring(0, fin);
  linea.remove(0, fin);
  return palabra;
}

bool leerNumeros(float numeros[4]) {
  for (int i = 0; i < 4; i++) {
    String palabra = siguientePalabra();
    if (!isDigit(palabra[palabra.length() - 1])) {
      Serial.println("Faltan numeros. Ejemplo: ir 150 0 50 0");
      return false;
    }
    numeros[i] = palabra.toFloat();
  }
  return true;
}

void ejecutarComando() {
  String comando = siguientePalabra();
  float n[4];

  if (comando == "cero") {
    hacerCero();
  } else if (comando == "ir") {
    if (leerNumeros(n) && hayEcuaciones() && sePuedeMover()) irAlPunto({n[0], n[1], n[2], n[3]});
  } else if (comando == "angulos") {
    if (leerNumeros(n) && sePuedeMover()) moverBrazo({n[0], n[1], n[2], n[3]});
  } else if (comando == "directa") {
    if (leerNumeros(n) && hayEcuaciones()) mostrarPunto(cinematicaDirecta({n[0], n[1], n[2], n[3]}));
  } else if (comando == "inversa") {
    if (leerNumeros(n) && hayEcuaciones()) probarInversa({n[0], n[1], n[2], n[3]});
  } else if (comando == "donde") {
    if (sePuedeMover()) mostrarDondeEsta();
  } else if (comando == "abrir") {
    abrirDedos();
  } else if (comando == "cerrar") {
    cerrarDedos();
  } else if (comando == "agarrar") {
    agarrarFicha();
  } else if (comando == "on") {
    activarMotores();
  } else if (comando == "off") {
    soltarMotores();
  } else {
    mostrarAyuda();
  }
}

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(200);
  prepararMotores();
  mostrarAyuda();
}

void loop() {
  if (Serial.available()) {
    linea = Serial.readStringUntil('\n');
    linea.toLowerCase();
    linea.replace(',', '.');
    ejecutarComando();
  }
}
