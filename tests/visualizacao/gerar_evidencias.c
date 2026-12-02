/* Cenarios controlados: usa a logica original, com entradas programadas.
 * Os estados iniciais dos testes curtos sao preparados para isolar a regra.
 * A partida completa reproduz a sequencia de teste_luta.c, sem alterar vida/energia. */
#include "jogo.h"
#include "grafico.h"
#include "telas.h"
#include "gpu_mock.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static Entrada e;
static const char *dir, *nome;
static unsigned frame, passos;
static void salvar(Jogo *j){Cena c; char caminho[1024]; telas_montar(j,&c); assert(!c.excedeu); grafico_apresentar(&c); snprintf(caminho,sizeof caminho,"%s/%s_%05u.json",dir,nome,frame++); mock_salvar(caminho);}
static void tick(Jogo *j,unsigned n){while(n--){jogo_atualizar(j,&e,10);entrada_novo_quadro(&e);if(++passos%10==0)salvar(j);}}
static void iniciar(Jogo *j,const char *n,Personagem p,int perto){nome=n;frame=passos=0;jogo_iniciar(j);j->partida.personagem[0]=p;luta_iniciar(j);entrada_iniciar(&e);if(perto){j->luta.lutador[0].x=70;j->luta.lutador[1].x=130;}}
static void fim_cena(Jogo *j){salvar(j);tick(j,100);}
int main(int argc,char **argv){assert(argc==2);dir=argv[1];assert(grafico_iniciar()==0);Jogo j;
 iniciar(&j,"ataque",RYU,1);salvar(&j);tick(&j,40);e.pressionada[KEY_SPACE]=1;tick(&j,1);printf("Ataque normal: vida P2 = %.2f; energia P1 = %d (esperado 96 e 10)\n",j.luta.lutador[1].vida/100.0,j.luta.lutador[0].energia);assert(j.luta.lutador[1].vida==9600&&j.luta.lutador[0].energia==10);fim_cena(&j);
 iniciar(&j,"defesa",RYU,1);j.luta.lutador[0].x=100;j.luta.lutador[1].x=132;j.luta.lutador[1].energia=20;e.segurada[KEY_DOWN]=1;tick(&j,30);e.pressionada[KEY_SPACE]=1;tick(&j,40);printf("Defesa: vida P2 = %.2f; energia P2 = %d (esperado 100 e 10)\n",j.luta.lutador[1].vida/100.0,j.luta.lutador[1].energia);assert(j.luta.lutador[1].vida==10000&&j.luta.lutador[1].energia==10);fim_cena(&j);
 iniciar(&j,"salto",HORNET,0);salvar(&j);tick(&j,20);e.pressionada[KEY_W]=1;e.segurada[KEY_D]=1;float topo=152;for(int i=0;i<150;i++){tick(&j,1);if(j.luta.lutador[0].y<topo)topo=j.luta.lutador[0].y;if(i==49)e.segurada[KEY_D]=0;}printf("Salto: altura = %.2f px; Y final = %.2f (esperado 95-100 e 152)\n",152-topo,j.luta.lutador[0].y);assert(152-topo>95&&152-topo<100&&j.luta.lutador[0].y==152);fim_cena(&j);
 iniciar(&j,"pausa",KNIGHT,0);salvar(&j);e.segurada[KEY_D]=1;tick(&j,50);e.segurada[KEY_D]=0;e.pressionada[KEY_ESC]=1;tick(&j,1);assert(j.estado==ESTADO_PAUSA);unsigned tempo=j.luta.restante_ms;float x=j.luta.lutador[0].x;tick(&j,200);printf("Pausa: cronometro antes/depois = %u/%u ms\n",tempo,j.luta.restante_ms);assert(j.luta.restante_ms==tempo&&j.luta.lutador[0].x==x);e.pressionada[KEY_ESC]=1;tick(&j,1);assert(j.estado==ESTADO_LUTA);tick(&j,100);
 iniciar(&j,"vitoria",RYU,1);j.luta.lutador[0].vida=9600;j.luta.lutador[0].sofreu_dano=1;j.luta.lutador[1].vida=400;salvar(&j);tick(&j,40);e.pressionada[KEY_SPACE]=1;tick(&j,1);assert(j.estado==ESTADO_RESULTADO&&j.luta.final==1);puts("Vitoria: resultado normal confirmado.");fim_cena(&j);
 iniciar(&j,"perfect",RYU,1);j.luta.lutador[1].vida=400;salvar(&j);tick(&j,40);e.pressionada[KEY_SPACE]=1;tick(&j,1);assert(j.estado==ESTADO_RESULTADO&&j.luta.final==3);puts("Perfect: vencedor com 100 de vida e sem dano.");fim_cena(&j);
 iniciar(&j,"partida_completa",RYU,0);salvar(&j);
 for(int carga=0;carga<3;carga++){int normais=carga==2?7:6;for(int golpe=0;golpe<normais;golpe++){Lutador *p1=&j.luta.lutador[0];for(int t=0;p1->x<159&&t<250;++t){e.segurada[KEY_D]=1;tick(&j,1);}e.segurada[KEY_D]=0;for(int t=0;p1->x>160&&t<250;++t){e.segurada[KEY_A]=1;tick(&j,1);}assert(p1->x>=158&&p1->x<=160);e.segurada[KEY_A]=0;if(carga!=2||golpe<4){e.pressionada[KEY_KPENTER]=1;tick(&j,30);}e.segurada[KEY_D]=1;tick(&j,5);e.segurada[KEY_D]=0;e.pressionada[KEY_SPACE]=1;tick(&j,37);}assert(j.luta.lutador[0].energia==100);e.pressionada[KEY_SPACE]=1;tick(&j,210);}
 assert(j.estado==ESTADO_RESULTADO&&j.luta.final==2&&j.luta.perfect);printf("Partida completa: P1 = %.2f, P2 = %.2f, resultado LASQUINE + PERFECT, tempo restante = %u ms\n",j.luta.lutador[0].vida/100.0,j.luta.lutador[1].vida/100.0,j.luta.restante_ms);fim_cena(&j);puts("OK: todos os cenarios visuais passaram.");grafico_finalizar();return 0;}
