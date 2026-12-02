/* Estado compartilhado entre as regras, o teclado e as telas. */
#ifndef JOGO_H
#define JOGO_H

#include <stdint.h>
#include "entrada.h"

typedef enum {
    ESTADO_INTRO, ESTADO_MENU, ESTADO_OPCOES,
    ESTADO_PERSONAGENS, ESTADO_ARENA, ESTADO_PARTIDA_PRONTA,
    ESTADO_LUTA, ESTADO_PAUSA, ESTADO_RESULTADO, ESTADO_TOTAL
} IdEstado;

typedef enum { FACIL, NORMAL, DIFICIL, DIFICULDADE_TOTAL } Dificuldade;
typedef enum { HORNET, RYU, CHUN_LI, KNIGHT, PERSONAGEM_TOTAL } Personagem;
typedef enum {
    TEMPLO, DRAGAO, ESPACO, CASTELO_POR_DO_SOL, SALAO_AZUL,
    ARENA_TOTAL
} Arena;

/* Escolhas feitas antes de comecar a luta. */
typedef struct {
    Personagem personagem[2];
    Arena arena;
    Dificuldade dificuldade;
} DadosPartida;

/* Cada lutador guarda movimento, vida e os tempos de seus golpes. */
typedef struct {
    float x, y, vy;
    int vida, energia, olhando, andando, ataque_ms, acertou;
    int defendendo; /* S ou seta para baixo, no chao e livre para agir. */
    int especial_defendido; /* Um especial cobra a defesa uma unica vez. */
    int janela_contra_ms; /* Tempo para o rival responder a um slash que errou. */
    int especial, especial_ms, acertou_especial, retorno;
    float projetil_x, projetil_y;
    int dano_aplicado, duracao_dano, tempo_dano;
    int hadouken_voando;
    int stun_ms, sofreu_dano, ultimo_especial;
} Lutador;

/* O relogio e o resultado pertencem ao round inteiro. */
typedef struct {
    Lutador lutador[2];
    unsigned passos_do_quadro; /* Contador de passos fisicos para o terminal. */
    unsigned restante_ms, acumulado_ms, relogio_ms, pausa_item;
    int vencedor, final, perfect;
    int tremor_impacto_ms;
    Entrada pulsos;
} Luta;

typedef struct {
    IdEstado estado;
    uint32_t tempo_estado_ms;
    unsigned item_menu;
    Dificuldade dificuldade_em_edicao;
    int confirmado[2];
    int sair;
    DadosPartida partida;
    Luta luta;
} Jogo;

enum {
    INTRO_TOTAL_MS = 9000,
    INTRO_LETRAS_MS = 2600,
    INTRO_INTERVALO_LETRA_MS = 210,
    INTRO_ESCURECER_MS = 8200
};

void luta_iniciar(Jogo *j);
void luta_atualizar(Jogo *j, const Entrada *e, uint32_t ms);

void jogo_iniciar(Jogo *jogo);
void jogo_transicionar(Jogo *jogo, IdEstado novo);
void jogo_atualizar(Jogo *jogo, const Entrada *entrada, uint32_t decorrido_ms);
/* 1000 = 1x, 1600 = 1,6x, 5600 = 5,6x; aplicado ao movimento horizontal. */
unsigned jogo_velocidade_mil(Dificuldade dificuldade);
unsigned jogo_letras_intro(uint32_t tempo_ms);
const char *jogo_nome_estado(IdEstado estado);
const char *jogo_nome_personagem(Personagem personagem);
const char *jogo_nome_arena(Arena arena);
const char *jogo_nome_dificuldade(Dificuldade dificuldade);

#endif
