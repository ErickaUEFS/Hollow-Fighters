/* Usa os comandos normais da partida para testar guarda, quebra e resultado. */
#include "jogo.h"
#include "grafico.h"
#include "gpu_mock.h"
#include <assert.h>
#include <stdio.h>

static Entrada entrada;
static const unsigned atacar[] = {KEY_SPACE, KEY_KPENTER};
static const unsigned guardar[] = {KEY_S, KEY_DOWN};
static const unsigned pular[] = {KEY_W, KEY_UP};
static const unsigned direita[] = {KEY_D, KEY_RIGHT};

void luta_montar(const Jogo *j, Cena *c);

static void tick(Jogo *j, unsigned passos)
{
    while (passos--) {
        jogo_atualizar(j, &entrada, 10);
        entrada_novo_quadro(&entrada);
    }
}

static void preparar(Jogo *j, unsigned defensor, Personagem atacante)
{
    jogo_iniciar(j);
    j->partida.personagem[1-defensor] = atacante;
    j->partida.personagem[defensor] = (Personagem)((atacante+1)%PERSONAGEM_TOTAL);
    luta_iniciar(j);
    j->luta.lutador[0].x = 100;
    j->luta.lutador[1].x = 132;
    entrada_iniciar(&entrada);
}

/* O saldo exato paga o golpe inteiro. Saldo menor protege parte do especial. */
static void testar_especial(unsigned defensor, Personagem tipo, int energia)
{
    Jogo j;
    preparar(&j, defensor, tipo);
    Lutador *a = &j.luta.lutador[1-defensor], *b = &j.luta.lutador[defensor];
    float origem = b->x;
    int restante = energia < 20 ? 800-energia*40 : 0;
    int saldo = energia < 20 ? 0 : energia-20;
    a->energia = 100;
    b->energia = energia;
    entrada.segurada[guardar[defensor]] = 1;
    entrada.pressionada[atacar[1-defensor]] = 1;
    for (int i=0; i<200 && b->vida==10000 && b->energia==energia; ++i)
        tick(&j,1);
    assert(b->vida == 10000-restante && b->energia == saldo && b->x == origem);
    assert(b->stun_ms == (restante ? 1000 : 0));
    assert(!a->acertou_especial); /* A guarda impede a captura do especial. */

    if (restante) {
        entrada.segurada[direita[defensor]] = 1;
        for (int i=0; i<100; ++i) {
            entrada.pressionada[pular[defensor]] = 1;
            entrada.pressionada[atacar[defensor]] = 1;
            tick(&j,1);
            assert(!b->andando && !b->ataque_ms && b->x==origem && b->y==152);
            assert(b->stun_ms==990-i*10);
        }
        entrada.segurada[guardar[defensor]] = 0;
        entrada.pressionada[pular[defensor]] = 1;
        entrada.pressionada[atacar[defensor]] = 1;
        tick(&j,1);
        assert(b->andando && b->ataque_ms && b->y < 152);
        /* Afasta o atacante para observar o fim do especial sem novos contatos. */
        a->x = 250;
        entrada_iniciar(&entrada);
    }
    int energia_final = b->energia;
    tick(&j,400);
    assert(b->vida==10000-restante && b->energia==energia_final);
    assert(!a->especial);
}

/* Guarda parada, sprite 4x, cobranca unica e prioridade sobre ataque e pulo. */
static void testar_normal(unsigned defensor, Personagem tipo)
{
    Jogo j;
    Cena c;
    preparar(&j, defensor, tipo);
    Lutador *a = &j.luta.lutador[1-defensor], *b = &j.luta.lutador[defensor];
    b->energia = 20;
    float origem = b->x;
    entrada.segurada[guardar[defensor]] = 1;
    entrada.segurada[direita[defensor]] = 1;
    entrada.pressionada[pular[defensor]] = entrada.pressionada[atacar[defensor]] = 1;
    tick(&j,50);
    assert(b->defendendo && b->x == origem && b->y == 152);
    assert(!b->ataque_ms && b->energia == 20);
    luta_montar(&j,&c);
    grafico_apresentar(&c);
    assert(mock_imagem(defensor)==101u+j.partida.personagem[defensor]);
    assert(mock_escala(defensor)==0 && mock_visivel(defensor));
    for (int golpe=0; golpe<2; ++golpe) {
        entrada.pressionada[atacar[1-defensor]] = 1;
        tick(&j,40);
        assert(b->vida==10000 && b->energia==10*(1-golpe));
        assert(a->energia==0 && !b->sofreu_dano);
    }
    entrada.pressionada[atacar[1-defensor]] = 1;
    tick(&j,40);
    assert(b->vida==9600 && b->energia==0 && a->energia==10);

    /* Saldo abaixo de dez nao paga a defesa normal. */
    b->energia=9;
    entrada.pressionada[atacar[1-defensor]]=1;
    tick(&j,40);
    assert(b->vida==9200 && b->energia==9);

    /* Soltar a guarda permite mover e pular imediatamente. */
    entrada.segurada[guardar[defensor]]=0;
    entrada.pressionada[pular[defensor]]=1;
    tick(&j,1);
    assert(!b->defendendo && b->y<152 && b->x>origem);
    entrada.segurada[guardar[defensor]]=1;
    tick(&j,1);
    assert(!b->defendendo); /* A defesa e terrestre. */
}

static void testar_resultados(void)
{
    Jogo j;
    Cena c;
    for (int resultado=0; resultado<4; ++resultado) {
        preparar(&j,1,RYU);
        j.luta.lutador[0].energia = resultado==2 ? 100 : 0;
        j.luta.lutador[0].sofreu_dano = resultado==1;
        j.luta.lutador[1].vida = 400;
        if (resultado==0) {
            j.luta.lutador[1].vida=10000;
            j.luta.restante_ms=10;
        }
        entrada.segurada[KEY_SPACE]=entrada.pressionada[KEY_SPACE]=1;
        for(int i=0;i<200 && j.estado==ESTADO_LUTA;++i) tick(&j,1);
        assert(j.estado==ESTADO_RESULTADO && j.luta.final==resultado);
        tick(&j,2000);
        assert(j.estado==ESTADO_RESULTADO);
        entrada.pressionada[KEY_KPENTER]=entrada.pressionada[KEY_SPACE]=1;
        tick(&j,1);
        assert(j.estado==ESTADO_RESULTADO);
        luta_montar(&j,&c);
        assert(!c.excedeu);
        unsigned inicio=c.usados-11; /* ESC PARA MENU tem 11 letras. */
        assert(c.sprites[inicio].imagem==MIF_LETRA_A+'E'-'A');
        entrada.segurada[KEY_ESC]=0;
        tick(&j,1);
        entrada.segurada[KEY_ESC]=entrada.pressionada[KEY_ESC]=1;
        tick(&j,1);
        assert(j.estado==ESTADO_MENU);
        tick(&j,1);
        assert(j.estado==ESTADO_MENU);
    }
}

int main(void)
{
    static const int energias[]={0,1,9,10,19,20,21,100};
    assert(grafico_iniciar()==0);
    for (unsigned defensor=0;defensor<2;++defensor) {
        for (int tipo=0;tipo<PERSONAGEM_TOTAL;++tipo) {
            testar_normal(defensor,(Personagem)tipo);
            for (unsigned e=0;e<sizeof(energias)/sizeof(energias[0]);++e)
                testar_especial(defensor,(Personagem)tipo,energias[e]);
        }
    }
    testar_resultados();
    grafico_finalizar();
    puts("OK: guarda dos dois jogadores, quatro especiais, quebra e resultado por Esc.");
    return 0;
}
