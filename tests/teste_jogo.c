#include "entrada.h"
#include "grafico.h"
#include "jogo.h"
#include "telas.h"
#include "gpu_mock.h"

#include <assert.h>
#include <stdio.h>

static void evento(Entrada *e, unsigned tecla, int valor)
{
    struct input_event ev = {0};
    ev.type = EV_KEY;
    ev.code = (unsigned short)tecla;
    ev.value = valor;
    entrada_evento(e, &ev);
}

static void tocar(Jogo *j, Entrada *e, unsigned tecla)
{
    entrada_novo_quadro(e);
    evento(e, tecla, 1);
    jogo_atualizar(j, e, 16);
    evento(e, tecla, 0);
    entrada_novo_quadro(e);
}

static unsigned maximo_sprites;
static void conferir_cena(const Jogo *j)
{
    Cena c;
    unsigned i, antes;
    telas_montar(j, &c);
    assert(!c.excedeu && c.usados <= MAX_SPRITES);
    if (c.usados > maximo_sprites) maximo_sprites = c.usados;
    for (i = 0; i < c.usados; ++i) {
        const SpriteCena *s = &c.sprites[i];
        assert(s->imagem <= 94 && s->x >= 0 && s->y >= 0);
        if (s->imagem >= MIF_LETRA_A) {
            assert(s->x + (int)(16 * s->escala) <= TELA_LARGURA);
            assert(s->y + (int)(16 * s->escala) <= TELA_ALTURA);
        }
    }
    grafico_apresentar(&c);
    for (i = 0; i < c.usados; ++i) {
        assert(mock_visivel(i));
        assert(mock_imagem(i) == c.sprites[i].imagem);
        assert(mock_escala(i) == (c.sprites[i].escala == 4 ? 0u : c.sprites[i].escala));
    }
    for (; i < 64; ++i) assert(!mock_visivel(i));
    antes = mock_comandos;
    grafico_apresentar(&c);
    assert(mock_comandos == antes); /* Cena parada nao satura a FIFO. */
}

int main(void)
{
    Jogo j;
    Entrada e;
    unsigned a, b, confirmados, t;
    assert(grafico_iniciar() == 0);
    jogo_iniciar(&j);
    entrada_iniciar(&e);

    /* A abertura so termina pelo tempo, mesmo com teclas pressionadas. */
    evento(&e, KEY_SPACE, 1);
    evento(&e, KEY_ENTER, 1);
    evento(&e, KEY_ESC, 1);
    jogo_atualizar(&j, &e, 8999);
    assert(j.estado == ESTADO_INTRO && !j.sair);
    entrada_novo_quadro(&e);
    jogo_atualizar(&j, &e, 1);
    assert(j.estado == ESTADO_MENU);
    evento(&e, KEY_SPACE, 2);
    jogo_atualizar(&j, &e, 16);
    assert(j.estado == ESTADO_MENU); /* Segurar nao inicia sozinho. */
    entrada_iniciar(&e);
    assert(jogo_letras_intro(2599) == 0);
    assert(jogo_letras_intro(2600) == 1);
    assert(jogo_letras_intro(5330) == 14);

    tocar(&j, &e, KEY_S);
    tocar(&j, &e, KEY_SPACE);
    assert(j.estado == ESTADO_OPCOES);
    tocar(&j, &e, KEY_S);
    assert(j.dificuldade_em_edicao == DIFICIL);
    tocar(&j, &e, KEY_ESC);
    assert(j.partida.dificuldade == NORMAL); /* ESC cancela a edicao. */
    tocar(&j, &e, KEY_SPACE);
    tocar(&j, &e, KEY_S);
    tocar(&j, &e, KEY_SPACE);
    assert(j.estado == ESTADO_MENU && j.partida.dificuldade == DIFICIL);
    assert(jogo_velocidade_mil(DIFICIL) == 2000);
    tocar(&j, &e, KEY_W);
    entrada_novo_quadro(&e);
    evento(&e, KEY_SPACE, 1);
    jogo_atualizar(&j, &e, 16);
    assert(j.estado == ESTADO_PERSONAGENS && !j.confirmado[0]);
    entrada_novo_quadro(&e);
    evento(&e, KEY_SPACE, 2);
    jogo_atualizar(&j, &e, 16);
    assert(!j.confirmado[0]);
    evento(&e, KEY_SPACE, 0);

    tocar(&j, &e, KEY_D);
    assert(j.partida.personagem[0] == RYU);
    tocar(&j, &e, KEY_SPACE);
    tocar(&j, &e, KEY_S);
    assert(j.confirmado[0] && j.partida.personagem[0] == RYU);
    assert(j.estado == ESTADO_PERSONAGENS); /* So o P1 confirmou. */
    tocar(&j, &e, KEY_UP);
    assert(j.partida.personagem[1] == RYU); /* Mesmos personagens sao permitidos. */
    tocar(&j, &e, KEY_ENTER);
    assert(j.estado == ESTADO_ARENA);
    tocar(&j, &e, KEY_RIGHT);
    tocar(&j, &e, KEY_ENTER);
    assert(j.estado == ESTADO_ARENA && j.partida.arena == TEMPLO);
    tocar(&j, &e, KEY_D);
    assert(j.partida.arena == DRAGAO);
    tocar(&j, &e, KEY_ESC);
    assert(j.estado == ESTADO_PERSONAGENS && !j.confirmado[0] && !j.confirmado[1]);
    /* Duas confirmacoes no mesmo quadro tambem funcionam. */
    entrada_novo_quadro(&e);
    evento(&e, KEY_SPACE, 1);
    evento(&e, KEY_ENTER, 1);
    jogo_atualizar(&j, &e, 16);
    assert(j.estado == ESTADO_ARENA);
    entrada_iniciar(&e);
    tocar(&j, &e, KEY_SPACE);
    assert(j.estado == ESTADO_PARTIDA_PRONTA && j.partida.dificuldade == DIFICIL);
    assert(j.partida.personagem[0] == RYU && j.partida.personagem[1] == RYU);
    assert(j.partida.arena == DRAGAO);
    tocar(&j, &e, KEY_A);
    tocar(&j, &e, KEY_ENTER);
    assert(j.estado == ESTADO_PARTIDA_PRONTA); /* Nao ha luta/movimentacao. */
    tocar(&j, &e, KEY_ESC);
    assert(j.estado == ESTADO_MENU && j.partida.dificuldade == DIFICIL);

    /* Ordem inversa: P2 confirma primeiro e aguarda P1. */
    jogo_transicionar(&j, ESTADO_PERSONAGENS);
    tocar(&j, &e, KEY_ENTER);
    assert(j.estado == ESTADO_PERSONAGENS && j.confirmado[1] && !j.confirmado[0]);
    tocar(&j, &e, KEY_SPACE);
    assert(j.estado == ESTADO_ARENA);

    /* Revisa todas as combinacoes visuais, nao apenas a selecao padrao. */
    for (a = 0; a < ESTADO_TOTAL; ++a) {
        j.estado = (IdEstado)a;
        conferir_cena(&j);
    }
    j.estado = ESTADO_PERSONAGENS;
    for (a = 0; a < PERSONAGEM_TOTAL; ++a)
        for (b = 0; b < PERSONAGEM_TOTAL; ++b)
            for (confirmados = 0; confirmados < 4; ++confirmados) {
                j.partida.personagem[0] = (Personagem)a;
                j.partida.personagem[1] = (Personagem)b;
                j.confirmado[0] = confirmados & 1;
                j.confirmado[1] = (confirmados >> 1) & 1;
                conferir_cena(&j);
            }
    j.estado = ESTADO_OPCOES;
    for (a = 0; a < DIFICULDADE_TOTAL; ++a) {
        j.dificuldade_em_edicao = (Dificuldade)a;
        conferir_cena(&j);
    }
    j.estado = ESTADO_ARENA;
    for (a = 0; a < ARENA_TOTAL; ++a) {
        j.partida.arena = (Arena)a;
        conferir_cena(&j);
    }
    j.estado = ESTADO_INTRO;
    for (t = 0; t < INTRO_TOTAL_MS; t += 17) {
        j.tempo_estado_ms = t;
        conferir_cena(&j);
    }
    printf("OK: fluxo, teclado, duas confirmacoes, opcoes, arenas e graficos. Maximo: %u/64 sprites.\n", maximo_sprites);
    grafico_finalizar();
    return 0;
}
