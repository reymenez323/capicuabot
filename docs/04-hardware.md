# Hardware

Diseño actual del robot, según el CAD, el diagrama eléctrico, los datasheets y la hoja de cálculos. Los archivos están en [`hardware/`](../hardware/).

> **Cambio de diseño (diciembre 2026): ya no se usan encoders.** Los motores trabajan en lazo abierto y la referencia se obtiene con los finales de carrera. El diagrama eléctrico todavía muestra los encoders; ver [cambios pendientes en el diagrama](#cambios-pendientes-en-el-diagrama).

## Configuración

Brazo articulado de 4 grados de libertad más un gripper de mordazas accionado por servo.

| Eje | Motor | Driver | Holding torque | Torque calculado | Torque de diseño (FS 2) | Reducción | Uso estimado |
|---|---|---|---:|---:|---:|---:|---:|
| Cadera (giro de la base) | NEMA 17 17HE19-2004S | TB6600 (DM1) | 55 N·cm | 43.1 N·cm | 86.1 N·cm | 4:1 | 46 % |
| Hombro | NEMA 17 17HE19-2004S | TB6600 (DM2) | 55 N·cm | 203.2 N·cm | 406.3 N·cm | 20:1 | 43 % |
| Codo | NEMA 17 17HE19-2004S | TB6600 (DM3) | 55 N·cm | 60.8 N·cm | 121.6 N·cm | 5:1 | 52 % |
| Muñeca (giro de la ficha) | NEMA 14 14HS10-0404S | DRV8825 (DM4) | 14 N·cm | 0.5 N·cm | 1.0 N·cm | 1:1 | 7 % |

Eficiencia supuesta del reductor: 0.85. Detalle en [`Calculos.xlsx`](../hardware/calculos/Calculos.xlsx).

> El hombro usa reducción **20:1**. `Calculos.xlsx` todavía tiene 15:1.

## Geometría y masas estimadas

- Eslabón 1 (hombro → codo): **15 cm**
- Eslabón 2 (codo → muñeca/punta): **10 cm**

| Elemento | Masa estimada |
|---|---:|
| Eslabón 1 | 200 g |
| Motor del codo | 600 g |
| Eslabón 2 | 100 g |
| Motor de la muñeca | 140 g |
| Gripper | 250 g |
| Ficha (máximo) | 100 g |
| **Total** | **1390 g** |

## Motores

| | 17HE19-2004S | 14HS10-0404S |
|---|---:|---:|
| Tamaño | NEMA 17, 42.3 × 42.3 × 48 mm | NEMA 14, 35.2 × 35.2 × 26 mm |
| Corriente por fase | 2.0 A | 0.4 A |
| Resistencia por fase | 1.3 Ω | 30 Ω |
| Inductancia por fase | 2.4 mH | 30 mH |
| Holding torque | 0.55 N·m | 0.14 N·m |
| Paso | 1.8° | 1.8° |
| Diámetro del eje | 5 mm | 5 mm |

## Componentes

| Función | Componente |
|---|---|
| Microcontrolador | Arduino Mega 2560 |
| Drivers de cadera, hombro y codo | 3 × TB6600 (DIP de corriente en 2.0 A) |
| Driver de muñeca | 1 × DRV8825 (límite de corriente ajustado a 0.4 A con Vref) |
| Gripper | Mordazas con servomotor MG995 |
| Homing | 4 × finales de carrera SC790 |
| Visión | Cámara USB conectada a la computadora |
| Fuente principal | S-240-12, 12 V / 20 A |
| Alimentación del servo | Buck LM2596 a 6 V |
| Protección | Caja de fusibles en la línea de 12 V |
| Estructura | MDF, piezas impresas en 3D, poleas y correas, reductores, lazy Susan, chumaceras |

> El CAD todavía tiene modelado un servo de 25 kg (DS3225MG). El servo que se usará es el **MG995**.

## Asignación de pines (Arduino Mega)

| Pin | Señal |
|---|---|
| D2 | Final de carrera LS1 (NO) |
| D3 | Final de carrera LS2 (NO) |
| D4 | Final de carrera LS3 (NO) |
| D5 | Final de carrera LS4 (NO) |
| D6 | PWM del servo |
| D7 / D8 / D23 | Cadera: DIR / PUL / ENA |
| D9 / D10 / D24 | Hombro: DIR / PUL / ENA |
| D11 / D12 / D25 | Codo: DIR / PUL / ENA |
| D22 / D13 / D26 | Muñeca: DIR / STEP / EN |

Los finales de carrera tienen COM a GND, así que se leen con `INPUT_PULLUP` (presionado = `LOW`). En los TB6600, los terminales `PUL-`, `DIR-` y `ENA-` van a GND.

## Presupuesto de corriente (sin encoders ni multiplexor)

| Consumidor | Cantidad | Corriente total |
|---|---:|---:|
| NEMA 17 | 3 | 6.0 A |
| NEMA 14 | 1 | 0.4 A |
| Arduino Mega | 1 | 0.1 A |
| TB6600 (consumo propio estimado) | 3 | 0.3 A |
| Servo (stall) | 1 | 2.5 A |
| **Total** | | **9.3 A** de 20 A disponibles |

Es una estimación conservadora que suma corrientes nominales.

## Cambios pendientes en el diagrama

- [ ] Instalar físicamente los 4 finales de carrera (todavía no están montados; sin ellos no hay homing).
- [ ] Quitar los 4 encoders AS5600.
- [ ] Quitar el multiplexor I²C TCA9548A, que solo se usaba para los encoders.
- [ ] **Reasignar `RST` y `SLP` del DRV8825.** En el diagrama actual toman el nivel alto de la salida de 3.3 V del buck de encoders (BCE). Si se elimina ese buck sin darles otra fuente (por ejemplo, 5 V del Arduino), la muñeca no se moverá.
- [ ] Eliminar el buck BCE una vez reasignadas esas dos señales.
- [ ] Agregar un capacitor electrolítico (≥ 47 µF, típico 100 µF) entre `VMOT` y GND, junto al DRV8825.
- [ ] Agregar la parada de emergencia (el diagrama actual solo tiene el switch general de AC).

## Fichas de dominó

Medidas comerciales de referencia para doble seis (largo × ancho × grosor), tomadas de [esta tabla](../hardware/referencias/tamanos-domino.webp):

| Molde | Medidas | Molde | Medidas |
|---|---|---|---|
| 3005 | 30 × 15 × 5 mm | 5010 | 50 × 25 × 10 mm |
| 4006 | 40 × 20 × 6 mm | 5012 | 50 × 25 × 12 mm |
| 4505 | 45 × 22.5 × 5 mm | 5210 | 52 × 26 × 10 mm |
| 4807 | 48 × 24 × 7 mm | 5211 | 52 × 26 × 11 mm |
| 5008 | 50 × 25 × 8 mm | 5412 | 54 × 27 × 12 mm |
| | | 5612 | 56 × 28 × 12 mm |

- [ ] Definir el tamaño final de las fichas (masa objetivo: < 100 g).
- [ ] Reemplazar en el CAD el DS3225MG por el MG995, revisar el montaje y probar que la fuerza de agarre alcance.
