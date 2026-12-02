/* Controla as transicoes entre abertura, menus e partida. */
#include "jogo.h"

#include <string.h>

typedef void (*AtualizarEstado)(Jogo *, const Entrada *);

static int confirmar_menu(const Entrada *e)
{
    return entrada_tecla(e, KEY_SPACE) || entrada_tecla(e, KEY_KPENTER);
}

static int subir(const Entrada *e)
{
    return entrada_tecla(e, KEY_W) || entrada_tecla(e, KEY_UP);
}

static int descer(const Entrada *e)
{
    return entrada_tecla(e, KEY_S) || entrada_tecla(e, KEY_DOWN);
}

static void atualizar_intro(Jogo *j, const Entrada *e)
{
    (void)e;
    /* Nem SPACE, ENTER ou ESC podem pular a abertura. */
    if (j->tempo_estado_ms >= INTRO_TOTAL_MS)
        jogo_transicionar(j, ESTADO_MENU);
}

static void atualizar_menu(Jogo *j, const Entrada *e)
{
    if (entrada_tecla(e, KEY_ESC)) {
        j->sair = 1;
        return;
    }
    if (subir(e) || descer(e))
        j->item_menu = 1u - j->item_menu;
    if (confirmar_menu(e))
        jogo_transicionar(j, j->item_menu == 0 ? ESTADO_PERSONAGENS : ESTADO_OPCOES);
}

/* A dificuldade escolhida aqui controla a caminhada dos dois jogadores. */
static void atualizar_opcoes(Jogo *j, const Entrada *e)
{
    int item = (int)j->dificuldade_em_edicao;
    if (entrada_tecla(e, KEY_ESC)) {
        jogo_transicionar(j, ESTADO_MENU);
        return;
    }
    if (subir(e) || entrada_tecla(e, KEY_A) || entrada_tecla(e, KEY_LEFT))
        item = (item + DIFICULDADE_TOTAL - 1) % DIFICULDADE_TOTAL;
    else if (descer(e) || entrada_tecla(e, KEY_D) || entrada_tecla(e, KEY_RIGHT))
        item = (item + 1) % DIFICULDADE_TOTAL;
    j->dificuldade_em_edicao = (Dificuldade)item;
    j->partida.dificuldade = j->dificuldade_em_edicao; /* Escolha vale tambem ao voltar com ESC. */
    if (confirmar_menu(e)) {
        j->partida.dificuldade = j->dificuldade_em_edicao;
        jogo_transicionar(j, ESTADO_MENU);
    }
}

/* Cada jogador navega ate confirmar seu personagem. */
static void atualizar_personagens(Jogo *j, const Entrada *e)
{
    static const unsigned teclas[2][5] = {
        {KEY_W, KEY_S, KEY_A, KEY_D, KEY_SPACE},
        {KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_KPENTER}
    };
    unsigned p;
    if (entrada_tecla(e, KEY_ESC)) {
        jogo_transicionar(j, ESTADO_MENU);
        return;
    }
    for (p = 0; p < 2; ++p) {
        int id = (int)j->partida.personagem[p];
        if (j->confirmado[p])
            continue;
        if (entrada_tecla(e, teclas[p][0]) || entrada_tecla(e, teclas[p][1]))
            id ^= 2; /* grade 2x2: troca linha */
        if (entrada_tecla(e, teclas[p][2]) || entrada_tecla(e, teclas[p][3]))
            id ^= 1; /* grade 2x2: troca coluna */
        j->partida.personagem[p] = (Personagem)id;
        if (entrada_tecla(e, teclas[p][4]))
            j->confirmado[p] = 1;
    }
    if (j->confirmado[0] && j->confirmado[1])
        jogo_transicionar(j, ESTADO_ARENA);
}

static void atualizar_arena(Jogo *j, const Entrada *e)
{
    int arena = (int)j->partida.arena;
    if (entrada_tecla(e, KEY_ESC)) {
        jogo_transicionar(j, ESTADO_PERSONAGENS);
        return;
    }
    /* Esta tela pertence apenas ao jogador 1. */
    if (entrada_tecla(e, KEY_A) || entrada_tecla(e, KEY_W))
        arena = (arena + ARENA_TOTAL - 1) % ARENA_TOTAL;
    else if (entrada_tecla(e, KEY_D) || entrada_tecla(e, KEY_S))
        arena = (arena + 1) % ARENA_TOTAL;
    j->partida.arena = (Arena)arena;
    if (entrada_tecla(e, KEY_SPACE))
        luta_iniciar(j);
}

static void atualizar_pronta(Jogo *j, const Entrada *e)
{
    if (entrada_tecla(e, KEY_ESC))
        jogo_transicionar(j, ESTADO_MENU);
}

static const AtualizarEstado estados[ESTADO_TOTAL] = {
    atualizar_intro, atualizar_menu, atualizar_opcoes,
    atualizar_personagens, atualizar_arena, atualizar_pronta
};

void jogo_iniciar(Jogo *j)
{
    memset(j, 0, sizeof(*j));
    j->estado = ESTADO_INTRO;
    j->partida.personagem[0] = HORNET;
    j->partida.personagem[1] = KNIGHT;
    j->partida.dificuldade = NORMAL;
    j->partida.arena = TEMPLO;
}

/* Ao entrar em outra tela, zera o tempo usado pelas animacoes daquele estado. */
void jogo_transicionar(Jogo *j, IdEstado novo)
{
    if ((unsigned)novo >= ESTADO_TOTAL || novo == j->estado)
        return;
    j->estado = novo;
    j->tempo_estado_ms = 0;
    if (novo == ESTADO_OPCOES)
        j->dificuldade_em_edicao = j->partida.dificuldade;
    if (novo == ESTADO_PERSONAGENS) {
        j->confirmado[0] = 0;
        j->confirmado[1] = 0;
    }
}

void jogo_atualizar(Jogo *j, const Entrada *e, uint32_t decorrido_ms)
{
    if (j->estado == ESTADO_LUTA || j->estado == ESTADO_PAUSA || j->estado == ESTADO_RESULTADO) {
        luta_atualizar(j, e, decorrido_ms);
        return;
    }
    if (UINT32_MAX - j->tempo_estado_ms < decorrido_ms)
        j->tempo_estado_ms = UINT32_MAX;
    else
        j->tempo_estado_ms += decorrido_ms;
    if ((unsigned)j->estado < sizeof(estados) / sizeof(estados[0]))
        estados[j->estado](j, e);
}

unsigned jogo_velocidade_mil(Dificuldade dificuldade)
{
    static const unsigned velocidades[] = {1000, 1600, 5600};
    return (unsigned)dificuldade < DIFICULDADE_TOTAL ? velocidades[dificuldade] : 1600;
}

/* Calcula quantas letras do titulo ja devem aparecer. */
unsigned jogo_letras_intro(uint32_t tempo_ms)
{
    unsigned letras;
    if (tempo_ms < INTRO_LETRAS_MS)
        return 0;
    letras = 1u + (tempo_ms - INTRO_LETRAS_MS) / INTRO_INTERVALO_LETRA_MS;
    return letras > 14u ? 14u : letras;
}

const char *jogo_nome_estado(IdEstado estado)
{
    static const char *const nomes[] = {
        "INTRO", "MENU", "OPCOES", "PERSONAGENS", "ARENA", "PARTIDA PRONTA", "LUTA", "PAUSA", "RESULTADO"
    };
    return (unsigned)estado < ESTADO_TOTAL ? nomes[estado] : "INVALIDO";
}

const char *jogo_nome_personagem(Personagem personagem)
{
    static const char *const nomes[] = {"HORNET", "RYU", "CHUNLI", "KNIGHT"};
    return (unsigned)personagem < PERSONAGEM_TOTAL ? nomes[personagem] : "";
}

const char *jogo_nome_arena(Arena arena)
{
    static const char *const nomes[] = {
        "TEMPLO", "LUA", "ESPACO", "CASTELO", "CIDADE TORO"
    };
    return (unsigned)arena < ARENA_TOTAL ? nomes[arena] : "";
}

const char *jogo_nome_dificuldade(Dificuldade dificuldade)
{
    static const char *const nomes[] = {"FACIL", "NORMAL", "DIFICIL"};
    return (unsigned)dificuldade < DIFICULDADE_TOTAL ? nomes[dificuldade] : "";
}
