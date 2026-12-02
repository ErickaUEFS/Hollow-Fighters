/* Desenha cada estado usando os IDs da ROM e as coordenadas da tela. */
#include "telas.h"
void luta_montar(const Jogo *, Cena *);

#include <math.h>
#include <stdio.h>

static const unsigned imagens_idle[PERSONAGEM_TOTAL][2] = {
    {0, 97},   /* Hornet */
    {12, 98},  /* Ryu */
    {24, 99},  /* Chun-Li */
    {36, 100}  /* Knight */
};
/* IDs dos icones 52..56; os fundos correspondentes sao 2, 3, 1, 4 e 5. */
static const unsigned backgrounds_arena[] = {2, 3, 1, 4, 5};
enum { BACKGROUND_MENU = 4 };

static void titulo(Cena *c, unsigned letras, int y)
{
    const char *h = "HOLLOW", *f = "FIGHTERS";
    cena_texto_parcial(c, h, (320 - (int)cena_largura_texto(h, 2)) / 2, y, 2, letras);
    if (letras > 6)
        cena_texto_parcial(c, f, (320 - (int)cena_largura_texto(f, 2)) / 2, y + 36, 2, letras - 6);
}

static void montar_intro(const Jogo *j, Cena *c)
{
    uint32_t t = j->tempo_estado_ms;
    unsigned n, letras = jogo_letras_intro(t);
    cena_iniciar(c, 0);
    cena_retangulo(c, 0, 0, 0, 320, 240, COR_INTRO);
    if (t >= INTRO_ESCURECER_MS)
        return; /* Fechamento com o fundo azul escurecendo; depois entra no menu. */
    if (t >= 600 && t < 2600) {
        float progresso = (float)(t - 600) / 2000.0f;
        int x = 304 - (int)(progresso * 330.0f);
        int y = 72 + (int)(sinf(progresso * 6.2831853f) * 12.0f);
        /* Rastro branco atras da estrela que cruza da direita para a esquerda. */
        for (n = 0; n < 18; ++n) {
            int sx = x + 20 + (int)n * 16;
            int sy = y + (int)(sinf((float)n * 1.4f + progresso * 10.0f) * 11.0f);
            if (((t / 90u + n) % 3u) != 0)
                cena_sprite(c, MIF_BRILHO, sx, sy, 1, 0);
        }
        cena_sprite(c, MIF_ESTRELA, x, y, 1, 0);
    } else if (t >= 2600 && t < 6500) {
        float progresso = (float)(t - 2600) / 3900.0f;
        for (n = 0; n < 20; ++n) {
            int origem_x = 6 + (int)n * 15;
            int origem_y = 72 + (int)(sinf((float)n * 1.2f) * 13.0f);
            int destino_x = 42 + (int)((n * 37u) % 224u);
            int destino_y = 106 + (int)(n % 2u) * 36;
            int x = origem_x + (int)((destino_x - origem_x) * progresso);
            int y = origem_y + (int)((destino_y - origem_y) * progresso);
            if (((t / 110u + n) % 4u) != 0)
                cena_sprite(c, MIF_BRILHO, x, y, 1, 0);
        }
    }
    titulo(c, letras, 104);
    if (t >= 6500)
        cena_sprite(c, MIF_ESTRELA, 144, 56, 2, 0);
}

/* A estrela acompanha a opcao selecionada pelo teclado. */
static void montar_menu(const Jogo *j, Cena *c)
{
    cena_iniciar(c, BACKGROUND_MENU);
    cena_retangulo(c, 0, 22, 14, 276, 94, COR_PAINEL);
    cena_retangulo(c, 2, 0, 214, 320, 26, COR_PAINEL);
    titulo(c, 14, 22);
    cena_retangulo(c, 1, 104, 118 + j->item_menu * 28, 116, 24, COR_PAINEL);
    cena_texto_central(c, "INICIAR", 122, 1);
    cena_texto_central(c, "OPCOES", 150, 1);
    cena_sprite(c, MIF_ESTRELA, 82, 122 + (int)j->item_menu * 28, 1, 0);
    cena_texto(c, "W S", 18, 220, 1);
    cena_texto(c, "ESPACO OK", 110, 220, 1);
    cena_texto(c, "ESC", 270, 220, 1);
}

static void montar_opcoes(const Jogo *j, Cena *c)
{
    unsigned i;
    char velocidade[16];
    cena_iniciar(c, BACKGROUND_MENU);
    cena_retangulo(c, 0, 34, 8, 252, 196, COR_PAINEL);
    cena_retangulo(c, 2, 0, 214, 320, 26, COR_PAINEL);
    cena_texto_central(c, "OPCOES", 18, 2);
    cena_texto_central(c, "DIFICULDADE", 62, 1);
    cena_retangulo(c, 1, 94, 88 + (unsigned)j->dificuldade_em_edicao * 26, 132, 24, COR_INTRO);
    for (i = 0; i < DIFICULDADE_TOTAL; ++i)
        cena_texto_central(c, jogo_nome_dificuldade((Dificuldade)i), 92 + (int)i * 26, 1);
    cena_sprite(c, MIF_ESTRELA, 72, 92 + (int)j->dificuldade_em_edicao * 26, 1, 0);
    snprintf(velocidade, sizeof(velocidade), "VEL %u", jogo_velocidade_mil(j->dificuldade_em_edicao) / 10u);
    cena_texto_central(c, velocidade, 174, 1);
    cena_texto(c, "ESPACO SALVA", 6, 220, 1);
    cena_texto(c, "ESC VOLTA", 192, 220, 1);
}

/* Os quatro retratos ficam em duas linhas e duas colunas. */
static void posicao_retrato(unsigned id, int *x, int *y)
{
    *x = 122 + (int)(id % 2u) * 44;
    *y = 72 + (int)(id / 2u) * 44;
}

static void montar_personagens(const Jogo *j, Cena *c)
{
    unsigned p, id;
    cena_iniciar(c, BACKGROUND_MENU);
    cena_retangulo(c, 0, 64, 8, 192, 28, COR_PAINEL);
    cena_retangulo(c, 1, 0, 38, 94, 174, COR_PAINEL);
    cena_retangulo(c, 2, 224, 38, 96, 174, COR_PAINEL);
    cena_retangulo(c, 3, 112, 62, 96, 98, COR_PAINEL);
    cena_retangulo(c, 6, 0, 214, 320, 26, COR_PAINEL);
    cena_texto_central(c, "PERSONAGENS", 14, 1);
    for (p = 0; p < 2; ++p) {
        int x, y;
        unsigned margem = p == 0 ? 3 : 6;
        unsigned cor = j->confirmado[p] ? COR_VERDE : (p == 0 ? COR_AMARELO : COR_AZUL);
        posicao_retrato(j->partida.personagem[p], &x, &y);
        /* P2 desenhado por baixo: se escolherem o mesmo, ambos ficam visiveis. */
        cena_retangulo(c, p == 0 ? 5 : 4, x - (int)margem, y - (int)margem,
                        32 + 2 * margem, 32 + 2 * margem, cor);
    }
    for (id = 0; id < PERSONAGEM_TOTAL; ++id) {
        int x, y;
        posicao_retrato(id, &x, &y);
        cena_sprite(c, MIF_RETRATO + id, x, y, 2, 0);
    }
    for (p = 0; p < 2; ++p) {
        const char *nome = jogo_nome_personagem(j->partida.personagem[p]);
        const char *ok = j->confirmado[p] ? "OK" : (p == 0 ? "ESPACO" : "NUMPAD");
        int centro = p == 0 ? 46 : 274;
        cena_texto(c, p == 0 ? "P1" : "P2", centro - 14, 44, 1);
        unsigned quadro_idle = (j->tempo_estado_ms / 500u) % 2u;
        cena_sprite(c, imagens_idle[j->partida.personagem[p]][quadro_idle],
                    p == 0 ? 12 : 244, 96, 4, p != 0);
        cena_texto(c, nome, centro - (int)cena_largura_texto(nome, 1) / 2, 172, 1);
        cena_texto(c, ok, centro - (int)cena_largura_texto(ok, 1) / 2, 196, 1);
    }
    cena_texto(c, "WASD", 18, 220, 1);
    cena_texto_central(c, "ESC MENU", 220, 1);
    cena_texto(c, "SETAS", 236, 220, 1);
}

/* Cada icone representa uma arena. O nome acompanha o cursor de P1. */
static void montar_arena(const Jogo *j, Cena *c)
{
    unsigned id;
    int x = 36 + (int)j->partida.arena * 54;
    cena_iniciar(c, BACKGROUND_MENU);
    cena_retangulo(c, 0, 58, 8, 204, 78, COR_PAINEL);
    cena_retangulo(c, 1, 40, 104, 240, 82, COR_PAINEL);
    cena_retangulo(c, 3, 0, 214, 320, 26, COR_PAINEL);
    cena_texto_central(c, "ARENAS", 18, 2);
    cena_texto_central(c, "JOGADOR 1", 64, 1);
    cena_retangulo(c, 2, x - 4, 108, 40, 40, COR_AMARELO);
    for (id = 0; id < ARENA_TOTAL; ++id)
        cena_sprite(c, MIF_ARENA + id, 36 + (int)id * 54, 112, 2, 0);
    cena_sprite(c, MIF_ESTRELA, x + 8, 88, 1, 0);
    cena_texto_central(c, jogo_nome_arena(j->partida.arena), 164, 1);
    cena_texto(c, "A D", 18, 220, 1);
    cena_texto(c, "ESPACO OK", 104, 220, 1);
    cena_texto(c, "ESC", 270, 220, 1);
}

static void montar_pronta(const Jogo *j, Cena *c)
{
    cena_iniciar(c, backgrounds_arena[j->partida.arena]);
    cena_retangulo(c, 0, 70, 12, 180, 28, COR_PAINEL);
    cena_retangulo(c, 1, 0, 214, 320, 26, COR_PAINEL);
    cena_texto_central(c, "PREPARADO", 18, 1);
    cena_texto(c, "P1", 40, 146, 1);
    cena_texto(c, "P2", 250, 146, 1);
    cena_sprite(c, imagens_idle[j->partida.personagem[0]][0], 28, 164, 4, 0);
    cena_sprite(c, imagens_idle[j->partida.personagem[1]][0], 228, 164, 4, 1);
    cena_texto_central(c, "ESC MENU", 220, 1);
}

void telas_montar(const Jogo *j, Cena *c)
{
    switch (j->estado) {
        case ESTADO_LUTA: case ESTADO_PAUSA: case ESTADO_RESULTADO: luta_montar(j, c); break;
        case ESTADO_INTRO: montar_intro(j, c); break;
        case ESTADO_MENU: montar_menu(j, c); break;
        case ESTADO_OPCOES: montar_opcoes(j, c); break;
        case ESTADO_PERSONAGENS: montar_personagens(j, c); break;
        case ESTADO_ARENA: montar_arena(j, c); break;
        case ESTADO_PARTIDA_PRONTA: montar_pronta(j, c); break;
        default: cena_iniciar(c, 0); break;
    }
}
