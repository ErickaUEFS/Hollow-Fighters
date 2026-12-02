/* Simula os dois lutadores e monta o quadro da arena. */
#include "jogo.h"
#include "grafico.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

/* Simulacao em passos de 10 ms. Vida em centesimos: normal 4, especial 8.
 * A energia depende de como o jogador acertou o golpe. */
enum { VIDA = 10000, NORMAL_DANO = 400, ESPECIAL_DANO = 800, CHAO = 152 };
enum { RECUPERACAO_NORMAL_MS = 60, JANELA_CONTRA_MS = 250, PARALISIA_PROJETIL_MS = 1000 };
enum { CUSTO_DEFESA_NORMAL = 10, CUSTO_DEFESA_ESPECIAL = 20 };
static const unsigned bases[] = {0,12,24,36};
static const unsigned idle2[] = {97,98,99,100};
static const unsigned fundos[] = {2,3,1,4,5};
static float limite(float x, float a, float b) { return x<a?a:(x>b?b:x); }
static int sobrepoe(float x,float y,float w,float h,const Lutador *b)
{
    /* Corpo menor que o quadro 64x64, descartando margens transparentes. */
    return x < b->x+52 && x+w > b->x+12 && y < b->y+62 && y+h > b->y+8;
}
/* Cada linha descreve os pixels visiveis do slash 59 na ROM 16x16. */
static const unsigned char inicio_arco[] = {0,6,6,7,8,8,8,9,9,8,8,7,7,6,6,0};
static const unsigned char largura_arco[] = {0,1,2,2,2,2,3,2,2,3,2,3,2,2,1,0};

/* Usa o mesmo arredondamento de quatro pixels aplicado pelo driver. */
static int origem_grade(float pos)
{
    return 4 * (int)floorf(pos / 4.0f);
}

static int origem_slash(const Lutador *a)
{
    /* A GPU recebe coordenadas sem sinal. Desenho e colisao usam a mesma origem. */
    int x = origem_grade(a->x) + 32 * a->olhando;
    return x < 0 ? 0 : x;
}

/* Na borda, o trecho fora da arena nao participa do golpe. */
static int arco_acerta(const Lutador *a, const Lutador *b)
{
    int linha;
    for (linha = 1; linha <= 14; ++linha) {
        int largura = largura_arco[linha];
        int coluna = inicio_arco[linha];
        if (a->olhando < 0) coluna = 16 - coluna - largura;
        int x = origem_slash(a) + 4 * coluna;
        int fim_x = (int)limite(x + 4 * largura, 0, 320);
        x = (int)limite(x, 0, 320);
        if (fim_x > x && sobrepoe(x, origem_grade(a->y) + 4*linha, fim_x-x, 4, b))
            return 1;
    }
    return 0;
}

static void desenhar_slash(Cena *c, const Lutador *a)
{
    cena_sprite(c, 59, origem_slash(a), origem_grade(a->y), 4, a->olhando < 0);
}

/* Pe alto, perna recolhida e chute horizontal usam o relogio do especial. */
static unsigned chute_chun(const Lutador *a)
{
    static const unsigned imagens[] = {32, 33, 35, 33};
    return imagens[(a->especial_ms / 100) % 4];
}

static int pe_acerta(const Lutador *a, const Lutador *b)
{
    unsigned imagem = chute_chun(a);
    if (imagem == 33) return 0;
    int pe_x = a->olhando > 0 ? 48 : 8;
    int pe_y = imagem == 32 ? 12 : 28;
    return sobrepoe(origem_grade(a->x)+pe_x, origem_grade(a->y)+pe_y, 8, 8, b);
}

static void dano(Lutador *b,int valor,int especial)
{
    if (valor<=0 || b->vida<=0) return;
    b->vida -= valor;
    if (b->vida<0) b->vida=0;
    b->sofreu_dano=1;
    b->ultimo_especial=especial;
}
/* Cobra uma vez por golpe. No especial, cada ponto absorve 1/20 do dano. */
static int defender_golpe(Lutador *alvo, int valor, int especial)
{
    int custo, gasto, restante;
    if (!alvo->defendendo) return 0;
    custo = especial ? CUSTO_DEFESA_ESPECIAL : CUSTO_DEFESA_NORMAL;
    if (!especial && alvo->energia < custo) return 0;
    gasto = alvo->energia < custo ? alvo->energia : custo;
    alvo->energia -= gasto;
    restante = valor - valor * gasto / custo;
    if (restante > 0) {
        dano(alvo, restante, especial);
        alvo->stun_ms = PARALISIA_PROJETIL_MS;
        alvo->defendendo = 0;
        alvo->ataque_ms = 0;
    }
    return 1;
}

void luta_iniciar(Jogo *j)
{
    unsigned p;
    memset(&j->luta,0,sizeof(j->luta));
    j->luta.restante_ms=99000;
    j->luta.vencedor=-1;
    for(p=0;p<2;p++) {
        Lutador *a=&j->luta.lutador[p];
        a->vida=VIDA; a->x=p?224:32; a->y=CHAO; a->olhando=p?-1:1;
    }
    jogo_transicionar(j,ESTADO_LUTA);
}
/* Durante um especial continuo, o alvo aguarda o fim do dano. */
static int capturado(const Jogo *j,unsigned p)
{
    const Lutador *b=&j->luta.lutador[1-p];
    return b->especial && b->acertou_especial && b->tempo_dano < b->duracao_dano;
}
static void encerrar_especial(Lutador *a)
{
    a->especial=0;
    a->acertou_especial=0;
}
/* Marca o alvo atingido e calcula por quanto tempo o efeito vai durar. */
static void iniciar_impacto(Jogo *j,unsigned p)
{
    Lutador *a=&j->luta.lutador[p], *b=&j->luta.lutador[1-p];
    Personagem tipo=j->partida.personagem[p];
    /* A guarda resolve o contato inteiro antes da captura e do dano continuo. */
    if (defender_golpe(b, ESPECIAL_DANO, 1)) {
        a->especial_defendido = 1;
        if (tipo == HORNET) a->retorno = 1;
        else if (tipo == KNIGHT) encerrar_especial(a);
        return;
    }
    a->acertou_especial=1; a->tempo_dano=0; a->dano_aplicado=0;
    if(tipo==KNIGHT) {
        float distancia=a->olhando>0 ? 256-b->x : b->x;
        a->duracao_dano=(int)(distancia/140.0f*1000.0f);
        if(a->duracao_dano<100) a->duracao_dano=100;
    } else if(tipo==HORNET) {
        a->duracao_dano=(int)(fabsf(a->projetil_x-(a->x+24))/180.0f*1000.0f);
        if(a->duracao_dano<100) a->duracao_dano=100;
        /* A puxada faz parte do segundo contado a partir do impacto. */
        if(a->duracao_dano > PARALISIA_PROJETIL_MS)
            a->duracao_dano = PARALISIA_PROJETIL_MS;
        b->stun_ms = PARALISIA_PROJETIL_MS;
    }
    else a->duracao_dano=3000-a->especial_ms;
    if(a->duracao_dano<10) a->duracao_dano=10;
    b->ataque_ms=0;
}
/* Ryu fica na pose durante o preparo e o voo. O alvo conta a propria paralisia. */
static void atualizar_hadouken(Jogo *j, unsigned p)
{
    Lutador *a = &j->luta.lutador[p];
    Lutador *b = &j->luta.lutador[1-p];
    if (!a->especial) return;
    a->especial_ms += 10;
    if (a->especial_ms < 200) return;
    a->hadouken_voando = 1;
    a->projetil_x += a->olhando * 1.8f;
    if (sobrepoe(a->projetil_x + 12, a->projetil_y + 16, 36, 28, b)) {
        if (!defender_golpe(b, ESPECIAL_DANO, 1)) {
            dano(b, ESPECIAL_DANO, 1);
            b->stun_ms = PARALISIA_PROJETIL_MS;
            b->ataque_ms = 0;
        }
        j->luta.tremor_impacto_ms = 200;
    } else if (a->projetil_x > 0 && a->projetil_x < 256) {
        return;
    }
    a->hadouken_voando = 0;
    encerrar_especial(a);
}

static void especial_passo(Jogo *j,unsigned p)
{
    Lutador *a=&j->luta.lutador[p], *b=&j->luta.lutador[1-p];
    Personagem tipo=j->partida.personagem[p];
    if (tipo == RYU) {
        atualizar_hadouken(j, p);
        return;
    }
    if(!a->especial) return;
    a->especial_ms+=10;
    if(a->acertou_especial) {
        int devido;
        int restante_ms = a->duracao_dano - a->tempo_dano;
        a->tempo_dano+=10;
        if(a->tempo_dano>a->duracao_dano) a->tempo_dano=a->duracao_dano;
        /* Calcula o total devido e aplica apenas a diferenca desde o passo anterior. */
        devido=ESPECIAL_DANO*a->tempo_dano/a->duracao_dano;
        dano(b,devido-a->dano_aplicado,1);
        a->dano_aplicado=devido;
        if(tipo==KNIGHT) {
            b->x=limite(b->x+a->olhando*1.4f,0,256);
            a->projetil_x=b->x+16; a->projetil_y=b->y+20;
        } else if(tipo==HORNET) {
            float destino=a->x+24;
            float d=destino-a->projetil_x;
            /* Mesmo de longe, a agulha chega antes de o alvo recuperar o controle. */
            float passo = fmaxf(1.8f, fabsf(d) * 10.0f / restante_ms);
            a->projetil_x += limite(d, -passo, passo);
            b->x=limite(a->projetil_x-16,0,256);
        }
        if(a->tempo_dano>=a->duracao_dano) {
            if(tipo==KNIGHT) b->x=a->olhando>0?256:0;
            if(tipo==HORNET) b->x=limite(a->x+8,0,256);
            encerrar_especial(a);
        }
        return;
    }
    if(tipo==CHUN_LI) {
        if(a->especial_ms>=3000) encerrar_especial(a);
        else if(!a->especial_defendido && pe_acerta(a,b)) iniciar_impacto(j,p);
        return;
    }
    if(tipo==HORNET && a->retorno) {
        float d=a->x+24-a->projetil_x;
        if(fabsf(d)<=1.8f) { encerrar_especial(a); return; }
        a->projetil_x+=d>0?1.8f:-1.8f;
    } else a->projetil_x+=a->olhando*1.8f;
    if(!a->especial_defendido && sobrepoe(a->projetil_x+8,a->projetil_y+12,40,32,b)) {
        iniciar_impacto(j,p);
    } else if(a->projetil_x<=0 || a->projetil_x>=256) {
        if(tipo==HORNET) { a->retorno=1; a->projetil_x=limite(a->projetil_x,0,256); }
        else encerrar_especial(a);
    }
}
/* Compara as vidas e guarda separadamente a condicao de Perfect. */
static void fim(Jogo *j)
{
    Luta *l=&j->luta;
    int a=l->lutador[0].vida,b=l->lutador[1].vida;
    l->vencedor=a==b?-1:(a>b?0:1);
    l->final=0;
    if(l->vencedor>=0) {
        Lutador *v=&l->lutador[l->vencedor], *d=&l->lutador[1-l->vencedor];
        l->perfect = !v->sofreu_dano && v->vida == VIDA;
        if (d->vida == 0 && d->ultimo_especial) l->final = 2;
        else l->final = l->perfect ? 3 : 1;
    }
    jogo_transicionar(j,ESTADO_RESULTADO);
}
static void passo(Jogo *j,const Entrada *e,int cliques)
{
    static const unsigned esquerda[]={KEY_A,KEY_LEFT},direita[]={KEY_D,KEY_RIGHT};
    static const unsigned defesa[] = {KEY_S, KEY_DOWN};
    static const unsigned pulo[]={KEY_W,KEY_UP},ataque[]={KEY_SPACE,KEY_KPENTER};
    Luta *l=&j->luta;
    unsigned p;
    l->relogio_ms+=10;
    if (l->tremor_impacto_ms > 0) l->tremor_impacto_ms -= 10;
    for(p=0;p<2;p++) {
        Lutador *a=&l->lutador[p], *b=&l->lutador[1-p];
        int preso=capturado(j,p) || a->stun_ms > 0;
        if (a->stun_ms > 0) a->stun_ms -= 10;
        int trava=a->especial;
        a->andando=0;
        if(!a->especial && !a->ataque_ms) a->olhando=(b->x>=a->x)?1:-1;
        if (a->janela_contra_ms > 0) a->janela_contra_ms -= 10;
        if (a->ataque_ms > 0) {
            a->ataque_ms -= 10;
            /* O slash acabou sem acertar. A janela so afeta o bonus de energia. */
            if (a->ataque_ms == RECUPERACAO_NORMAL_MS && !a->acertou)
                a->janela_contra_ms = JANELA_CONTRA_MS;
        }
        a->defendendo = !preso && !trava && !a->ataque_ms &&
                        a->y >= CHAO && e->segurada[defesa[p]];
        if(!preso && !trava && !a->defendendo) {
            int direcao=(e->segurada[direita[p]]!=0)-(e->segurada[esquerda[p]]!=0);
            /* No ar, o golpe normal permite avancar e recuar durante o slash. */
            if (!a->ataque_ms || a->y < CHAO) {
                a->x=limite(a->x+direcao*0.70f*jogo_velocidade_mil(j->partida.dificuldade)/1000.0f,0,256);
                a->andando=direcao!=0;
            }
            if(cliques && entrada_tecla(e,pulo[p]) && a->y>=CHAO) a->vy=-330;
            a->vy+=5.5f;
            a->y+=a->vy*0.01f;
            if(a->y>=CHAO) {a->y=CHAO; a->vy=0;}
            if(a->y<48) {a->y=48; a->vy=0;}
            if(cliques && entrada_tecla(e,ataque[p]) && !a->ataque_ms && !a->especial) {
                if(a->energia>=100) {
                    a->energia=0; a->especial=1; a->especial_ms=0;
                    a->acertou_especial=a->retorno=a->especial_defendido=0;
                    a->projetil_x=limite(a->x+a->olhando*20,0,256); a->projetil_y=a->y;
                } else {a->ataque_ms=360; a->acertou=0;}
            }
        }
    }
    /* Ambos os comandos foram processados antes de resolver os acertos. */
    for(p=0;p<2;p++) {
        Lutador *a=&l->lutador[p], *b=&l->lutador[1-p];
        if(a->ataque_ms>RECUPERACAO_NORMAL_MS && !a->acertou && arco_acerta(a,b)) {
            a->acertou = 1; /* O mesmo slash nao cobra nem acerta duas vezes. */
            if (defender_golpe(b, NORMAL_DANO, 0)) continue;
            int ganho = a->y < CHAO ? 14 : 10;
            if (b->janela_contra_ms > 0) {
                ganho = 18;
                b->janela_contra_ms = 0;
            }
            dano(b,NORMAL_DANO,0);
            a->energia+=ganho; if(a->energia>100) a->energia=100;
        }
    }
    for(p=0;p<2;p++) especial_passo(j,p);
    if(!l->lutador[0].vida || !l->lutador[1].vida) fim(j);
}
void luta_atualizar(Jogo *j,const Entrada *e,uint32_t ms)
{
    Luta *l=&j->luta;
    l->passos_do_quadro = 0;
    if(j->estado==ESTADO_RESULTADO) {
        /* Um Hadouken decisivo ainda mostra o breve tremor do impacto. */
        if (l->tremor_impacto_ms > 0) {
            unsigned usado = ms < (unsigned)l->tremor_impacto_ms ? ms : (unsigned)l->tremor_impacto_ms;
            l->tremor_impacto_ms -= (int)usado;
            l->relogio_ms += usado;
        }
        /* Exige um novo clique, inclusive quando Espaco deu o golpe final. */
        if (entrada_tecla(e, KEY_ESC)) jogo_transicionar(j, ESTADO_MENU);
        return;
    }
    if(j->estado==ESTADO_PAUSA) {
        if(entrada_tecla(e,KEY_W)||entrada_tecla(e,KEY_S)||entrada_tecla(e,KEY_UP)||entrada_tecla(e,KEY_DOWN)) l->pausa_item^=1;
        if(entrada_tecla(e,KEY_ESC)) jogo_transicionar(j,ESTADO_LUTA);
        else if(entrada_tecla(e,KEY_SPACE)||entrada_tecla(e,KEY_KPENTER)) jogo_transicionar(j,l->pausa_item?ESTADO_MENU:ESTADO_LUTA);
        return;
    }
    if(entrada_tecla(e,KEY_ESC)) { l->pausa_item=0; jogo_transicionar(j,ESTADO_PAUSA); return; }
    /* Cronometro usa tempo real ativo, independente do limite de passos fisicos. */
    if(ms >= l->restante_ms) {
        l->restante_ms=0;
        fim(j);
        return;
    }
    l->restante_ms-=ms;
    /* Evita saltos grandes apos suspensao do Linux. */
    if(ms>250) ms=250;
    {
        unsigned k;
        for(k=0;k<=KEY_MAX;k++) l->pulsos.pressionada[k] |= e->pressionada[k];
        memcpy(l->pulsos.segurada,e->segurada,sizeof(e->segurada));
    }
    l->acumulado_ms+=ms;
    /* Retem pulsos de ataque/pulo mesmo quando ainda nao cabe um passo. */
    if(l->acumulado_ms<10) return;
    {
        int primeiro=1;
        while(l->acumulado_ms>=10 && j->estado==ESTADO_LUTA) {
            ++l->passos_do_quadro;
            l->acumulado_ms-=10; passo(j,&l->pulsos,primeiro); primeiro=0;
            entrada_novo_quadro(&l->pulsos);
        }
    }
}
/* Traduz a luta em barras, personagens, efeitos e digitos para a GPU. */
void luta_montar(const Jogo *j,Cena *c)
{
    const Luta *l=&j->luta;
    unsigned p;
    char tempo[16];
    cena_iniciar(c,fundos[j->partida.arena]);
    int tremer = l->tremor_impacto_ms > 0;
    for (p = 0; p < 2; ++p)
        if (j->partida.personagem[p] != RYU && l->lutador[p].especial) tremer = 1;
    if((j->estado==ESTADO_LUTA && tremer) || (j->estado==ESTADO_RESULTADO && l->tremor_impacto_ms>0))
        c->tremor_x=(l->relogio_ms/70)%2?2:-2;
    cena_retangulo(c,0,8,10,304,32,COR_PAINEL);
    cena_retangulo(c,1,142,10,36,32,COR_PAINEL);
    for(p=0;p<2;p++) {
        const Lutador *a=&l->lutador[p];
        unsigned base=bases[j->partida.personagem[p]], imagem;
        int x=p?180:12;
        unsigned largura=128u*(unsigned)a->vida/VIDA;
        unsigned energia=128u*(unsigned)a->energia/100;
        /* Oito slots: 0 fundo comum, 1 centro, 2..4 P1 e 5..7 P2.
         * As barras esvaziam em direcao as bordas externas. */
        cena_retangulo(c,2+p*3,x,14,128,20,COR_AZUL_CLARO);
        cena_retangulo(c,3+p*3,p?x+128-(int)largura:x,14,largura,20,
            a->vida<=2000 && (l->relogio_ms/160)%2?COR_VERMELHO:COR_AZUL);
        cena_retangulo(c,4+p*3,p?x+128-(int)energia:x,36,energia,5,
            a->energia==100 && (l->relogio_ms/160)%2?COR_BRANCO:COR_AMARELO);
        if(a->vida==0) imagem=base+10;
        else if(a->especial) {
            imagem=base+8+(l->relogio_ms/100)%2;
            if(j->partida.personagem[p]==CHUN_LI) imagem=chute_chun(a);
            if(j->partida.personagem[p]==RYU) imagem=a->especial_ms<200?20:21;
        } else if(a->defendendo) imagem=101+j->partida.personagem[p];
        else if(a->ataque_ms>0) imagem=base+5;
        else if(a->y<CHAO) imagem=base+(a->vy<0?3:4);
        else if(a->andando) imagem=base+1+(l->relogio_ms/120)%2;
        else imagem=(l->relogio_ms/500)%2?idle2[j->partida.personagem[p]]:base;
        cena_sprite(c,imagem,(int)a->x,(int)a->y,4,a->olhando<0);
        if(a->ataque_ms>RECUPERACAO_NORMAL_MS) desenhar_slash(c,a);
        if(a->hadouken_voando || (a->especial && j->partida.personagem[p]!=CHUN_LI && j->partida.personagem[p]!=RYU))
            cena_sprite(c,base+11,(int)limite(a->projetil_x,0,256),(int)limite(a->projetil_y,0,176),4,a->olhando<0);
    }
    snprintf(tempo,sizeof(tempo),"%02u",(l->restante_ms+999)/1000);
    cena_texto_central(c,tempo,16,1);
    if(j->estado==ESTADO_PAUSA) {
        cena_texto_central(c,"PAUSA",66,1);
        cena_texto_central(c,"CONTINUAR",100,1);
        cena_texto_central(c,"MENU",130,1);
        cena_sprite(c,MIF_ESTRELA,66,100+(int)l->pausa_item*30,1,0);
    } else if(j->estado==ESTADO_RESULTADO) {
        static const char *nomes[]={"EMPATE","VITORIA","LASQUINE","PERFECT"};
        cena_texto_central(c,nomes[l->final],66,1);
        if(l->final==2 && l->perfect) cena_texto_central(c,"PERFECT",114,1);
        if(l->vencedor>=0) cena_texto_central(c,l->vencedor?"P2 VENCE":"P1 VENCE",90,1);
        cena_texto_central(c,"ESC PARA MENU",220,1);
    }
}
