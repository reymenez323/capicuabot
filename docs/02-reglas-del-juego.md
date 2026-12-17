# Reglas del juego

Se toma como base el dominó dominicano (doble seis, en parejas). Las reglas varían entre mesas, así que los valores de puntuación deben ser **configurables** en el software.

## Elementos

- 28 fichas, del 0-0 al 6-6.
- Cada número (0 a 6) aparece en 7 fichas.
- La suma de puntos de todas las fichas es 168.

## Preparación

- 4 jugadores en 2 parejas; los compañeros se sientan frente a frente.
- Cada jugador recibe 7 fichas.
- En la primera mano sale quien tenga el **doble seis**.
- En el MVP (1 contra 1) cada jugador recibe 7 fichas y debe definirse si se roba del pozo o se pasa.

## Turno

1. El turno avanza hacia la derecha (sentido antihorario).
2. El jugador debe poner una ficha que coincida con uno de los dos extremos abiertos.
3. Si tiene una jugada legal, está obligado a jugar.
4. Si no tiene ninguna, pasa.

## Fin de la mano

- **Dominada:** un jugador se queda sin fichas.
- **Capicúa:** el jugador se domina con una ficha que encajaba por ambos extremos. Suele tener bonificación.
- **Tranca:** nadie puede jugar. Se cuentan los puntos en mano y gana quien tenga menos, según la regla acordada.

## Puntuación

- La pareja ganadora suma los puntos de las fichas que quedaron en mano, según la regla acordada.
- La partida se juega normalmente a **200 puntos**.
- Parámetros configurables: puntos para ganar, bono por capicúa, bono por pase, desempate en tranca.

## Lo que el software debe validar

- [ ] La ficha jugada está en la mano del jugador.
- [ ] La ficha coincide con el extremo elegido.
- [ ] Una ficha no puede aparecer dos veces en la partida.
- [ ] Un jugador solo puede pasar si no tiene jugada.
- [ ] Los extremos abiertos se actualizan después de cada jugada.
- [ ] La mano termina en cuanto hay dominada o tranca.
