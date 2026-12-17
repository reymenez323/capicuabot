# Inteligencia de juego

## Información disponible

- Las fichas propias.
- Las fichas ya jugadas y quién jugó cada una.
- Los extremos abiertos.
- Cuántas fichas le quedan a cada jugador.
- **Quién pasó y con qué extremos:** si alguien pasa con 3 y 5 abiertos, no tiene treses ni cincos.

No conoce las fichas de los demás. El robot no debe hacer trampa usando la cámara para verlas.

## Niveles de dificultad

| Nivel | Estrategia |
|---|---|
| 1. Básico | Cualquier jugada legal al azar |
| 2. Codicioso | Juega la ficha legal de mayor valor y suelta los dobles temprano |
| 3. Intermedio | Mantiene variedad de números en la mano, repite sus palos fuertes, bloquea los números que le faltan al rival |
| 4. Avanzado | Infiere las manos ocultas y evalúa jugadas con Monte Carlo (ISMCTS). Busca capicúas y trancas favorables |

El MVP necesita el nivel 1 o 2. Los demás son mejoras.

## Tareas

- [ ] Representación de fichas, mano y cadena
- [ ] Generador de jugadas legales
- [ ] Motor de reglas y puntuación
- [ ] Simulador de partidas por consola (sin hardware)
- [ ] Estrategias de nivel 1 y 2
- [ ] Estrategias de nivel 3 y 4
- [ ] Comparar niveles enfrentándolos en miles de partidas simuladas
