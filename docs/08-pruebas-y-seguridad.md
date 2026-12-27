# Pruebas y seguridad

## Pruebas

| Nivel | Qué se prueba | Criterio |
|---|---|---|
| Unitaria | Reglas, jugadas legales, puntuación | 100 % de los casos correctos |
| Unitaria | Cinemática directa e inversa | La ida y la vuelta coinciden |
| Módulo | Homing y repetibilidad (lazo abierto) | Vuelve al mismo punto dentro de la tolerancia tras N ciclos |
| Módulo | Identificación de fichas | ≥ 98 % sobre el set de prueba |
| Módulo | Pick & place | ≥ 95 % en 100 intentos |
| Integración | Un turno completo | Ver, decidir, jugar y verificar sin ayuda |
| Sistema | Una mano completa | Termina sin jugadas ilegales |
| Sistema | Una partida completa | Llega a la puntuación final |

## DFMEA

Modos de falla identificados por el equipo, ordenados por RPN (severidad × probabilidad × detección).

| Modo de falla | Sev | Prob | Det | RPN | Acción recomendada |
|---|---:|---:|---:|---:|---|
| Pérdida de pasos sin que se note | 6 | 5 | 7 | **210** | Rampas suaves, presupuesto de peso del gripper, homing al inicio y entre jugadas |
| Sobrecalentamiento de motor o driver | 6 | 6 | 5 | **180** | Ajustar la corriente de cada motor, driver pequeño para la muñeca, reducir corriente en reposo |
| Aflojamiento o fractura en uniones | 6 | 5 | 5 | **150** | Insertos roscados o tuercas en T, fijador de roscas, torque de apriete definido |
| Caída del brazo sin energía | 7 | 5 | 4 | **140** | Reposo con tope mecánico, contrapeso o resorte, secuencia de apagado |
| Deslizamiento de la fijación al eje | 5 | 5 | 5 | 125 | Chaveta, collar con prisioneros, fijador de roscas, marca de referencia |
| Desalineación entre ejes | 4 | 6 | 5 | 120 | Asientos con tolerancia adecuada |
| Backlash excesivo | 5 | 8 | 3 | 120 | Aproximación unidireccional, resorte o contrapeso en el hombro |
| Eje del motor incompatible con el reductor | 6 | 10 | 2 | 120 | Cambiar de reductor o acortar el eje; verificar antes de comprar |
| Ficha desalineada respecto al gripper | 5 | 6 | 4 | 120 | Plantilla de alimentación, dedos autocentrantes, tolerancias de las fichas |
| Pérdida de verticalidad al mover hombro y codo | 5 | 8 | 3 | 120 | El gripper cuelga vertical por su propio peso; mover con rampas y esperar a que deje de balancearse |
| Vibración o resonancia a baja velocidad | 4 | 6 | 4 | 96 | Micropaso de 1/8 o más, evitar la banda de resonancia |
| Poleas que patinan | 5 | 6 | 3 | 90 | Verificar la tensión de las correas |
| Fuerza de agarre excesiva | 5 | 4 | 4 | 80 | Limitar recorrido o fuerza, dedos con elasticidad |
| Fuerza de agarre insuficiente | 5 | 5 | 3 | 75 | Goma o TPU en los dedos, margen de fuerza de 2× |
| Peso excesivo en la punta | 5 | 5 | 3 | 75 | Presupuesto de peso para gripper + muñeca |
| Compra de componentes incompatibles | 4 | 6 | 3 | 72 | Confirmar compatibilidad antes de pedir (RPN tras la acción: 24) |

Sin encoders, la **pérdida de pasos** (ya el riesgo más alto) no se puede detectar desde el controlador. Las mitigaciones son el homing frecuente, trabajar con margen de torque y verificar cada jugada con la cámara.

## Seguridad

- [ ] Botón de parada de emergencia físico, al alcance de la mano, que corte la potencia de los motores.
- [ ] Posición segura o tope para que el brazo no caiga al cortar la energía.
- [ ] Límites de velocidad y de rango articular en el firmware.
- [ ] Velocidad reducida durante todo el desarrollo.
- [ ] Movimiento detenido si hay una mano dentro del área de trabajo.
- [ ] Protocolo de turnos con el robot rival, para que los dos brazos nunca estén a la vez en el área de juego.
- [ ] Sin puntos de atrapamiento expuestos (guardas en las correas); cables protegidos.
- [ ] Fusibles en la línea de potencia y conexiones de AC aisladas, con tierra.
- [ ] Comportamiento definido ante pérdida de comunicación: el brazo se detiene.
