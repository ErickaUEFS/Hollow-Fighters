/* Interface de desenho usada pelo loop principal. */
#ifndef TELAS_H
#define TELAS_H
#include "grafico.h"
#include "jogo.h"
/* Escolhe a tela correspondente ao estado atual do jogo. */
void telas_montar(const Jogo *jogo, Cena *cena);
#endif
