#include <Arduino.h>
#include <EEPROM.h>
#include <Servo.h>

struct Eje {
  String nombre;
  int pinDir;
  int pinPaso;
  int pinEnable;
  int pinSwitch;
  int reduccion;
  int velocidadRapida;  // pasos por segundo
  int velocidadLenta;
  int recorridoMaximo;  // grados
  bool tieneCero;
  long posicion;        // pasos desde el cero, alejandose del switch
};

Eje ejes[] = {
  // nombre  dir paso ena sw red rapida lenta recorrido
  {"cadera",  7,  8, 23, 2,  4, 400, 100, 200, false, 0},
  {"hombro",  9, 10, 24, 3, 20, 400, 100, 120, false, 0},
  {"codo",   11, 12, 25, 4,  5, 400, 100, 150, false, 0},
};
const int CANTIDAD_EJES = 3;

// Primero hombro y codo, para que la base gire con el brazo recogido
const int ORDEN_CERO[CANTIDAD_EJES] = {1, 2, 0};

const int MICROPASOS = 8;
const int GRADOS_RETROCESO = 5;
const int GRADOS_PARA_SOLTAR = 60;
const int GRADOS_PRUEBA = 5;

const int ACTIVAR = LOW;
const int DESACTIVAR = HIGH;

const int PIN_DEDOS = 6;
const int PIN_MUNECA = 44;
const int MS_POR_GRADO_SERVO = 15;

struct ServoRobot {
  Servo servo;
  int pin;
  int angulo;
  bool pasoPorCeroFisico;
};

ServoRobot muneca = {Servo(), PIN_MUNECA, 0, false};
ServoRobot dedos = {Servo(), PIN_DEDOS, 0, false};

// Esto se guarda en la EEPROM y no se pierde al apagar
struct Calibracion {
  int version;
  bool invertido[CANTIDAD_EJES];
  bool verificado[CANTIDAD_EJES];
  int muneca0;
  int muneca90;
};

// Angulos del servo. La apertura se cuenta desde cerrado
struct CalibracionDedos {
  int version;
  int cerrado;
  int abierto;
  int agarre;
};

const int VERSION_CALIBRACION = 1201;
const int SIN_CALIBRAR = -1;
Calibracion calibracion;

const int DIRECCION_DEDOS = 100;
const int VERSION_DEDOS = 1301;

// Respaldo: se usa si la EEPROM esta vacia o se borra
const int RESPALDO_MUNECA_0 = 10;
const int RESPALDO_MUNECA_90 = 105;
const int RESPALDO_CERRADO = 0;
const int RESPALDO_ABIERTO = 25;
const int RESPALDO_AGARRE = 8;
CalibracionDedos calDedos;

void guardarCalibracion() {
  EEPROM.put(0, calibracion);
}

void guardarCalibracionDedos() {
  EEPROM.put(DIRECCION_DEDOS, calDedos);
}

void usarRespaldoDedos() {
  calDedos = {VERSION_DEDOS, RESPALDO_CERRADO, RESPALDO_ABIERTO, RESPALDO_AGARRE};
  guardarCalibracionDedos();
}

void calibracionDeFabrica() {
  calibracion.version = VERSION_CALIBRACION;
  for (int i = 0; i < CANTIDAD_EJES; i++) {
    calibracion.invertido[i] = false;
    calibracion.verificado[i] = false;
  }
  calibracion.muneca0 = RESPALDO_MUNECA_0;
  calibracion.muneca90 = RESPALDO_MUNECA_90;
  guardarCalibracion();
}

void cargarCalibracion() {
  EEPROM.get(0, calibracion);
  if (calibracion.version != VERSION_CALIBRACION) {
    calibracionDeFabrica();
  }
  EEPROM.get(DIRECCION_DEDOS, calDedos);
  if (calDedos.version != VERSION_DEDOS) {
    usarRespaldoDedos();
  }
}

int buscarEje(String nombre) {
  for (int i = 0; i < CANTIDAD_EJES; i++) {
    if (ejes[i].nombre == nombre) {
      return i;
    }
  }
  return -1;
}

String leerLinea() {
  while (!Serial.available()) {
  }
  String linea = Serial.readStringUntil('\n');
  linea.trim();
  linea.toLowerCase();
  return linea;
}

bool seMandoParar() {
  if (!Serial.available()) {
    return false;
  }
  delay(20);
  while (Serial.available()) {
    Serial.read();
  }
  return true;
}

long gradosAPasos(int i, float grados) {
  return round(grados * 200.0 * MICROPASOS * ejes[i].reduccion / 360.0);
}

float pasosAGrados(int i, long pasos) {
  return pasos * 360.0 / (200.0 * MICROPASOS * ejes[i].reduccion);
}

void activarMotores() {
  for (Eje &eje : ejes) {
    digitalWrite(eje.pinEnable, ACTIVAR);
  }
  delay(5);
}

void desactivarMotores() {
  for (Eje &eje : ejes) {
    digitalWrite(eje.pinEnable, DESACTIVAR);
    eje.tieneCero = false;
  }
}

// Se lee varias veces para ignorar el ruido de los motores
bool switchPresionado(int i) {
  for (int lectura = 0; lectura < 5; lectura++) {
    if (digitalRead(ejes[i].pinSwitch) == HIGH) {
      return false;
    }
    delayMicroseconds(100);
  }
  return true;
}

enum Resultado { TERMINO, TOCO_SWITCH, PARADO };

Resultado girar(int i, bool haciaSwitch, long pasos, int velocidad) {
  Eje &eje = ejes[i];
  digitalWrite(eje.pinDir, (haciaSwitch != calibracion.invertido[i]) ? HIGH : LOW);
  delay(1);

  for (long n = 0; n < pasos; n++) {
    if (seMandoParar()) {
      Serial.println("Parado.");
      return PARADO;
    }
    if (haciaSwitch && switchPresionado(i)) {
      return TOCO_SWITCH;
    }
    digitalWrite(eje.pinPaso, HIGH);
    delayMicroseconds(10);
    digitalWrite(eje.pinPaso, LOW);
    delayMicroseconds(1000000L / velocidad);
    eje.posicion += haciaSwitch ? -1 : 1;
  }
  return TERMINO;
}

bool alejarseDelSwitch(int i, int velocidad) {
  int grados = 0;
  while (switchPresionado(i)) {
    if (grados == GRADOS_PARA_SOLTAR) {
      Serial.println("  ERROR: se movio " + String(grados) + " grados y el switch sigue presionado.");
      Serial.println("  Revisa el switch (comando: switches) y el sentido (comando: probar " + ejes[i].nombre + ")");
      return false;
    }
    if (girar(i, false, gradosAPasos(i, 1), velocidad) == PARADO) {
      return false;
    }
    grados++;
  }
  return girar(i, false, gradosAPasos(i, GRADOS_RETROCESO), velocidad) == TERMINO;
}

bool buscarSwitch(int i, float gradosMaximos, int velocidad) {
  Resultado resultado = girar(i, true, gradosAPasos(i, gradosMaximos), velocidad);
  if (resultado == TERMINO) {
    Serial.println("  ERROR: no toco el switch en " + String(gradosMaximos, 0) + " grados.");
  }
  return resultado == TOCO_SWITCH;
}

bool hacerCero(int i) {
  Eje &eje = ejes[i];
  bool teniaCero = eje.tieneCero;
  eje.tieneCero = false;

  Serial.println("Cero de " + eje.nombre);
  activarMotores();

  if (switchPresionado(i)) {
    Serial.println("  Empieza presionado, alejandose del switch");
    if (!alejarseDelSwitch(i, eje.velocidadRapida)) {
      return false;
    }
  }

  Serial.println("  1. Busqueda rapida");
  if (!buscarSwitch(i, eje.recorridoMaximo, eje.velocidadRapida)) {
    return false;
  }
  long primerToque = eje.posicion;

  if (!alejarseDelSwitch(i, eje.velocidadRapida)) {
    return false;
  }

  float retroceso = pasosAGrados(i, eje.posicion - primerToque);

  Serial.println("  2. Busqueda lenta");
  if (!buscarSwitch(i, retroceso + GRADOS_RETROCESO, eje.velocidadLenta)) {
    return false;
  }

  long diferencia = eje.posicion - primerToque;
  Serial.println("  Entre los dos toques: " + String(diferencia) + " pasos (" +
                 String(pasosAGrados(i, diferencia), 2) + " grados)");
  if (teniaCero) {
    Serial.println("  Contra el cero anterior: " + String(eje.posicion) + " pasos (" +
                   String(pasosAGrados(i, eje.posicion), 2) + " grados)");
  }

  eje.posicion = 0;
  eje.tieneCero = true;
  Serial.println("  Listo, " + eje.nombre + " queda fijo.");
  return true;
}

void hacerCeroTodos() {
  for (int i = 0; i < CANTIDAD_EJES; i++) {
    if (!calibracion.verificado[i]) {
      Serial.println("Falta verificar el sentido. Escribe: probar " + ejes[i].nombre);
      return;
    }
  }
  for (int i : ORDEN_CERO) {
    if (!hacerCero(i)) {
      Serial.println("Cero cancelado. Los motores siguen activados.");
      return;
    }
  }
  Serial.println("Los tres ejes tienen cero.");
}

bool probarSwitch(int i) {
  if (switchPresionado(i)) {
    Serial.println("El switch de " + ejes[i].nombre + " ya aparece presionado. Aleja el eje o revisa el cable.");
    return false;
  }
  Serial.println("Presiona con la mano el switch de " + ejes[i].nombre + " (cualquier tecla cancela)");

  int otroAvisado = -1;
  while (!switchPresionado(i)) {
    if (seMandoParar()) {
      Serial.println("Cancelado.");
      return false;
    }
    for (int otro = 0; otro < CANTIDAD_EJES; otro++) {
      if (otro != i && otro != otroAvisado && switchPresionado(otro)) {
        Serial.println("Ese esta conectado como switch de " + ejes[otro].nombre + ".");
        otroAvisado = otro;
      }
    }
  }
  Serial.println("Switch bien. Sueltalo y quita la mano.");
  while (switchPresionado(i)) {
  }
  delay(2000);
  return true;
}

void probarEje(int i) {
  calibracion.verificado[i] = false;
  ejes[i].tieneCero = false;
  guardarCalibracion();

  if (!probarSwitch(i)) {
    return;
  }
  activarMotores();

  while (true) {
    long pasos = gradosAPasos(i, GRADOS_PRUEBA);

    Serial.println("1. Hacia el switch, " + String(GRADOS_PRUEBA) + " grados");
    Resultado resultado = girar(i, true, pasos, ejes[i].velocidadRapida);
    if (resultado == PARADO) {
      return;
    }
    if (resultado == TOCO_SWITCH) {
      Serial.println("Toco su switch.");
    }
    delay(1000);

    Serial.println("2. De regreso, " + String(GRADOS_PRUEBA) + " grados");
    if (girar(i, false, pasos, ejes[i].velocidadRapida) == PARADO) {
      return;
    }

    Serial.println("El movimiento 1 se acerco al switch y el 2 se alejo? (s / n / igual / salir)");
    Serial.println("n = fue al reves, igual = los dos giraron hacia el mismo lado");
    String respuesta = leerLinea();
    if (respuesta == "s") {
      break;
    }
    if (respuesta == "igual") {
      Serial.println("El motor no obedece DIR. Revisa el cable del pin " + String(ejes[i].pinDir) +
                     " a DIR+, DIR- a GND y las bobinas del motor.");
      return;
    }
    if (respuesta != "n") {
      Serial.println("Prueba cancelada.");
      return;
    }
    calibracion.invertido[i] = !calibracion.invertido[i];
    Serial.println("Sentido invertido. Se prueba otra vez.");
  }

  calibracion.verificado[i] = true;
  guardarCalibracion();
  Serial.println("Sentido de " + ejes[i].nombre + " guardado.");
}

void verSwitches() {
  Serial.println("Presiona los switches. Cualquier tecla para salir.");
  bool anterior[CANTIDAD_EJES] = {false, false, false};
  while (!seMandoParar()) {
    for (int i = 0; i < CANTIDAD_EJES; i++) {
      bool ahora = switchPresionado(i);
      if (ahora != anterior[i]) {
        Serial.println(ejes[i].nombre + (ahora ? ": presionado" : ": suelto"));
        anterior[i] = ahora;
      }
    }
    delay(20);
  }
}

void moverEje(int i, float grados) {
  Eje &eje = ejes[i];
  if (!eje.tieneCero) {
    Serial.println("Primero haz el cero de " + eje.nombre + ".");
    return;
  }
  long destino = eje.posicion + gradosAPasos(i, grados);
  if (destino < 0 || destino > gradosAPasos(i, eje.recorridoMaximo)) {
    Serial.println("Fuera de rango. Va de 0 a " + String(eje.recorridoMaximo) + " grados.");
    return;
  }
  girar(i, grados < 0, labs(destino - eje.posicion), eje.velocidadRapida);
  Serial.println(eje.nombre + ": " + String(pasosAGrados(i, eje.posicion), 1) + " grados");
}

void moverServo(ServoRobot &s, int destino) {
  if (destino < 0 || destino > 180) {
    Serial.println("El servo va de 0 a 180.");
    return;
  }
  s.servo.write(s.angulo);
  if (!s.servo.attached()) {
    s.servo.attach(s.pin);
  }
  while (s.angulo != destino) {
    if (seMandoParar()) {
      Serial.println("Parado.");
      break;
    }
    s.angulo += (destino > s.angulo) ? 1 : -1;
    s.servo.write(s.angulo);
    delay(MS_POR_GRADO_SERVO);
  }
  Serial.println("Servo en " + String(s.angulo));
}

void irAlCeroFisico(ServoRobot &s) {
  if (!s.servo.attached()) {
    s.angulo = 0;
  }
  moverServo(s, 0);
  if (s.angulo != 0) {
    return;
  }
  delay(1000);
  s.pasoPorCeroFisico = true;
  Serial.println("Este es el 0 fisico del servo.");
}

bool puedeCalibrarse(ServoRobot &s, String nombre) {
  if (!s.pasoPorCeroFisico) {
    Serial.println("Primero mandalo al 0 fisico. Escribe: fisico " + nombre);
  }
  return s.pasoPorCeroFisico;
}

// "40" va a ese angulo, "+5" o "-5" se mueve desde donde esta
void ajustarServo(ServoRobot &s, String valor) {
  bool relativo = valor.startsWith("+") || valor.startsWith("-");
  int numero = valor.toInt();
  moverServo(s, relativo ? s.angulo + numero : numero);
}

void guardarMuneca(String posicion) {
  if (!puedeCalibrarse(muneca, "muneca")) {
    return;
  }
  if (posicion == "0") {
    calibracion.muneca0 = muneca.angulo;
    calibracion.muneca90 = muneca.angulo + (muneca.angulo <= 90 ? 90 : -90);
  } else if (posicion == "90") {
    int separacion = abs(muneca.angulo - calibracion.muneca0);
    if (separacion < 75 || separacion > 105) {
      Serial.println("No se guardo: hay " + String(separacion) + " grados hasta la posicion 0 y deben ser cerca de 90.");
      return;
    }
    calibracion.muneca90 = muneca.angulo;
  } else {
    Serial.println("Usa: guardar muneca 0, o guardar muneca 90");
    return;
  }
  guardarCalibracion();
  Serial.println("Muneca guardada: 0 = " + String(calibracion.muneca0) +
                 ", 90 = " + String(calibracion.muneca90));
}

int aperturaDe(int anguloServo) {
  return abs(anguloServo - calDedos.cerrado);
}

void guardarCerrado() {
  if (!puedeCalibrarse(dedos, "dedos")) {
    return;
  }
  calDedos.cerrado = dedos.angulo;
  calDedos.abierto = SIN_CALIBRAR;
  calDedos.agarre = SIN_CALIBRAR;
  guardarCalibracionDedos();
  Serial.println("Cerrado guardado: apertura 0 = servo en " + String(calDedos.cerrado));
  Serial.println("Ahora abre los dedos y escribe: guardar abierto");
}

void guardarAbierto() {
  if (!puedeCalibrarse(dedos, "dedos")) {
    return;
  }
  if (calDedos.cerrado == SIN_CALIBRAR) {
    Serial.println("Primero cierra los dedos y escribe: guardar cerrado");
    return;
  }
  if (dedos.angulo == calDedos.cerrado) {
    Serial.println("Los dedos estan cerrados. Abrelos primero.");
    return;
  }
  calDedos.abierto = dedos.angulo;
  calDedos.agarre = SIN_CALIBRAR;
  guardarCalibracionDedos();
  Serial.println("Apertura maxima guardada: " + String(aperturaDe(calDedos.abierto)) + " grados");
  Serial.println("Ahora cierra sobre una ficha y escribe: guardar agarre");
}

bool dedosCalibrados() {
  if (calDedos.cerrado == SIN_CALIBRAR || calDedos.abierto == SIN_CALIBRAR) {
    Serial.println("Falta calibrar los dedos: guardar cerrado, y luego guardar abierto");
    return false;
  }
  return true;
}

void guardarAgarre() {
  if (!puedeCalibrarse(dedos, "dedos") || !dedosCalibrados()) {
    return;
  }
  int menor = min(calDedos.cerrado, calDedos.abierto);
  int mayor = max(calDedos.cerrado, calDedos.abierto);
  if (dedos.angulo <= menor || dedos.angulo >= mayor) {
    Serial.println("El agarre debe quedar entre cerrado y abierto.");
    return;
  }
  calDedos.agarre = dedos.angulo;
  guardarCalibracionDedos();
  Serial.println("Agarre guardado: apertura de " + String(aperturaDe(calDedos.agarre)) + " grados");
}

void moverDedos(int apertura) {
  if (!dedosCalibrados()) {
    return;
  }
  int maxima = aperturaDe(calDedos.abierto);
  if (apertura < 0 || apertura > maxima) {
    Serial.println("La apertura va de 0 (cerrado) a " + String(maxima) + " grados.");
    return;
  }
  int sentido = (calDedos.abierto > calDedos.cerrado) ? 1 : -1;
  moverServo(dedos, calDedos.cerrado + sentido * apertura);
  Serial.println("Apertura: " + String(aperturaDe(dedos.angulo)) + " grados");
}

void agarrar() {
  if (calDedos.agarre == SIN_CALIBRAR) {
    Serial.println("Falta calibrar el agarre. Cierra sobre una ficha y escribe: guardar agarre");
    return;
  }
  moverDedos(aperturaDe(calDedos.agarre));
}

void mostrarAyuda() {
  Serial.println();
  Serial.println("switches               ver los limit switches en vivo");
  Serial.println("probar [eje]           verificar switch y sentido de giro");
  Serial.println("invertir <eje>         cambiar el sentido de giro");
  Serial.println("cero [eje]             hacer cero");
  Serial.println("mover <eje> <grados>   mover despues del cero (ej: mover codo 30)");
  Serial.println("on / off               activar o soltar los motores");
  Serial.println("fisico <muneca|dedos>  mandar el servo a su 0 fisico");
  Serial.println("servo <muneca|dedos> <angulo, +n o -n>");
  Serial.println("guardar muneca 0 | guardar muneca 90");
  Serial.println("guardar cerrado | guardar abierto | guardar agarre");
  Serial.println("muneca 0 | muneca 90");
  Serial.println("dedos <apertura>       0 = cerrado (ej: dedos 30)");
  Serial.println("cerrar | abrir | agarrar");
  Serial.println("estado | borrar | ayuda");
  Serial.println("Ejes: cadera, hombro, codo. Cualquier tecla detiene un movimiento.");
}

void mostrarEstado() {
  for (int i = 0; i < CANTIDAD_EJES; i++) {
    Serial.print(ejes[i].nombre + ": sentido ");
    Serial.print(calibracion.verificado[i] ? "verificado" : "SIN VERIFICAR");
    Serial.print(calibracion.invertido[i] ? " (invertido)" : "");
    Serial.print(switchPresionado(i) ? ", switch presionado, " : ", switch suelto, ");
    if (ejes[i].tieneCero) {
      Serial.println(String(pasosAGrados(i, ejes[i].posicion), 1) + " grados");
    } else {
      Serial.println("sin cero");
    }
  }
  Serial.println("muneca: 0 = " + String(calibracion.muneca0) + ", 90 = " + String(calibracion.muneca90));
  if (calDedos.cerrado == SIN_CALIBRAR) {
    Serial.println("dedos: sin calibrar");
    return;
  }
  Serial.print("dedos: cerrado = 0 (servo en " + String(calDedos.cerrado) + "), abierto = ");
  Serial.print(calDedos.abierto == SIN_CALIBRAR ? String("sin calibrar") : String(aperturaDe(calDedos.abierto)));
  Serial.print(", agarre = ");
  Serial.println(calDedos.agarre == SIN_CALIBRAR ? String("sin calibrar") : String(aperturaDe(calDedos.agarre)));
}

void comandoDeEje(String comando, String nombre, String valor) {
  int i = buscarEje(nombre);
  if (i < 0) {
    Serial.println("Ese eje no existe. Usa cadera, hombro o codo.");
  } else if (comando == "probar") {
    probarEje(i);
  } else if (comando == "invertir") {
    calibracion.invertido[i] = !calibracion.invertido[i];
    calibracion.verificado[i] = false;
    ejes[i].tieneCero = false;
    guardarCalibracion();
    Serial.println("Sentido invertido. Escribe: probar " + nombre);
  } else if (comando == "mover") {
    moverEje(i, valor.toFloat());
  } else if (!calibracion.verificado[i]) {
    Serial.println("Falta verificar el sentido. Escribe: probar " + nombre);
  } else if (!hacerCero(i)) {
    Serial.println("Cero cancelado. Los motores siguen activados.");
  }
}

void ejecutar(String linea) {
  String partes[3];
  int cantidad = 0;
  while (linea != "" && cantidad < 3) {
    int espacio = linea.indexOf(' ');
    partes[cantidad++] = (espacio < 0) ? linea : linea.substring(0, espacio);
    linea = (espacio < 0) ? "" : linea.substring(espacio + 1);
    linea.trim();
  }
  String comando = partes[0];

  if (comando == "") {
    return;
  } else if (comando == "ayuda") {
    mostrarAyuda();
  } else if (comando == "estado") {
    mostrarEstado();
  } else if (comando == "switches") {
    verSwitches();
  } else if (comando == "on") {
    activarMotores();
    Serial.println("Motores activados.");
  } else if (comando == "off") {
    desactivarMotores();
    Serial.println("Motores sueltos. Hay que volver a hacer cero.");
  } else if (comando == "borrar") {
    calibracionDeFabrica();
    usarRespaldoDedos();
    for (Eje &eje : ejes) {
      eje.tieneCero = false;
    }
    Serial.println("Calibracion borrada. Los servos vuelven a los valores de respaldo.");
  } else if (comando == "cero" && partes[1] == "") {
    hacerCeroTodos();
  } else if (comando == "probar" && partes[1] == "") {
    for (int i : ORDEN_CERO) {
      probarEje(i);
      if (!calibracion.verificado[i]) {
        return;
      }
    }
  } else if (comando == "cero" || comando == "probar" || comando == "invertir" || comando == "mover") {
    comandoDeEje(comando, partes[1], partes[2]);
  } else if (comando == "fisico" && partes[1] == "muneca") {
    irAlCeroFisico(muneca);
  } else if (comando == "fisico" && partes[1] == "dedos") {
    irAlCeroFisico(dedos);
  } else if (comando == "servo" && partes[1] == "muneca" && partes[2] != "") {
    ajustarServo(muneca, partes[2]);
  } else if (comando == "servo" && partes[1] == "dedos" && partes[2] != "") {
    ajustarServo(dedos, partes[2]);
  } else if (comando == "guardar" && partes[1] == "muneca") {
    guardarMuneca(partes[2]);
  } else if (comando == "guardar" && partes[1] == "cerrado") {
    guardarCerrado();
  } else if (comando == "guardar" && partes[1] == "abierto") {
    guardarAbierto();
  } else if (comando == "guardar" && partes[1] == "agarre") {
    guardarAgarre();
  } else if (comando == "muneca" && partes[1] == "0") {
    moverServo(muneca, calibracion.muneca0);
  } else if (comando == "muneca" && partes[1] == "90") {
    moverServo(muneca, calibracion.muneca90);
  } else if (comando == "dedos" && partes[1] != "" && isDigit(partes[1][0])) {
    moverDedos(partes[1].toInt());
  } else if (comando == "cerrar") {
    moverDedos(0);
  } else if (comando == "abrir") {
    moverDedos(aperturaDe(calDedos.abierto));
  } else if (comando == "agarrar") {
    agarrar();
  } else {
    Serial.println("Comando desconocido. Escribe: ayuda");
  }
}

void setup() {
  for (Eje &eje : ejes) {
    digitalWrite(eje.pinEnable, DESACTIVAR);
    pinMode(eje.pinEnable, OUTPUT);
    pinMode(eje.pinDir, OUTPUT);
    pinMode(eje.pinPaso, OUTPUT);
    pinMode(eje.pinSwitch, INPUT_PULLUP);
  }

  Serial.begin(115200);
  Serial.setTimeout(200);

  cargarCalibracion();
  muneca.angulo = calibracion.muneca0;
  if (calDedos.cerrado != SIN_CALIBRAR) {
    dedos.angulo = calDedos.cerrado;
  }

  Serial.println("Prueba de cero y calibracion. Los motores estan sueltos.");
  mostrarAyuda();
}

void loop() {
  if (Serial.available()) {
    ejecutar(leerLinea());
  }
}
