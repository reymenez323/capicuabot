#include <Arduino.h>
#include <Servo.h>

// El Arduino solo controla el brazo: la computadora le envia por serial
// el punto (x y z giro) y espera a que responda LISTO o ERROR.
// En milimetros y grados, por ejemplo: 150 0 50 0

// ----- Medidas del brazo en mm -----
const float L1 = 97.37;       // altura del hombro
const float L2 = 150;         // hombro a codo
const float L3 = 90;          // codo a muneca
const float GRIPPER = 145.44; // muneca a punta de los dedos

// ----- Motores, en orden: cadera, hombro, codo -----
const int DIR[3] = {7, 9, 11};
const int PASO[3] = {8, 10, 12};
const int ENABLE[3] = {23, 24, 25};
const int SWITCH[3] = {2, 3, 4};
const int REDUCCION[3] = {4, 20, 5};
const int PASOS_POR_VUELTA = 1600;  // del motor: 200 pasos con micropaso de 1/8

const int HACIA_SWITCH[3] = {LOW, HIGH, HIGH};  // nivel de DIR para acercarse al switch

// El switch no esta en el cero de las coordenadas. Este es el angulo
// de las ecuaciones que tiene cada eje cuando toca su switch
const float ANGULO_EN_SWITCH[3] = {0, -94, 96};
const int SENTIDO[3] = {1, 1, -1};               // -1 si el angulo baja al alejarse del switch
const int RECORRIDO[3] = {90, 120, 96};          // grados que puede girar desde el switch
const float ANGULO_MUNECA_0 = 0;                 // la ficha queda en la direccion del brazo
const int SENTIDO_MUNECA = -1;                   // gira en sentido horario

// ----- Servos -----
const int MUNECA_0 = 10;
const int MUNECA_90 = 105;
const int DEDOS_CERRADOS = 0;
const int DEDOS_ABIERTOS = 25;
const int DEDOS_AGARRE = 8;

const int LENTO = 100;  // pasos por segundo
const int RAPIDO = 400;

Servo muneca;
Servo dedos;
long posicion[3];  // pasos desde el switch
bool ceroHecho = false;

// La letra p detiene el movimiento
bool parar() {
  return Serial.peek() == 'p';
}

long gradosAPasos(int i, float grados) {
  return round(grados * PASOS_POR_VUELTA * REDUCCION[i] / 360);
}

void darPaso(int i, bool haciaSwitch) {
  digitalWrite(DIR[i], haciaSwitch ? HACIA_SWITCH[i] : !HACIA_SWITCH[i]);
  delayMicroseconds(10);
  digitalWrite(PASO[i], HIGH);
  delayMicroseconds(10);
  digitalWrite(PASO[i], LOW);
  posicion[i] += haciaSwitch ? -1 : 1;
}

void esperar(int velocidad) {
  delayMicroseconds(1000000 / velocidad);
}

// Se lee varias veces por el ruido de los motores
bool tocaSwitch(int i) {
  for (int n = 0; n < 5; n++) {
    if (digitalRead(SWITCH[i]) == HIGH) return false;
    delayMicroseconds(100);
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

// Se aleja hasta soltar el switch y luego 5 grados mas
bool alejar(int i) {
  long maximo = gradosAPasos(i, 60);
  long extra = gradosAPasos(i, 5);
  while (extra > 0) {
    if (tocaSwitch(i)) maximo--;
    else extra--;
    if (maximo == 0 || parar()) return false;
    darPaso(i, false);
    esperar(RAPIDO);
  }
  return true;
}

// Toca el switch rapido, se aleja y lo toca otra vez lento
bool ceroDe(int i) {
  if (tocaSwitch(i) && !alejar(i)) return false;
  if (!acercar(i, RECORRIDO[i], RAPIDO)) return false;
  if (!alejar(i)) return false;
  if (!acercar(i, 70, LENTO)) return false;
  posicion[i] = 0;
  return true;
}

void hacerCero() {
  ceroHecho = false;
  for (int i = 0; i < 3; i++) digitalWrite(ENABLE[i], LOW);
  delay(5);

  // Primero hombro y codo, para girar la cadera con el brazo recogido
  ceroHecho = ceroDe(1) && ceroDe(2) && ceroDe(0);
  if (!ceroHecho) {
    Serial.println("ERROR: no se completo el cero");
    return;
  }

  if (!muneca.attached()) {
    muneca.write(MUNECA_0);
    muneca.attach(44);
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
    dedos.write(DEDOS_CERRADOS);
    dedos.attach(6);
  }
  Serial.println(moverServo(dedos, destino) ? "LISTO" : "ERROR: detenido");
}

// Cinematica inversa. Devuelve false si el brazo no llega
bool calcularAngulos(float x, float y, float z, float q[3]) {
  float r = sqrt(x * x + y * y);
  float h = L1 - (z + GRIPPER);

  float cosQ3 = (r * r + h * h - L2 * L2 - L3 * L3) / (2 * L2 * L3);
  if (cosQ3 < -1 || cosQ3 > 1) return false;
  float senQ3 = sqrt(1 - cosQ3 * cosQ3);

  q[0] = degrees(atan2(y, x));
  q[1] = degrees(atan2(h, r) - atan2(L3 * senQ3, L2 + L3 * cosQ3));
  q[2] = degrees(atan2(senQ3, cosQ3));
  return true;
}

// Deja el angulo entre 0 y 360
float normalizar(float grados) {
  grados = fmod(grados, 360);
  if (grados < 0) grados += 360;
  if (grados > 359.5) grados = 0;
  return grados;
}

// Los tres motores arrancan y terminan juntos
bool moverMotores(long destino[3]) {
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
        darPaso(i, haciaSwitch[i]);
      }
    }
    // Arranca y frena suave para que el gripper no se balancee
    esperar(min(LENTO + min(n, total - n), RAPIDO));
  }
  return true;
}

void irAlPunto(float x, float y, float z, float giro) {
  float q[3];
  long destino[3];

  if (z < 0 || !calcularAngulos(x, y, z, q)) {
    Serial.println("ERROR: el brazo no llega");
    return;
  }
  Serial.println("cadera " + String(q[0]) + ", hombro " + String(q[1]) + ", codo " + String(q[2]));

  if (!ceroHecho) {
    Serial.println("ERROR: falta hacer cero");
    return;
  }

  for (int i = 0; i < 3; i++) {
    float grados = normalizar((q[i] - ANGULO_EN_SWITCH[i]) * SENTIDO[i]);
    if (grados > RECORRIDO[i] + 0.5) {
      Serial.println("ERROR: fuera del recorrido");
      return;
    }
    destino[i] = gradosAPasos(i, grados);
  }

  // La muneca compensa lo que gira la cadera
  float gradosMuneca = normalizar((giro - q[0] - ANGULO_MUNECA_0) * SENTIDO_MUNECA);
  if (gradosMuneca > 90.5) {
    Serial.println("ERROR: la muneca no llega a ese giro");
    return;
  }

  int destinoMuneca = round(MUNECA_0 + gradosMuneca * (MUNECA_90 - MUNECA_0) / 90);
  bool llego = moverServo(muneca, destinoMuneca) && moverMotores(destino);
  Serial.println(llego ? "LISTO" : "ERROR: detenido");
}

// Regresa al cero del robot sin volver a buscar los switches
void irAlInicio() {
  if (!ceroHecho) {
    Serial.println("ERROR: falta hacer cero");
    return;
  }
  long destino[3] = {0, 0, 0};
  bool llego = moverMotores(destino) && moverServo(muneca, MUNECA_0);
  Serial.println(llego ? "LISTO" : "ERROR: detenido");
}

// Cinematica directa: calcula donde estan los dedos segun los pasos dados
void mostrarPosicion() {
  if (!ceroHecho) {
    Serial.println("ERROR: falta hacer cero");
    return;
  }

  float q[3];
  for (int i = 0; i < 3; i++) {
    float girado = posicion[i] * 360.0 / PASOS_POR_VUELTA / REDUCCION[i];
    q[i] = ANGULO_EN_SWITCH[i] + SENTIDO[i] * girado;
  }
  float giradoMuneca = (muneca.read() - MUNECA_0) * 90.0 / (MUNECA_90 - MUNECA_0);
  float q4 = ANGULO_MUNECA_0 + SENTIDO_MUNECA * giradoMuneca;

  float hombro = radians(q[1]);
  float codo = radians(q[1] + q[2]);
  float r = L2 * cos(hombro) + L3 * cos(codo);

  float x = r * cos(radians(q[0]));
  float y = r * sin(radians(q[0]));
  float z = L1 - L2 * sin(hombro) - L3 * sin(codo) - GRIPPER;
  float giro = q[0] + q4;

  Serial.println(String(x, 1) + " " + String(y, 1) + " " + String(z, 1) + " " + String(giro, 1));
  Serial.println("LISTO");
}

// Separa los cuatro numeros y va al punto
void leerPunto(String linea) {
  float n[4];
  char *texto = &linea[0];
  for (int i = 0; i < 4; i++) {
    char *fin;
    n[i] = strtod(texto, &fin);
    if (fin == texto || !isfinite(n[i])) {
      Serial.println("ERROR: se espera x y z giro");
      return;
    }
    texto = fin;
  }
  irAlPunto(n[0], n[1], n[2], n[3]);
}

void setup() {
  for (int i = 0; i < 3; i++) {
    digitalWrite(ENABLE[i], HIGH);  // HIGH deja el motor suelto
    pinMode(ENABLE[i], OUTPUT);
    pinMode(DIR[i], OUTPUT);
    pinMode(PASO[i], OUTPUT);
    pinMode(SWITCH[i], INPUT_PULLUP);
  }
  Serial.begin(115200);
  Serial.println("Comandos: cero, inicio, donde, abrir, cerrar, agarrar, soltar, parar, o un punto: x y z giro");
}

void loop() {
  if (!Serial.available()) return;

  String linea = Serial.readStringUntil('\n');
  linea.trim();

  if (linea == "cero") {
    hacerCero();
  } else if (linea == "inicio") {
    irAlInicio();
  } else if (linea == "donde") {
    mostrarPosicion();
  } else if (linea == "abrir") {
    moverDedos(DEDOS_ABIERTOS);
  } else if (linea == "cerrar") {
    moverDedos(DEDOS_CERRADOS);
  } else if (linea == "agarrar") {
    moverDedos(DEDOS_AGARRE);
  } else if (linea == "soltar") {
    for (int i = 0; i < 3; i++) digitalWrite(ENABLE[i], HIGH);
    ceroHecho = false;
    Serial.println("LISTO");
  } else if (linea == "parar") {
    Serial.println("LISTO");
  } else {
    leerPunto(linea);
  }
}
