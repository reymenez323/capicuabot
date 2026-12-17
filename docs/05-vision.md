# Visión artificial

## Qué debe entregar

Por cada ficha visible:

```json
{ "valor": [6, 4], "x_mm": 182.5, "y_mm": 97.3, "angulo_deg": 88.0, "confianza": 0.99 }
```

## Pipeline propuesto

1. **Captura** desde la cámara cenital, con el brazo en HOME para que no tape la mesa.
2. **Corrección** de distorsión del lente.
3. **Homografía** para pasar de píxeles a milímetros sobre la mesa (marcadores ArUco en las esquinas).
4. **Segmentación** de fichas contra el fondo.
5. **Pose:** centro y ángulo con el rectángulo mínimo que envuelve cada ficha.
6. **División** de la ficha en dos mitades usando la línea central.
7. **Conteo de puntos** en cada mitad.
8. **Validación:** valores entre 0 y 6, sin fichas repetidas, coherente con el estado anterior.

## Enfoques

- **Visión clásica (OpenCV):** umbralización, contornos y detección de blobs. Buen punto de partida con iluminación controlada.
- **Aprendizaje profundo (p. ej. YOLO):** más robusto a luz y ángulos, pero requiere un dataset etiquetado. Opción si lo clásico no alcanza el 98 %.

## Casos difíciles a probar

- Fichas pegadas entre sí en la cadena.
- Reflejos sobre fichas brillantes.
- Sombras del brazo o de manos humanas.
- Mitades en blanco (el 0).
- Fichas parcialmente tapadas.
- Manos de personas dentro del cuadro: no procesar hasta que se retiren.
- El brazo del robot rival dentro del cuadro: esperar a que se retire.

## Tareas

- [ ] Calibrar la cámara
- [ ] Detectar fichas sueltas
- [ ] Contar puntos por mitad
- [ ] Detectar fichas en cadena
- [ ] Identificar los extremos abiertos
- [ ] Armar un set de imágenes de prueba y medir la precisión
