# Hardware

Propuesta inicial. Los componentes finales dependen del presupuesto y de lo disponible en la universidad.

## Opciones de brazo

| Opción | A favor | En contra |
|---|---|---|
| Articulado de 4–6 GDL con servos | Se parece a un brazo humano, muchos diseños abiertos | Cinemática más compleja, los servos baratos tienen holgura |
| SCARA | Muy adecuado para pick & place sobre un plano | Mecánica algo más elaborada |
| Cartesiano (tipo impresora 3D) | Preciso y con cinemática trivial | Ocupa la mesa y se parece menos a un brazo |

Como mínimo se necesitan **4 grados de libertad**: X, Y, Z y la rotación de la ficha sobre la mesa.

## Efector final

- **Ventosa con bomba de vacío** (recomendada): toma la ficha por arriba y no necesita espacio entre fichas. Hay que evitar colocarla sobre los puntos grabados.
- **Pinza de dos dedos:** más simple, pero puede chocar con fichas vecinas.
- **Electroimán:** solo sirve si las fichas tienen una placa metálica.

## Lista preliminar de materiales

- [ ] Estructura del brazo (impresión 3D, aluminio o kit)
- [ ] Servos o motores paso a paso + drivers
- [ ] Efector final (ventosa + bomba + válvula)
- [ ] Microcontrolador (ESP32 o Arduino)
- [ ] Computadora de control (laptop o Raspberry Pi)
- [ ] Cámara para la mesa (cenital, 1080p)
- [ ] Solución para ver la mano del robot (segunda cámara o atril dentro del campo de visión, oculto a los rivales)
- [ ] Soporte rígido para la cámara
- [ ] Iluminación LED difusa
- [ ] Fuente de alimentación independiente para los motores
- [ ] Botón de parada de emergencia
- [ ] Finales de carrera para homing
- [ ] Set de dominó doble seis (mate, con buen contraste)
- [ ] Superficie de juego de color uniforme

## Zonas físicas de la mesa

1. **Atril del robot:** sus 7 fichas, en posiciones conocidas.
2. **Área de juego:** donde crece la cadena. Debe quedar completa dentro del alcance del brazo y del campo de la cámara.
3. **Posición HOME:** donde reposa el brazo sin tapar la cámara.
4. **Zona de jugadores humanos:** fuera del recorrido normal del brazo.

## Decisiones pendientes

- [ ] Tipo de brazo
- [ ] Tipo de efector
- [ ] Actuadores y torque requerido
- [ ] Microcontrolador
- [ ] Presupuesto
