# Control y cinemática

## Qué debe resolver

- Modelar el brazo (parámetros Denavit-Hartenberg).
- **Cinemática directa:** de ángulos articulares a posición del efector.
- **Cinemática inversa:** de la posición y orientación deseadas a ángulos articulares.
- **Trayectorias** suaves, con límites de velocidad y aceleración.
- **Calibración** entre las coordenadas de la cámara y las de la base del brazo.

## Secuencia de pick & place

1. Ir sobre la ficha, a la altura segura.
2. Bajar hasta la ficha.
3. Activar el vacío (o cerrar la pinza).
4. Subir a la altura segura.
5. Trasladarse sobre el punto de destino, girando la ficha a su orientación final.
6. Bajar.
7. Soltar.
8. Subir y volver a HOME.

## Cálculo de la posición de destino

El software debe determinar dónde cae la ficha considerando:

- Cuál es el extremo elegido y hacia dónde crece la cadena.
- Qué mitad debe quedar pegada al extremo.
- Si es un doble (va transversal).
- Si hay espacio o la cadena debe doblar.
- Que no se solape con fichas existentes.

## Comunicación con el microcontrolador

Protocolo simple por serial, con confirmación de cada comando. Ejemplo:

```
> HOME
< OK
> MOVE x=182.5 y=97.3 z=40 r=88
< OK
> GRIP ON
< OK
```

## Tareas

- [ ] Modelo cinemático del brazo
- [ ] Cinemática directa e inversa, con pruebas
- [ ] Simulación antes de mover el brazo real
- [ ] Firmware: homing, límites y control de actuadores
- [ ] Calibración cámara–robot
- [ ] Rutina de pick & place
- [ ] Algoritmo de colocación en la cadena
