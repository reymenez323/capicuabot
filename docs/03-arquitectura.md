# Arquitectura del sistema

## Diagrama general

```mermaid
flowchart LR
    CAM[Cámara] --> VIS[Visión]
    subgraph PC[Computadora]
        VIS --> EST[Estado de la partida]
        EST --> IA[Estrategia de juego]
        IA --> ORQ[Orquestador]
        ORQ --> CIN[Cinemática y trayectorias]
        UI[Interfaz] <--> ORQ
    end
    CIN -->|Serial / USB| MCU[Arduino Mega 2560]
    MCU --> DRV[3 × TB6600 + DRV8825]
    DRV --> MOT[4 motores paso a paso]
    LS[Finales de carrera] --> MCU
    MCU --> GRIP[Servo del gripper]
    ESTOP[Parada de emergencia] --> MOT
```

## Módulos

| Módulo | Responsabilidad | Entrada | Salida |
|---|---|---|---|
| Visión | Encontrar e identificar fichas | Imagen | Lista de fichas: valor, x, y, ángulo |
| Estado | Mantener el modelo de la partida | Lista de fichas | Mano, cadena, extremos, turno, historial |
| Estrategia | Elegir la jugada | Estado | Ficha + extremo, o "paso" |
| Cinemática | Convertir posiciones en movimientos | Pose origen y destino | Trayectoria articular |
| Firmware | Mover actuadores | Comandos | Movimiento + confirmación |
| Orquestador | Coordinar el ciclo del turno | Eventos | Llamadas a los demás módulos |
| Interfaz | Comunicarse con los jugadores | Estado | Pantalla, voz o luces |

## Máquina de estados

```mermaid
stateDiagram-v2
    [*] --> INICIALIZANDO
    INICIALIZANDO --> ESPERANDO: homing y calibración OK
    ESPERANDO --> PERCIBIENDO: turno del robot
    PERCIBIENDO --> DECIDIENDO: estado válido
    DECIDIENDO --> ESPERANDO: paso
    DECIDIENDO --> MOVIENDO: jugada elegida
    MOVIENDO --> VERIFICANDO: en HOME
    VERIFICANDO --> ESPERANDO: jugada correcta
    VERIFICANDO --> ERROR: jugada incorrecta
    PERCIBIENDO --> ERROR: detección inconsistente
    ERROR --> INICIALIZANDO: intervención humana y homing
    ESPERANDO --> FIN: dominada o tranca
    FIN --> [*]
```

## Principios

- La lógica del juego no depende del hardware: debe poder probarse con partidas simuladas.
- Toda jugada se **verifica con la cámara** después de ejecutarse.
- Ante cualquier duda (ficha no reconocida, estado imposible) el robot se detiene y pide ayuda; no adivina.
- La parada de emergencia actúa sobre la potencia, sin depender del software.
