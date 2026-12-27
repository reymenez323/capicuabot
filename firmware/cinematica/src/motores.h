#pragma once
#include "cinematica.h"

void prepararMotores();
void activarMotores();
void desactivarMotores();

bool hacerCero();
bool tienenCero();

Angulos angulosActuales();
bool dentroDelRecorrido(Angulos angulos);
bool moverA(Angulos destino);

void abrirDedos();
void cerrarDedos();
void agarrarFicha();
