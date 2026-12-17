# Reglas del juego

Se toma como base el dominó dominicano con fichas de doble seis, jugado principalmente **1 contra 1 frente a otro robot**. Las reglas varían entre mesas, así que los valores de puntuación deben ser **configurables** en el software.

## Elementos

- 28 fichas, del 0-0 al 6-6.
- Cada número (0 a 6) aparece en 7 fichas.
- La suma de puntos de todas las fichas es 168.

## Preparación

- 2 jugadores (robot contra robot).
- Cada jugador recibe 7 fichas. Las 14 restantes quedan boca abajo.
- En la primera mano sale quien tenga el **doble seis**. Como en 1 contra 1 puede que no lo tenga ninguno, en ese caso sale quien tenga el doble más alto.
- **Por definir con el otro equipo:** si cuando un robot no tiene jugada roba de las 14 fichas restantes o simplemente pasa.

## Turno

1. Los dos robots se alternan.
2. El jugador debe poner una ficha que coincida con uno de los dos extremos abiertos.
3. Si tiene una jugada legal, está obligado a jugar.
4. Si no tiene ninguna, roba o pasa, según la regla acordada.

## Fin de la mano

- **Dominada:** un jugador se queda sin fichas.
- **Capicúa:** el jugador se domina con una ficha que encajaba por ambos extremos. Suele tener bonificación.
- **Tranca:** ninguno puede jugar. Se cuentan los puntos en mano y gana quien tenga menos, según la regla acordada.

## Puntuación

- El ganador suma los puntos de las fichas que quedaron en la mano del rival, según la regla acordada.
- Meta por defecto: **200 puntos**.
- Parámetros configurables: puntos para ganar, bono por capicúa, bono por pase, desempate en tranca.

## Lo que el software debe validar

- [ ] La ficha jugada está en la mano del jugador.
- [ ] La ficha coincide con el extremo elegido.
- [ ] Una ficha no puede aparecer dos veces en la partida.
- [ ] Un jugador solo puede pasar (o robar) si no tiene jugada.
- [ ] Los extremos abiertos se actualizan después de cada jugada.
- [ ] La mano termina en cuanto hay dominada o tranca.

## Variante: 4 jugadores

No es la prioridad. Si se implementa, serían 2 parejas con los compañeros frente a frente, 7 fichas cada uno (sin fichas sobrantes) y turnos hacia la derecha.
