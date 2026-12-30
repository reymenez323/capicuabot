# Control y cinemática

## El brazo

| Articulación | Movimiento | Reducción | Pasos completos por vuelta de la articulación |
|---|---|---:|---:|
| Cadera | Giro de la base sobre el eje vertical | 4:1 | 800 |
| Hombro | Cabeceo | 20:1 | 4000 |
| Codo | Cabeceo | 5:1 | 1000 |
| Muñeca | Giro de la ficha (servo, 180° de recorrido) | 1:1 | — |

Los pasos por vuelta se multiplican por el micropaso configurado en cada driver (se recomienda 1/8 o más). Medidas: altura del hombro = 9.737 cm, eslabón 1 = 15 cm, eslabón 2 = 9 cm, de la muñeca a la punta de los dedos = 14.544 cm.

## Control en lazo abierto

No hay encoders, así que la posición de cada articulación se conoce **contando pasos desde el homing**. Esto implica:

- Hacer homing con los finales de carrera al encender, después de cualquier parada o error y periódicamente entre jugadas.
- No aceptar movimientos hasta que el homing haya terminado.
- Usar rampas de aceleración para no perder pasos.
- Aplicar límites de recorrido por software en cada articulación.
- Acercarse a los puntos de precisión siempre desde el mismo sentido, para reducir el efecto del backlash.
- Verificar con la cámara que la ficha quedó donde se esperaba: es la única realimentación sobre el resultado.

## Homing y calibración

El proyecto [`firmware/prueba_cero`](../firmware/prueba_cero/src/main.cpp) sirve para comprobarlo. Orden: hombro, codo y cadera. En cada eje, si arranca presionando el final de carrera, primero se aleja hasta soltarlo. Luego:

1. Se acerca al final de carrera a velocidad normal (400 pasos/s).
2. Retrocede hasta soltar el final de carrera (máximo 60°) y luego 5° más.
3. Vuelve a acercarse a 100 pasos/s. Ese segundo toque es el cero.
4. Queda energizado mientras los demás ejes hacen cero.

Antes del primer homing hay que verificar el switch y el sentido de giro de cada eje. El sentido y las posiciones de los servos se guardan en la EEPROM.

| Servo | Posiciones |
|---|---|
| Muñeca | 0° y 90° |
| Dedos | 0 = cerrado al máximo; se controla el ángulo de apertura. Se calibran cerrado, abierto y agarre (con una ficha) |

Valores medidos (27 dic 2026), en ángulo del servo. Muñeca: 0° = 10, 90° = 105 (en `cinematica` están como pulsos: 647 y 1627 µs; 180° = 2606 µs es calculado, falta comprobarlo). Dedos: cerrado = 0, abierto = 25, agarre = 8. También están como respaldo en el código. Si se cambia un servo o se desmonta su brazo, hay que medirlos otra vez.

Antes de guardar una posición, el servo debe mandarse a su 0 físico (`fisico muneca` o `fisico dedos`).

## Qué debe resolver

- Modelar el brazo (parámetros Denavit-Hartenberg) con la geometría del CAD.
- **Cinemática directa:** de ángulos articulares a posición del efector.
- **Cinemática inversa:** de la posición y orientación deseadas a ángulos articulares.
- **Trayectorias** suaves, con límites de velocidad y aceleración.
- **Calibración** entre las coordenadas de la cámara y las de la base del brazo.
- **Verticalidad del gripper:** cuelga siempre vertical por su propio peso. La punta de los dedos queda a una distancia fija por debajo de la muñeca. Hay que mover el brazo con suavidad para que no se balancee.

## Ir a un punto

El proyecto [`firmware/cinematica`](../firmware/cinematica/src/main.cpp) mueve la punta de los dedos a un punto `x y z`. La muñeca no depende del punto: solo gira con su propio comando. Está todo en un solo archivo. El Arduino solo es el controlador del brazo: la computadora decide la jugada y le envía los puntos.

Ecuaciones de la inversa, con `L1` = altura del hombro, `L2` y `L3` = eslabones, y `P` = posición de la muñeca (la punta de los dedos más el largo del gripper en z):

```
D  = (Px² + Py² + (L1 - Pz)² - L2² - L3²) / (2·L2·L3)
q1 = atan2(Py, Px)
q3 = atan2(√(1 - D²), D)
q2 = atan2(L1 - Pz, √(Px² + Py²)) - atan2(L3·sen(q3), L2 + L3·cos(q3))
```

`q2` y `q3` aumentan hacia abajo, y la solución siempre es con el codo arriba. Suponen que los ejes de la cadera y del hombro se cruzan; falta confirmarlo en el CAD.

El cero de los switches no es el cero de las coordenadas. `anguloEnSwitch` guarda el ángulo de las ecuaciones que tiene cada eje al tocar su switch. El origen de las coordenadas está sobre el eje de la cadera, a la altura desde donde se midió `L1`. En home el brazo apunta hacia `Y+` y, al alejarse del switch, la cadera gira hacia `X-`.

Antes de moverse solo comprueba que el brazo llegue. El hombro y el codo se detienen si van hacia su switch y ya lo están tocando. No hay más límites: un punto puede llevar la cadera más allá de su switch o los dedos contra la mesa. Los motores terminan juntos, pero la punta no va en línea recta.

## Registrar las 7 fichas

[`control_brazo/control.py`](../control_brazo/control.py) es un panel para mover `x`, `y` y `z` con un incremento en milímetros y la muñeca con otro en grados, ver las coordenadas y guardar las 7 posiciones donde van las fichas. No importa qué ficha hay en cada una, solo dónde está. *Ir* también gira la muñeca al ángulo guardado, cuando ya está encima de la ficha. Llega 40 mm por encima; si a esa altura el brazo no alcanza, se acerca un poco a la base y baja en diagonal. Las guarda en `control_brazo/fichas.json`:

```json
{"1": {"x": 75.0, "y": 213.48, "z": 26.42, "giro": 105}}
```

## Girar cada eje

[`control_brazo/control_ejes.py`](../control_brazo/control_ejes.py) es otro panel, para girar la cadera, el hombro, el codo y la muñeca por separado. Muestra los ángulos de las ecuaciones: en home son 90°, −94° y 96°.

## Secuencia de pick & place

1. Ir sobre la ficha, a la altura segura, con el gripper abierto.
2. Girar la muñeca para alinear las mordazas con la ficha.
3. Bajar y cerrar las mordazas.
4. Subir a la altura segura.
5. Trasladarse sobre el punto de destino, girando la ficha a su orientación final.
6. Bajar.
7. Abrir las mordazas.
8. Subir y volver a la posición de reposo.

## Cálculo de la posición de destino

El software debe determinar dónde cae la ficha considerando:

- Cuál es el extremo elegido y hacia dónde crece la cadena.
- Qué mitad debe quedar pegada al extremo.
- Si es un doble (va transversal).
- Si hay espacio o la cadena debe doblar.
- Que no se solape con fichas existentes y que haya espacio para abrir las mordazas.

## Comunicación con el Arduino Mega

Por serial (USB) a 115200, una línea por comando. La computadora debe esperar la respuesta antes de enviar el siguiente:

```
> cero
< LISTO
> 150 0 50
< cadera 0.00, hombro -62.46, codo 88.81
< LISTO
> girar 45
< LISTO
> agarrar
< LISTO
```

Un punto es `x y z`, en milímetros. `girar` lleva la muñeca de 0° (en la dirección del brazo) a 180° en sentido horario, en grados enteros. Ir a un punto no la gira. `inicio` la regresa a 0° al final, igual que el primer `cero` después de encender el Arduino. Como la muñeca va montada en el brazo, la ficha cambia de orientación sobre la mesa cuando gira la cadera. `cero` busca los switches e `inicio` regresa rápido hasta cerca de los switches y termina tocándolos lento, así que también corrige los pasos que se hayan perdido. `donde` responde `x y z giro`: el punto actual, calculado con los pasos dados desde el cero, y el ángulo de la muñeca. `ejes cadera hombro codo` gira los tres motores hasta esos ángulos, y `angulos` responde los actuales más el de la muñeca. `activar` pone duros los tres motores y `soltar` los libera; después de soltarlos hay que hacer `cero` otra vez. Para los dedos: `abrir`, `cerrar` y `agarrar`. `parar` detiene el movimiento y no tiene respuesta propia: el comando detenido responde `ERROR: detenido`. Si algo falla, responde `ERROR:` y el motivo.

## Tareas

- [ ] Modelo cinemático del brazo
- [ ] Cinemática directa e inversa, con pruebas (ecuaciones listas; falta probar en el robot)
- [ ] Simulación antes de mover el brazo real
- [ ] Firmware: homing, límites, rampas y control del servo
- [ ] Medir repetibilidad, backlash y pérdida de pasos
- [ ] Calibración cámara–robot
- [ ] Rutina de pick & place
- [ ] Algoritmo de colocación en la cadena
