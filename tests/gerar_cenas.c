#include "grafico.h"
#include "jogo.h"
#include "telas.h"
#include "gpu_mock.h"
#include <assert.h>
#include <stdio.h>

static void salvar(const Jogo *j, const char *diretorio, const char *nome)
{
    Cena c;
    char caminho[512];
    telas_montar(j, &c);
    assert(!c.excedeu);
    grafico_apresentar(&c);
    snprintf(caminho, sizeof(caminho), "%s/%s.json", diretorio, nome);
    mock_salvar(caminho);
}

int main(int argc, char **argv)
{
    Jogo j;
    unsigned t;
    char nome[80];
    const char *dir = argc > 1 ? argv[1] : "../previas/dados";
    assert(grafico_iniciar() == 0);
    jogo_iniciar(&j);
    for (t = 0; t < INTRO_TOTAL_MS; t += 100) {
        j.tempo_estado_ms = t;
        if (t >= INTRO_ESCURECER_MS)
            grafico_escurecer_intro(1u + (t - INTRO_ESCURECER_MS) / 200u);
        snprintf(nome, sizeof(nome), "intro_%04u", t);
        salvar(&j, dir, nome);
    }
    jogo_transicionar(&j, ESTADO_MENU);
    salvar(&j, dir, "01_menu");
    jogo_transicionar(&j, ESTADO_OPCOES);
    salvar(&j, dir, "02_opcoes");
    jogo_transicionar(&j, ESTADO_PERSONAGENS);
    salvar(&j, dir, "03_personagens");
    j.confirmado[0] = 1;
    salvar(&j, dir, "04_p1_confirmado");
    jogo_transicionar(&j, ESTADO_ARENA);
    salvar(&j, dir, "05_arenas");
    jogo_transicionar(&j, ESTADO_PARTIDA_PRONTA);
    salvar(&j, dir, "06_partida_pronta");
    grafico_finalizar();
    return 0;
}
