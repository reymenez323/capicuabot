"""Gira cada eje del brazo por separado.

    pip install pyserial
    python control_ejes.py
"""
from tkinter import ttk

from control import Brazo, Ventana

nombresEjes = ["Cadera", "Hombro", "Codo"]


class BrazoEjes(Brazo):
    punta = None  # x, y, z de los dedos

    def posicion(self):
        """Devuelve [cadera, hombro, codo, muñeca] en grados."""
        self.punta = super().posicion()[:3]
        return [float(n) for n in self.enviar("angulos", espera=5)[-1].split()]

    def moverEjes(self, cadera, hombro, codo):
        self.enviar(f"ejes {cadera:.2f} {hombro:.2f} {codo:.2f}")


class VentanaEjes(Ventana):
    titulo = "Control de los ejes"
    unidad = "grados"

    def crearFlechas(self, padre):
        giros = ttk.Frame(padre)
        giros.pack(side="left")
        ttk.Label(giros, text="Cadera", font=("Segoe UI", 12, "bold")).pack(pady=(0, 6))
        self.crearFlecha(giros, "◀\n−", lambda: self.mover(0, -1)).pack(side="left", padx=2)
        self.crearFlecha(giros, "▶\n+", lambda: self.mover(0, 1)).pack(side="left", padx=2)
        # En las ecuaciones, hombro y codo aumentan hacia abajo
        for i in (1, 2):
            columna = ttk.Frame(padre)
            columna.pack(side="left", padx=(20, 0))
            self.crearFlecha(columna, "▲\n−", lambda i=i: self.mover(i, -1)).pack(pady=2)
            ttk.Label(columna, text=nombresEjes[i], font=("Segoe UI", 12, "bold")).pack(pady=8)
            self.crearFlecha(columna, "▼\n+", lambda i=i: self.mover(i, 1)).pack(pady=2)

    def crearFichas(self):
        pass  # las posiciones de las fichas se guardan en control.py

    def mover(self, i, signo):
        incremento = self.leerIncremento()
        if not incremento:
            return
        if not self.punto:
            self.estado.set("Primero haz home.")
            return
        destino = self.objetivo[:]
        destino[i] += signo * incremento

        def accion():
            self.brazo.moverEjes(*destino[:3])
            return destino

        self.hacer(f"Girar {nombresEjes[i].lower()}", accion)

    def mostrarPosicion(self):
        if not self.punto:
            super().mostrarPosicion()
            return
        cadera, hombro, codo, muneca = self.punto
        x, y, z = self.brazo.punta
        self.coordenadas.set(f"cadera {cadera:7.2f}°   hombro {hombro:7.2f}°\n"
                             f"codo   {codo:7.2f}°   muñeca {muneca:7.2f}°\n"
                             f"x {x:.2f}   y {y:.2f}   z {z:.2f}")


if __name__ == "__main__":
    VentanaEjes(BrazoEjes()).mainloop()
