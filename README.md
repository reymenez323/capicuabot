# CapicúaBot 🤖🁫

Brazo robótico capaz de jugar una partida de dominó 1 contra 1 frente a otro robot: **ve** la mesa, **decide** qué ficha jugar y **la coloca** físicamente.

> Proyecto de la asignatura de Robótica — Trimestre 13.
> **Diseño actual:** brazo articulado de 4 GDL con motores paso a paso en cadera, hombro y codo (lazo abierto, sin encoders), servo en la muñeca, gripper de mordazas con servo, Arduino Mega 2560 y cámara USB. Ver [Hardware](docs/04-hardware.md).

## Objetivo general

Diseñar, construir y programar un brazo robótico que participe de forma autónoma en una partida de dominó, respetando las reglas del juego, compartiendo la mesa con el robot rival y operando de manera segura para las personas alrededor.

## Objetivos específicos

1. Detectar e identificar las fichas de dominó mediante visión por computadora.
2. Reconstruir el estado de la partida: mano del robot, fichas en la mesa, extremos abiertos y turno.
3. Seleccionar una jugada legal y estratégicamente razonable.
4. Calcular la trayectoria del brazo mediante cinemática inversa.
5. Tomar la ficha, orientarla y colocarla en el extremo correcto.
6. Detectar pases, trancas, dominadas y capicúas, y llevar la puntuación.
7. Operar de forma segura junto a personas.

## Ciclo de un turno

```mermaid
flowchart TD
    A[Esperar turno] --> B[Capturar imagen de la mesa]
    B --> C[Detectar e identificar fichas]
    C --> D[Actualizar estado de la partida]
    D --> E{¿Tiene jugada legal?}
    E -- No --> F[Anunciar 'Paso']
    E -- Sí --> G[Elegir la mejor jugada]
    G --> H[Calcular posición y orientación]
    H --> I[Cinemática inversa y trayectoria]
    I --> J[Tomar y colocar la ficha]
    J --> K[Volver a HOME]
    K --> L[Verificar con la cámara]
    L --> M{¿Terminó la mano?}
    F --> M
    M -- No --> A
    M -- Sí --> N[Contar puntos]
```

## Documentación

| Documento | Contenido |
|---|---|
| [Requisitos](docs/01-requisitos.md) | Qué debe hacer el robot y con qué calidad |
| [Reglas del juego](docs/02-reglas-del-juego.md) | Reglas de dominó que debe cumplir |
| [Arquitectura](docs/03-arquitectura.md) | Módulos del sistema y cómo se comunican |
| [Hardware](docs/04-hardware.md) | Brazo, efector, cámara, electrónica y materiales |
| [Visión artificial](docs/05-vision.md) | Detección e identificación de fichas |
| [Control y cinemática](docs/06-control-y-cinematica.md) | Movimiento del brazo, pick & place |
| [Inteligencia de juego](docs/07-inteligencia-de-juego.md) | Cómo decide qué ficha jugar |
| [Pruebas y seguridad](docs/08-pruebas-y-seguridad.md) | Validación, riesgos y medidas de seguridad |
| [Plan de trabajo](docs/09-plan-de-trabajo.md) | Fases, tareas y entregables |

## Estructura prevista del repositorio

```
capicuabot/
├── docs/          Documentación del proyecto
├── hardware/      CAD (STEP), diagrama eléctrico, datasheets, cálculos
├── firmware/      Código del microcontrolador (servos / motores)
├── software/
│   ├── vision/    Detección de fichas
│   ├── juego/     Reglas, estado y estrategia
│   ├── control/   Cinemática y trayectorias
│   └── app/       Orquestador e interfaz
├── tests/         Pruebas
└── media/         Fotos y videos
```

Las carpetas de código se irán creando a medida que avance el proyecto.

## Equipo

Hirán Sánchez y Reymildo Jiménez — Robótica Industrial, INTEC. Profesor: Grey Guzmán.

## ¿Por qué "CapicúaBot"?

En el dominó, una **capicúa** es cerrar la mano con una ficha que podía jugarse por cualquiera de los dos extremos de la mesa. Esa es la jugada que queremos que este robot aprenda a buscar.
