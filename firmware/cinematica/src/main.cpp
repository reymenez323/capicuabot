#include <Arduino.h>
#include <Servo.h>

// El Arduino solo controla el brazo: la computadora le envia por serial
// el punto (x y z) y espera a que responda LISTO o ERROR.
// En milimetros, por ejemplo: 150 0 50
// La muneca es aparte y se mueve con girar, por ejemplo: girar 45

// ----- Medidas del brazo en mm -----
const float alturaHombro = 97.37;   // L1, altura del hombro
const float eslabon1 = 150;         // L2, hombro a codo
const float eslabon2 = 90;          // L3, codo a muneca
const float largoGripper = 145.44;  // muneca a punta de los dedos

// ----- Motores, en orden: cadera, hombro, codo -----
const int pinDir[3] = {7, 9, 11};
const int pinPaso[3] = {8, 10, 12};
const int pinEnable[3] = {23, 24, 25};
const int pinSwitch[3] = {2, 3, 4};
const int reduccion[3] = {4, 20, 5};
const int pasosPorVuelta = 1600;  // del motor: 200 pasos con micropaso de 1/8

const int nivelHaciaSwitch[3] = {HIGH, HIGH, HIGH};  // nivel de DIR para acercarse al switch

// El switch no esta en el cero de las coordenadas. Este es el angulo
// de las ecuaciones que tiene cada eje cuando toca su switch
const float anguloEnSwitch[3] = {90, -94, 96};
const int sentido[3] = {1, 1, -1};       // -1 si el angulo baja al alejarse del switch
const int busqueda[3] = {180, 120, 96};  // grados maximos que gira buscando el switch

// ----- Servos -----
// La muneca va por pulsos, en microsegundos, porque write() no alcanza los 180 grados
const int pulsoMuneca0 = 647;     // la ficha queda en la direccion del brazo
const int pulsoMuneca180 = 2606;  // calculado con la medida de 90 grados, que fue 1627
const int dedosCerrados = 0;
const int dedosAbiertos = 25;
const int dedosAgarre = 8;

const int velocidadLenta = 100;  // pasos por segundo
const int velocidadRapida = 400;

// Ultimo acercamiento al switch, en pasos por segundo
const int velocidadCero[3] = {100, 100, 100};
const int retroceso[3] = {15, 5, 5};  // grados que se aleja despues de soltar el switch

Servo muneca;
Servo dedos;
long posicion[3];    // pasos desde el switch
int giroMuneca = 0;  // grados
bool ceroHecho = false;

// La letra p detiene el movimiento
bool parar() {
  return Serial.peek() == 'p';
}

long gradosAPasos(int i, float grados) {
  return round(grados * pasosPorVuelta * reduccion[i] / 360);
}

void darPaso(int i, bool haciaSwitch) {
  digitalWrite(pinDir[i], haciaSwitch ? nivelHaciaSwitch[i] : !nivelHaciaSwitch[i]);
  delayMicroseconds(10);
  digitalWrite(pinPaso[i], HIGH);
  delayMicroseconds(10);
  digitalWrite(pinPaso[i], LOW);
  posicion[i] += haciaSwitch ? -1 : 1;
}

void esperar(int velocidad) {
  delayMicroseconds(1000000 / velocidad);
}

// Debe seguir presionado durante 20 ms, para no confundirlo con ruido de los motores
bool tocaSwitch(int i) {
  for (int n = 0; n < 20; n++) {
    if (digitalRead(pinSwitch[i]) == HIGH) return false;
    delay(1);
  }
  return true;
}

bool acercar(int i, int grados, int velocidad) {
  for (long n = gradosAPasos(i, grados); n > 0; n--) {
    if (tocaSwitch(i)) return true;
    if (parar()) return false;
    darPaso(i, true);
    esperar(velocidad);
  }
  return false;
}

// Se aleja hasta soltar el switch y luego un poco mas
bool alejar(int i) {
  long maximo = gradosAPasos(i, 60);
  long extra = gradosAPasos(i, retroceso[i]);
  while (extra > 0) {
    if (digitalRead(pinSwitch[i]) == LOW) maximo--;
    else extra--;
    if (maximo == 0 || parar()) return false;
    darPaso(i, false);
    esperar(velocidadRapida);
  }
  return true;
}

// Llega lento al switch y se queda tocandolo. Ahi es el cero del eje
bool tocarLento(int i) {
  if (tocaSwitch(i) && !alejar(i)) return false;
  if (!acercar(i, 70, velocidadCero[i])) return false;
  posicion[i] = 0;
  return true;
}

// Llega al switch, retrocede y vuelve lento hasta tocarlo.
// Si ya empieza sobre el switch, solo retrocede y vuelve lento
bool ceroDe(int i) {
  if (!tocaSwitch(i) && !acercar(i, busqueda[i], velocidadRapida)) return false;
  return alejar(i) && tocarLento(i);
}

// Los motores activados quedan duros aunque no se muevan
void activarMotores() {
  for (int i = 0; i < 3; i++) digitalWrite(pinEnable[i], LOW);
  delay(5);
}

// Sueltos se pueden mover con la mano, por eso se pierde el cero
void soltarMotores() {
  for (int i = 0; i < 3; i++) digitalWrite(pinEnable[i], HIGH);
  ceroHecho = false;
}

void hacerCero() {
  ceroHecho = false;
  activarMotores();

  // Primero hombro y codo, para girar la cadera con el brazo recogido
  ceroHecho = ceroDe(1) && ceroDe(2) && ceroDe(0);
  if (!ceroHecho) {
    Serial.println("ERROR: no se completo el cero");
    return;
  }

  if (!muneca.attached()) {
    muneca.writeMicroseconds(pulsoMuneca0);
    muneca.attach(44, 544, 2650);
  }
  Serial.println("LISTO");
}

bool moverServo(Servo &servo, int destino) {
  int angulo = servo.read();
  while (angulo != destino) {
    if (parar()) return false;
    angulo += (destino > angulo) ? 1 : -1;
    servo.write(angulo);
    delay(15);
  }
  return true;
}

void moverDedos(int destino) {
  if (!dedos.attached()) {
    dedos.write(dedosCerrados);
    dedos.attach(6);
  }
  Serial.println(moverServo(dedos, destino) ? "LISTO" : "ERROR: detenido");
}

// Cinematica inversa. Devuelve false si el brazo no llega
bool calcularAngulos(float x, float y, float z, float q[3]) {
  float r = sqrt(x * x + y * y);
  float h = alturaHombro - (z + largoGripper);

  float cosQ3 = (r * r + h * h - eslabon1 * eslabon1 - eslabon2 * eslabon2) / (2 * eslabon1 * eslabon2);
  if (cosQ3 < -1 || cosQ3 > 1) return false;
  float senQ3 = sqrt(1 - cosQ3 * cosQ3);

  q[0] = degrees(atan2(y, x));
  q[1] = degrees(atan2(h, r) - atan2(eslabon2 * senQ3, eslabon1 + eslabon2 * cosQ3));
  q[2] = degrees(atan2(senQ3, cosQ3));
  return true;
}

// Deja el angulo entre -180 y 180
float normalizar(float grados) {
  grados = fmod(grados, 360);
  if (grados > 180) grados -= 360;
  if (grados < -180) grados += 360;
  return grados;
}

// Los tres motores arrancan y terminan juntos.
// El hombro y el codo no siguen hacia su switch si ya lo estan tocando:
// se detiene todo, o solo ese eje si esta regresando al home
bool moverMotores(long destino[3], bool regresando) {
  long pasos[3];
  long cuenta[3] = {0, 0, 0};
  bool haciaSwitch[3];
  long total = 0;

  for (int i = 0; i < 3; i++) {
    pasos[i] = abs(destino[i] - posicion[i]);
    haciaSwitch[i] = destino[i] < posicion[i];
    total = max(total, pasos[i]);
  }

  for (long n = 0; n < total; n++) {
    if (parar()) return false;
    for (int i = 0; i < 3; i++) {
      cuenta[i] += pasos[i];
      if (cuenta[i] >= total) {
        cuenta[i] -= total;
        if (i != 0 && haciaSwitch[i] && tocaSwitch(i)) {
          bool faltaPoco = posicion[i] - destino[i] <= gradosAPasos(i, 1);
          if (!regresando && !faltaPoco) return false;
          pasos[i] = 0;
          cuenta[i] = 0;
          continue;
        }
        darPaso(i, haciaSwitch[i]);
      }
    }
    // Arranca y frena suave para que el gripper no se balancee
    esperar(min(velocidadLenta + min(n, total - n), velocidadRapida));
  }
  return true;
}

// Gira cadera, hombro y codo hasta los angulos de las ecuaciones
void irAAngulos(float q[3]) {
  if (!ceroHecho) {
    Serial.println("ERROR: falta hacer cero");
    return;
  }
  long destino[3];
  for (int i = 0; i < 3; i++) {
    destino[i] = gradosAPasos(i, (q[i] - anguloEnSwitch[i]) * sentido[i]);
  }
  if (moverMotores(destino, false)) {
    Serial.println("LISTO");
  } else if (parar()) {
    Serial.println("ERROR: detenido");
  } else {
    Serial.println("ERROR: el hombro o el codo ya toca su switch");
  }
}

void irAlPunto(float x, float y, float z) {
  float q[3];

  if (!calcularAngulos(x, y, z, q)) {
    Serial.println("ERROR: el brazo no llega");
    return;
  }
  Serial.println("cadera " + String(q[0]) + ", hombro " + String(q[1]) + ", codo " + String(q[2]));

  // Por el lado mas corto desde el switch
  for (int i = 0; i < 3; i++) {
    q[i] = anguloEnSwitch[i] + normalizar(q[i] - anguloEnSwitch[i]);
  }
  irAAngulos(q);
}

bool moverMuneca(int grados) {
  while (giroMuneca != grados) {
    if (parar()) return false;
    giroMuneca += (grados > giroMuneca) ? 1 : -1;
    muneca.writeMicroseconds(map(giroMuneca, 0, 180, pulsoMuneca0, pulsoMuneca180));
    delay(15);
  }
  return true;
}

// De 0 (en la direccion del brazo) a 180 grados en sentido horario
void girarMuneca(int grados) {
  if (!muneca.attached()) {
    Serial.println("ERROR: falta hacer cero");
    return;
  }
  if (grados < 0 || grados > 180) {
    Serial.println("ERROR: la muneca solo gira de 0 a 180");
    return;
  }
  Serial.println(moverMuneca(grados) ? "LISTO" : "ERROR: detenido");
}

// Regresa rapido hasta cerca de los switches y termina tocandolos lento.
// Asi llega bien aunque algun motor haya perdido pasos
void irAlInicio() {
  if (!ceroHecho) {
    Serial.println("ERROR: falta hacer cero");
    return;
  }
  long destino[3];
  for (int i = 0; i < 3; i++) destino[i] = gradosAPasos(i, retroceso[i]);
  bool llego = moverMotores(destino, true) && tocarLento(1) && tocarLento(2) && tocarLento(0) && moverMuneca(0);
  Serial.println(llego ? "LISTO" : "ERROR: no se completo el regreso");
}

// Angulos actuales segun los pasos dados
void leerAngulos(float q[3]) {
  for (int i = 0; i < 3; i++) {
    float girado = posicion[i] * 360.0 / pasosPorVuelta / reduccion[i];
    q[i] = anguloEnSwitch[i] + sentido[i] * girado;
  }
}

void mostrarAngulos() {
  if (!ceroHecho) {
    Serial.println("ERROR: falta hacer cero");
    return;
  }
  float q[3];
  leerAngulos(q);
  Serial.println(String(q[0]) + " " + String(q[1]) + " " + String(q[2]) + " " + String(giroMuneca));
  Serial.println("LISTO");
}

// Cinematica directa: calcula donde estan los dedos segun los pasos dados
void mostrarPosicion() {
  if (!ceroHecho) {
    Serial.println("ERROR: falta hacer cero");
    return;
  }

  float q[3];
  leerAngulos(q);

  float hombro = radians(q[1]);
  float codo = radians(q[1] + q[2]);
  float r = eslabon1 * cos(hombro) + eslabon2 * cos(codo);

  float x = r * cos(radians(q[0]));
  float y = r * sin(radians(q[0]));
  float z = alturaHombro - eslabon1 * sin(hombro) - eslabon2 * sin(codo) - largoGripper;

  Serial.println(String(x) + " " + String(y) + " " + String(z) + " " + String(giroMuneca));
  Serial.println("LISTO");
}

// Separa los numeros de la linea. Devuelve false si falta o sobra algo
bool leerNumeros(String linea, float n[], int cantidad) {
  char *texto = &linea[0];
  for (int i = 0; i < cantidad; i++) {
    char *fin;
    n[i] = strtod(texto, &fin);
    if (fin == texto || !isfinite(n[i])) return false;
    texto = fin;
  }
  return *texto == '\0';
}

void setup() {
  for (int i = 0; i < 3; i++) {
    digitalWrite(pinEnable[i], HIGH);  // HIGH deja el motor suelto
    pinMode(pinEnable[i], OUTPUT);
    pinMode(pinDir[i], OUTPUT);
    pinMode(pinPaso[i], OUTPUT);
    pinMode(pinSwitch[i], INPUT_PULLUP);
  }
  Serial.begin(115200);
  Serial.println("Comandos: cero, inicio, donde, abrir, cerrar, agarrar, activar, soltar, parar, girar grados, angulos, ejes cadera hombro codo, o un punto: x y z");
}

void loop() {
  if (!Serial.available()) return;

  String linea = Serial.readStringUntil('\n');
  linea.trim();
  float n[3];

  if (linea == "cero") {
    hacerCero();
  } else if (linea == "inicio") {
    irAlInicio();
  } else if (linea == "donde") {
    mostrarPosicion();
  } else if (linea == "angulos") {
    mostrarAngulos();
  } else if (linea == "abrir") {
    moverDedos(dedosAbiertos);
  } else if (linea == "cerrar") {
    moverDedos(dedosCerrados);
  } else if (linea == "agarrar") {
    moverDedos(dedosAgarre);
  } else if (linea == "activar") {
    activarMotores();
    Serial.println("LISTO");
  } else if (linea == "soltar") {
    soltarMotores();
    Serial.println("LISTO");
  } else if (linea.startsWith("girar ") && leerNumeros(linea.substring(6), n, 1)) {
    girarMuneca(round(n[0]));
  } else if (linea.startsWith("ejes ") && leerNumeros(linea.substring(5), n, 3)) {
    irAAngulos(n);
  } else if (leerNumeros(linea, n, 3)) {
    irAlPunto(n[0], n[1], n[2]);
  } else if (linea != "parar") {
    Serial.println("ERROR: se espera x y z, o girar grados");
  }
}
