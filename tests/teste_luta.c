#include "jogo.h"
#include "grafico.h"
#include <assert.h>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
void luta_montar(const Jogo *,Cena *);
static Entrada e;
static void tick(Jogo *j,unsigned n){while(n--){jogo_atualizar(j,&e,10);entrada_novo_quadro(&e);}}
static void start(Jogo *j,int tipo){jogo_iniciar(j);j->partida.personagem[0]=tipo;luta_iniciar(j);entrada_iniciar(&e);j->luta.lutador[0].x=70;j->luta.lutador[1].x=130;}
/* Conta o tempo a partir do desaparecimento do slash. A primeira colisao
 * acontece no passo do clique, inclusive no limite final da janela. */
static void testar_janela_contra(int atacante, int atraso_ms, int acertou, int ganho)
{
    Jogo j;
    unsigned botoes[] = {KEY_SPACE, KEY_KPENTER};
    start(&j, HORNET);
    Lutador *quem_errou = &j.luta.lutador[1-atacante];
    Lutador *resposta = &j.luta.lutador[atacante];
    quem_errou->x = 160;
    resposta->x = acertou ? 208 : 240;
    e.pressionada[botoes[1-atacante]] = 1;
    tick(&j, 30);
    assert(quem_errou->acertou == acertou && !quem_errou->janela_contra_ms);
    tick(&j, atraso_ms / 10);
    resposta->x = 208;
    e.pressionada[botoes[atacante]] = 1;
    tick(&j, 1);
    assert(resposta->energia == ganho && quem_errou->vida == 9600);
}
/* Troca a direcao enquanto o mesmo slash continua ativo, com cada teclado. */
static void testar_controle_aereo(int jogador)
{
    static const unsigned pulo[] = {KEY_W, KEY_UP}, ataque[] = {KEY_SPACE, KEY_KPENTER};
    static const unsigned esquerda[] = {KEY_A, KEY_LEFT}, direita[] = {KEY_D, KEY_RIGHT};
    Jogo j;
    start(&j,HORNET);
    Lutador *a = &j.luta.lutador[jogador];
    a->x = 128;
    j.luta.lutador[1-jogador].x = 250;
    e.pressionada[pulo[jogador]] = 1;
    tick(&j,15);
    e.pressionada[ataque[jogador]] = 1;
    tick(&j,1);
    float origem = a->x;
    e.segurada[direita[jogador]] = 1;
    tick(&j,5);
    float avancou = a->x;
    assert(avancou > origem && a->ataque_ms > 60);
    e.segurada[direita[jogador]] = 0;
    tick(&j,2);
    assert(a->x == avancou);
    e.segurada[esquerda[jogador]] = 1;
    tick(&j,10);
    assert(a->x < origem && a->y < 152 && a->ataque_ms > 60 && a->olhando == 1);

    /* Um ataque perto do pouso continua com a recuperacao normal no chao. */
    e.segurada[esquerda[jogador]] = 0;
    tick(&j,76);
    assert(a->vy > 0 && a->y < 152 && !a->ataque_ms);
    e.pressionada[ataque[jogador]] = 1;
    e.segurada[direita[jogador]] = 1;
    for (int t=0; t<30 && a->y<152; t++) tick(&j,1);
    assert(a->y==152 && a->ataque_ms>0);
    float pouso = a->x;
    tick(&j,2);
    assert(a->x==pouso && a->ataque_ms>0);

    for (int tipo=0; tipo<PERSONAGEM_TOTAL; tipo++) {
        start(&j,HORNET);
        j.partida.personagem[jogador] = (Personagem)tipo;
        a->x=128; a->energia=100;
        j.luta.lutador[1-jogador].x=250;
        e.pressionada[pulo[jogador]]=1; tick(&j,15);
        e.pressionada[ataque[jogador]]=1; tick(&j,1);
        e.segurada[esquerda[jogador]]=1; tick(&j,8);
        assert(a->especial && a->y<152 && a->x==128);
    }
}
/* Conta o segundo desde a colisao, com a Hornet em qualquer lado da arena. */
static void testar_paralisia_hornet(int jogador, int longe)
{
    static const unsigned ataque[] = {KEY_SPACE, KEY_KPENTER};
    static const unsigned pulo[] = {KEY_W, KEY_UP};
    static const unsigned esquerda[] = {KEY_A, KEY_LEFT};
    static const unsigned direita[] = {KEY_D, KEY_RIGHT};
    Jogo j;
    start(&j, HORNET);
    j.partida.personagem[jogador] = HORNET;
    Lutador *hornet = &j.luta.lutador[jogador];
    Lutador *alvo = &j.luta.lutador[1-jogador];
    hornet->x = jogador ? 256 : 0;
    alvo->x = jogador ? (longe ? 0 : 196) : (longe ? 256 : 60);
    hornet->energia = 100;
    e.pressionada[ataque[jogador]] = 1;
    for (int i=0; i<200 && !hornet->acertou_especial; ++i) tick(&j,1);
    assert(hornet->acertou_especial && alvo->stun_ms == 1000);
    e.segurada[jogador ? esquerda[1-jogador] : direita[1-jogador]] = 1;
    for (int i=0; i<100; ++i) {
        e.pressionada[ataque[1-jogador]] = 1;
        e.pressionada[pulo[1-jogador]] = 1;
        tick(&j,1);
        assert(alvo->stun_ms == 990 - i*10 && !alvo->ataque_ms && !alvo->andando);
        assert(alvo->y == 152);
    }
    assert(!hornet->especial && alvo->vida == 9200);
    e.pressionada[pulo[1-jogador]] = e.pressionada[ataque[1-jogador]] = 1;
    tick(&j,1);
    assert(alvo->andando && alvo->y < 152 && alvo->ataque_ms);
}
int main(void){Jogo j;Cena c;int tipo;
for (int p=0; p<2; ++p) {
    testar_paralisia_hornet(p, 0);
    testar_paralisia_hornet(p, 1);
    testar_controle_aereo(p);
    testar_janela_contra(p, 0, 0, 18);
    testar_janela_contra(p, 200, 0, 18);
    testar_janela_contra(p, 240, 0, 18);
    testar_janela_contra(p, 250, 0, 10);
    testar_janela_contra(p, 200, 1, 10);
}
/* Uma agulha que passa acima do alvo volta sem causar paralisia. */
start(&j,HORNET);
j.luta.lutador[0].y=48;
j.luta.lutador[0].energia=100;
e.pressionada[KEY_SPACE]=1;
for(int i=0;i<400;i++) {
    tick(&j,1);
    assert(!j.luta.lutador[1].stun_ms && j.luta.lutador[1].vida==10000);
}
assert(!j.luta.lutador[0].especial);
for(tipo=0;tipo<4;tipo++){
 start(&j,tipo);if(tipo==CHUN_LI) j.luta.lutador[1].x=102;j.luta.lutador[0].energia=100;e.pressionada[KEY_SPACE]=1;tick(&j,1);
 assert(j.luta.lutador[0].especial);tick(&j,500);
 assert(j.luta.lutador[1].vida==9200);assert(!j.luta.lutador[0].especial);
 if(tipo==KNIGHT)assert(j.luta.lutador[1].x==256);
 luta_montar(&j,&c);assert(!c.excedeu);
}
start(&j,RYU);e.pressionada[KEY_SPACE]=1;e.segurada[KEY_SPACE]=1;tick(&j,150);assert(j.luta.lutador[1].vida==9600);assert(j.luta.lutador[0].energia==10);
e.pressionada[KEY_ESC]=1;tick(&j,1);assert(j.estado==ESTADO_PAUSA);unsigned tempo=j.luta.restante_ms;tick(&j,200);assert(j.luta.restante_ms==tempo);e.pressionada[KEY_ESC]=1;tick(&j,1);assert(j.estado==ESTADO_LUTA);
start(&j,HORNET);e.pressionada[KEY_W]=1;tick(&j,1);assert(j.luta.lutador[0].y<152);tick(&j,200);assert(j.luta.lutador[0].y==152);
start(&j,KNIGHT);j.luta.restante_ms=10;tick(&j,1);assert(j.estado==ESTADO_RESULTADO&&j.luta.final==0);tick(&j,500);assert(j.estado==ESTADO_RESULTADO);e.pressionada[KEY_ESC]=1;tick(&j,1);assert(j.estado==ESTADO_MENU);
start(&j,KNIGHT);j.luta.lutador[1].vida=400;j.luta.lutador[0].energia=100;j.luta.lutador[0].sofreu_dano=1;e.pressionada[KEY_SPACE]=1;tick(&j,500);assert(j.estado==ESTADO_RESULTADO&&j.luta.final==2);
start(&j,RYU);j.luta.lutador[1].vida=400;e.pressionada[KEY_SPACE]=1;tick(&j,1);assert(j.estado==ESTADO_RESULTADO&&j.luta.final==3);
start(&j,RYU);e.pressionada[KEY_SPACE]=1;jogo_atualizar(&j,&e,1);entrada_novo_quadro(&e);jogo_atualizar(&j,&e,9);assert(j.luta.lutador[1].vida==9600);
/* Escolha nas opcoes persiste ao sair com ESC; velocidade medida em 500 ms. */
{float dist[3];int nivel;
 for(nivel=0;nivel<3;nivel++){
  start(&j,HORNET);j.partida.dificuldade=FACIL;jogo_transicionar(&j,ESTADO_OPCOES);
  for(int k=0;k<nivel;k++){e.pressionada[KEY_S]=1;jogo_atualizar(&j,&e,10);entrada_novo_quadro(&e);}
  e.pressionada[KEY_ESC]=1;jogo_atualizar(&j,&e,10);entrada_novo_quadro(&e);
  assert(j.partida.dificuldade==(Dificuldade)nivel);luta_iniciar(&j);
  e.segurada[KEY_D]=1;tick(&j,50);dist[nivel]=j.luta.lutador[0].x-32;entrada_iniciar(&e);
 }
 assert(dist[0]>34 && dist[0]<36);assert(dist[1]>55 && dist[1]<57);assert(dist[2]>195 && dist[2]<197);
}
start(&j,HORNET);e.pressionada[KEY_W]=1;
{float topo=152;for(int k=0;k<150;k++){tick(&j,1);if(j.luta.lutador[0].y<topo)topo=j.luta.lutador[0].y;}
 assert(152-topo>95 && 152-topo<100);assert(j.luta.lutador[0].y==152);}
start(&j,HORNET);jogo_atualizar(&j,&e,1500);assert(j.luta.restante_ms==97500);
luta_montar(&j,&c);assert(c.poligonos[2].altura==20);assert(c.poligonos[5].altura==20);
start(&j,HORNET);
for(int k=0;k<10;k++){e.pressionada[KEY_SPACE]=1;tick(&j,40);}
assert(j.luta.lutador[0].energia==100);assert(j.luta.lutador[1].vida==6000);
start(&j,HORNET);luta_montar(&j,&c);
assert(c.sprites[c.usados-1].imagem==96 && c.sprites[c.usados-2].imagem==96);
j.luta.relogio_ms=500;luta_montar(&j,&c);assert(c.sprites[0].imagem==97);assert(c.sprites[1].imagem==100);
for(unsigned d=0;d<10;d++){j.luta.restante_ms=d*1000;luta_montar(&j,&c);assert(c.sprites[c.usados-1].imagem==87+d);}
/* Partida inteira por teclado. P1 pune golpes errados e prepara o KO especial. */
{
    jogo_iniciar(&j);
    j.partida.personagem[0] = RYU;
    luta_iniciar(&j);
    entrada_iniciar(&e);
    for (int carga = 0; carga < 3; ++carga) {
        int normais = carga == 2 ? 7 : 6;
        for (int golpe = 0; golpe < normais; ++golpe) {
            Lutador *p1 = &j.luta.lutador[0];
            for (int t=0; p1->x < 159 && t<250; ++t) { e.segurada[KEY_D]=1; tick(&j,1); }
            e.segurada[KEY_D]=0;
            for (int t=0; p1->x > 160 && t<250; ++t) { e.segurada[KEY_A]=1; tick(&j,1); }
            assert(p1->x >= 158 && p1->x <= 160);
            e.segurada[KEY_A]=0;
            if (carga != 2 || golpe < 4) {
                e.pressionada[KEY_KPENTER]=1;
                tick(&j,30); /* Slash de P2 passou no vazio. */
            }
            e.segurada[KEY_D]=1; tick(&j,5); e.segurada[KEY_D]=0;
            e.pressionada[KEY_SPACE]=1; tick(&j,37);
        }
        assert(j.luta.lutador[0].energia==100);
        e.pressionada[KEY_SPACE]=1; tick(&j,210);
    }
    assert(j.estado==ESTADO_RESULTADO && j.luta.final==2 && j.luta.perfect);
}
/* No erro, Ryu aguarda o projetil chegar a borda. */
start(&j,RYU);
Lutador *ryu = &j.luta.lutador[0], *alvo = &j.luta.lutador[1];
ryu->energia=100; ryu->y=50;
e.pressionada[KEY_SPACE]=1; tick(&j,20);
e.segurada[KEY_D]=1;
for (int n=0; n<160 && ryu->hadouken_voando; ++n) {
    assert(ryu->especial);
    tick(&j,1);
    assert(ryu->x==70 && !j.luta.tremor_impacto_ms);
}
assert(ryu->projetil_x>=256 && !ryu->especial && !ryu->hadouken_voando);
assert(alvo->vida==10000 && !alvo->stun_ms);
tick(&j,1); assert(ryu->x>70);

/* No acerto, Ryu pode andar e atacar ja no proximo passo. */
start(&j,RYU); ryu->energia=100; e.pressionada[KEY_SPACE]=1;
tick(&j,19); assert(alvo->vida==10000 && !j.luta.tremor_impacto_ms);
for(int n=0;n<50 && alvo->vida==10000;n++) tick(&j,1);
assert(alvo->vida==9200 && alvo->stun_ms==1000);
assert(j.luta.tremor_impacto_ms==200 && !ryu->especial && !ryu->hadouken_voando);
e.segurada[KEY_D]=1; e.segurada[KEY_RIGHT]=1;
e.pressionada[KEY_SPACE]=1; e.pressionada[KEY_KPENTER]=1; tick(&j,1);
assert(ryu->x>70 && ryu->ataque_ms>0 && alvo->vida==8800);
assert(alvo->x==130 && !alvo->ataque_ms && alvo->stun_ms==990);
tick(&j,19); assert(!j.luta.tremor_impacto_ms);
tick(&j,79); assert(alvo->x==130 && alvo->stun_ms==10);
tick(&j,1); assert(alvo->x==130 && !alvo->stun_ms);
e.pressionada[KEY_KPENTER]=1; tick(&j,1);
assert(alvo->x>130 && alvo->ataque_ms>0);
/* Fora do alcance do pe, tres segundos de chutes nao capturam o adversario. */
start(&j,CHUN_LI);j.luta.lutador[0].energia=100;e.pressionada[KEY_SPACE]=1;
tick(&j,301);assert(j.luta.lutador[1].vida==10000);
start(&j,HORNET);e.pressionada[KEY_W]=1;e.pressionada[KEY_SPACE]=1;tick(&j,1);
assert(j.luta.lutador[0].energia==14);
/* Testa o alcance do arco nos dois sentidos, inclusive quando passa da borda. */
for (int lado=-1; lado<=1; lado+=2) {
    for (int perto=0; perto<=1; perto++) {
        start(&j,HORNET);
        j.luta.lutador[0].x=128;
        j.luta.lutador[1].x=128 + lado*(perto ? 60 : 68);
        e.pressionada[KEY_SPACE]=1;
        tick(&j,1);
        assert(j.luta.lutador[1].vida == (perto ? 9600 : 10000));
    }
    start(&j,HORNET);
    j.luta.lutador[0].x = lado<0 ? 16 : 240;
    j.luta.lutador[1].x = lado<0 ? 0 : 256;
    e.pressionada[KEY_SPACE]=1; tick(&j,1);
    luta_montar(&j,&c);
    assert(!c.excedeu && j.luta.lutador[1].vida==9600);
    unsigned arcos = 0;
    for (unsigned i = 0; i < c.usados; ++i) {
        const SpriteCena *s = &c.sprites[i];
        assert(s->imagem != MIF_BRILHO);
        if (s->imagem == 59) {
            ++arcos;
            assert(s->escala == 4 && s->espelhado_h == (unsigned)(lado < 0));
            assert(s->x == (lado < 0 ? 0 : 272));
        }
    }
    assert(arcos == 1);
}
/* O alvo entra durante o recolhimento. So o proximo chute o captura. */
start(&j,CHUN_LI);
j.luta.lutador[0].energia=100; e.pressionada[KEY_SPACE]=1;
tick(&j,10);
j.luta.lutador[1].x=102;
tick(&j,9);
assert(!j.luta.lutador[0].acertou_especial);
tick(&j,1);
assert(j.luta.lutador[0].acertou_especial);
/* Exercita de fato a thread com eventos de um pipe nao bloqueante. */
{int f[2];struct input_event ev={0};struct timespec t={0,60000000};Entrada out;
 assert(pipe(f)==0);fcntl(f[0],F_SETFL,O_NONBLOCK);assert(entrada_thread_iniciar(f[0])==0);
 ev.type=EV_KEY;ev.code=KEY_KPENTER;ev.value=1;assert(write(f[1],&ev,sizeof(ev))==sizeof(ev));
 ev.value=2;assert(write(f[1],&ev,sizeof(ev))==sizeof(ev));ev.value=0;assert(write(f[1],&ev,sizeof(ev))==sizeof(ev));nanosleep(&t,0);
 assert(entrada_thread_copiar(&out)==0);assert(out.pressionada[KEY_KPENTER]&&!out.segurada[KEY_KPENTER]);assert(entrada_thread_copiar(&out)==0&&!out.pressionada[KEY_KPENTER]);entrada_thread_encerrar();close(f[0]);close(f[1]);}
puts("OK: especiais, dano, clique, pausa, pulo, resultados, pulsos e thread.");return 0;}
