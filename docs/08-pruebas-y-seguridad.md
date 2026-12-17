# Pruebas y seguridad

## Pruebas

| Nivel | Qué se prueba | Criterio |
|---|---|---|
| Unitaria | Reglas, jugadas legales, puntuación | 100 % de los casos correctos |
| Unitaria | Cinemática directa e inversa | La ida y la vuelta coinciden |
| Módulo | Identificación de fichas | ≥ 98 % sobre el set de prueba |
| Módulo | Pick & place | ≥ 95 % en 100 intentos |
| Integración | Un turno completo | Ver, decidir, jugar y verificar sin ayuda |
| Sistema | Una mano completa | Termina sin jugadas ilegales |
| Sistema | Una partida completa | Llega a la puntuación final |

## Riesgos técnicos

| Riesgo | Mitigación |
|---|---|
| La iluminación cambia y falla la visión | Luz LED propia y difusa, recalibración |
| Los servos no tienen la precisión necesaria | Medir la repetibilidad temprano; considerar motores paso a paso |
| La ventosa no agarra por los puntos grabados | Probar con el set real antes de diseñar el efector |
| Se acumula error en la cadena | Recalcular el destino con la cámara en cada turno |
| La cadena se sale del área de trabajo | Algoritmo de doblado y fichas más pequeñas |
| Alguien mueve las fichas | Comparar con el estado anterior y pedir intervención |

## Seguridad

- [ ] Botón de parada de emergencia físico, al alcance de la mano, que corte la potencia de los motores.
- [ ] Límites de velocidad y de rango articular en el firmware.
- [ ] Velocidad reducida durante todo el desarrollo.
- [ ] Movimiento detenido si hay una mano dentro del área de trabajo.
- [ ] Sin puntos de atrapamiento expuestos; cables protegidos.
- [ ] Fuente con protección contra sobrecorriente.
- [ ] Comportamiento definido ante pérdida de comunicación: el brazo se detiene.
