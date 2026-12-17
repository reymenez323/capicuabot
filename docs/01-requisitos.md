# Requisitos

Los valores numéricos son metas iniciales y deben ajustarse con las pruebas del brazo armado.

## Requisitos funcionales

| ID | El robot debe... | Prioridad |
|---|---|---|
| RF-01 | Detectar todas las fichas visibles en el área de juego | Alta |
| RF-02 | Identificar el valor de cada ficha (puntos de cada mitad, 0–6) | Alta |
| RF-03 | Conocer las fichas de su propia mano sin revelarlas a los demás | Alta |
| RF-04 | Determinar los dos extremos abiertos de la cadena | Alta |
| RF-05 | Saber cuándo es su turno | Alta |
| RF-06 | Calcular todas las jugadas legales disponibles | Alta |
| RF-07 | Elegir una jugada según una estrategia | Alta |
| RF-08 | Tomar la ficha elegida sin tumbar ni mover las demás | Alta |
| RF-09 | Colocarla en el extremo correcto y con la orientación correcta | Alta |
| RF-10 | Colocar los dobles de forma transversal | Media |
| RF-11 | Doblar la cadena cuando se acerque al borde de la mesa | Media |
| RF-12 | Anunciar "paso" cuando no tenga jugada | Alta |
| RF-13 | Detectar el fin de la mano: dominada o tranca | Alta |
| RF-14 | Detectar capicúa | Media |
| RF-15 | Llevar la puntuación de la partida | Media |
| RF-16 | Detectar jugadas ilegales del robot rival y avisar | Media |
| RF-17 | Comunicar su estado (pantalla, voz o luces) | Baja |
| RF-18 | Permitir pausar, reanudar y reiniciar la partida | Media |
| RF-19 | Coordinar los turnos con el robot rival y no entrar al área de juego mientras este se mueve | Alta |

## Requisitos no funcionales

| ID | Atributo | Meta inicial |
|---|---|---|
| RNF-01 | Precisión de identificación de fichas | ≥ 98 % con la iluminación prevista |
| RNF-02 | Precisión de colocación | Error ≤ 5 mm y ≤ 5° |
| RNF-03 | Éxito de pick & place | ≥ 95 % de los intentos |
| RNF-04 | Tiempo por turno | ≤ 20 s desde que le toca hasta volver a HOME |
| RNF-05 | Tiempo de decisión | ≤ 2 s |
| RNF-06 | Alcance | Cubrir toda el área de juego útil |
| RNF-07 | Seguridad | Parada de emergencia física accesible |
| RNF-08 | Mantenibilidad | Visión, juego y control en módulos independientes |

## Alcance

**Versión mínima (MVP):** el robot juega 1 contra 1, con las fichas en posiciones controladas e iluminación fija, y completa una mano entera haciendo solo jugadas legales.

**Versión completa:** partida completa a puntos contra otro robot, con estrategia avanzada y puntuación automática. El juego de 4 jugadores en parejas queda como extensión opcional.

**Fuera de alcance por ahora:** revolver ("menear") y repartir las fichas. Lo hará una persona.
