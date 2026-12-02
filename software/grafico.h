/* Tipos e funcoes usados pelas telas para montar um quadro. */
#ifndef GRAFICO_H
#define GRAFICO_H

#include <stdint.h>

enum { TELA_LARGURA = 320, TELA_ALTURA = 240, MAX_SPRITES = 64, MAX_POLIGONOS = 8 };
/* IDs conforme a ROM atualizada: arenas 52..56, estrelas 57..58,
 * slash 59..60, letras 61..86, numeros 87..96, idle 97..100 e defesa 101..104. */
enum { MIF_RETRATO = 48, MIF_ARENA = 52, MIF_ESTRELA = 57, MIF_BRILHO = 58,
       MIF_LETRA_A = 61, MIF_NUMERO_0 = 87 };
enum { COR_BRANCO = 1, COR_VERMELHO, COR_VERDE, COR_AZUL, COR_AMARELO,
       COR_INTRO, COR_PAINEL, COR_AZUL_CLARO };

typedef struct {
    int x, y;
    unsigned imagem, escala, espelhado_h, ativo;
} SpriteCena;

typedef struct {
    int x, y;
    unsigned largura, altura, cor, ativo;
} PoligonoCena;

/* Uma cena reune o fundo, os sprites e os retangulos deste quadro. */
typedef struct {
    unsigned background, usados, excedeu;
    int tremor_x;
    SpriteCena sprites[MAX_SPRITES];
    PoligonoCena poligonos[MAX_POLIGONOS];
} Cena;

/* A API da cena sempre recebe pixels 320x240. A conversao ocorre aqui. */
void cena_iniciar(Cena *cena, unsigned background);
void cena_sprite(Cena *cena, unsigned imagem, int x, int y, unsigned escala, int espelhado_h);
void cena_retangulo(Cena *cena, unsigned id, int x, int y,
                    unsigned largura, unsigned altura, unsigned cor);
void cena_texto(Cena *cena, const char *texto, int x, int y, unsigned escala);
void cena_texto_central(Cena *cena, const char *texto, int y, unsigned escala);
void cena_texto_parcial(Cena *cena, const char *texto, int x, int y,
                       unsigned escala, unsigned letras);
unsigned cena_largura_texto(const char *texto, unsigned escala);
int grafico_iniciar(void);
/* Retornam 1 quando houve escrita de comandos neste quadro. */
int grafico_apresentar(const Cena *cena);
int grafico_escurecer_intro(unsigned nivel);
void grafico_finalizar(void);

#endif
