/* Monta a lista de objetos da cena e envia suas mudancas ao driver. */
#include "grafico.h"
#include "gpu_isa.h"

#include <stdio.h>
#include <string.h>

/* Nunca confundir o ID da imagem com o numero do registrador! */
enum { REG_XY = 7, REG_IMAGEM = 6, REG_COR = 0 };

static Cena anterior;
static int tem_anterior;
static unsigned ultimo_nivel;
static int deslocamento_fundo;

static uint32_t empacotar_xy(unsigned x, unsigned y)
{
    return ((x & 0x1FFu) << 8) | (y & 0xFFu);
}

/* Cada tela comeca com todos os slots livres. */
void cena_iniciar(Cena *cena, unsigned background)
{
    memset(cena, 0, sizeof(*cena));
    cena->background = background;
}

void cena_sprite(Cena *cena, unsigned imagem, int x, int y, unsigned escala, int espelhado_h)
{
    SpriteCena *s;
    if (escala != 1 && escala != 2 && escala != 4)
        return;
    /* Coordenadas negativas nunca viram unsigned e nunca dao a volta na tela. */
    if (x < 0 || y < 0 || x >= TELA_LARGURA || y >= TELA_ALTURA || imagem > 104)
        return;
    if (cena->usados >= MAX_SPRITES) {
        cena->excedeu = 1;
        return;
    }
    s = &cena->sprites[cena->usados++];
    s->ativo = 1;
    s->imagem = imagem;
    s->x = x;
    s->y = y;
    s->escala = escala;
    s->espelhado_h = espelhado_h != 0;
}

void cena_retangulo(Cena *cena, unsigned id, int x, int y,
                    unsigned largura, unsigned altura, unsigned cor)
{
    PoligonoCena *p;
    if (id >= MAX_POLIGONOS || x < 0 || y < 0 || x >= TELA_LARGURA || y >= TELA_ALTURA)
        return;
    if (largura > TELA_LARGURA - (unsigned)x)
        largura = TELA_LARGURA - (unsigned)x;
    if (altura > TELA_ALTURA - (unsigned)y)
        altura = TELA_ALTURA - (unsigned)y;
    p = &cena->poligonos[id];
    p->x = x;
    p->y = y;
    p->largura = largura;
    p->altura = altura;
    p->cor = cor;
    p->ativo = largura && altura;
}

unsigned cena_largura_texto(const char *texto, unsigned escala)
{
    size_t tamanho = strlen(texto);
    return tamanho ? (unsigned)((tamanho - 1u) * 14u + 16u) * escala : 0;
}

/* Cada letra visivel ocupa um slot. O espaco apenas afasta as letras. */
void cena_texto_parcial(Cena *cena, const char *texto, int x, int y,
                       unsigned escala, unsigned letras)
{
    unsigned i, mostradas = 0;
    for (i = 0; texto[i]; ++i) {
        unsigned imagem;
        unsigned char ch = (unsigned char)texto[i];
        if (ch == ' ')
            continue;
        if (mostradas >= letras)
            break;
        if (ch >= 'A' && ch <= 'Z')
            imagem = MIF_LETRA_A + ch - 'A';
        else if (ch >= '0' && ch <= '9')
            imagem = MIF_NUMERO_0 + ch - '0';
        else
            continue;
        cena_sprite(cena, imagem, x + (int)(i * 14u * escala), y, escala, 0);
        ++mostradas;
    }
}

void cena_texto(Cena *cena, const char *texto, int x, int y, unsigned escala)
{
    cena_texto_parcial(cena, texto, x, y, escala, 1000);
}

void cena_texto_central(Cena *cena, const char *texto, int y, unsigned escala)
{
    cena_texto(cena, texto, (TELA_LARGURA - (int)cena_largura_texto(texto, escala)) / 2, y, escala);
}

/* Converte a posicao logica para a unidade de coordenada da escala escolhida. */
static void enviar_sprite(unsigned id, const SpriteCena *s)
{
    unsigned escala = s->ativo ? s->escala : 1;
    unsigned codigo = escala == 1 ? 1u : (escala == 2 ? 2u : 0u);
    asm_load_reg(REG_XY, empacotar_xy((unsigned)s->x / escala, (unsigned)s->y / escala));
    /* Bits [6:0] imagem; [8:7] escala: 0=4x, 1=1x, 2=2x. */
    asm_load_reg(REG_IMAGEM, s->imagem | (codigo << 7));
    asm_spr_criar(REG_XY, id, REG_IMAGEM, s->ativo, s->espelhado_h, 0);
}

static void enviar_poligono(unsigned id, const PoligonoCena *p)
{
    asm_load_reg(REG_XY, empacotar_xy((unsigned)p->x, (unsigned)p->y));
    asm_load_reg(REG_COR, p->cor);
    asm_poli_definir(REG_XY, id, p->largura, p->altura, REG_COR, 0, p->ativo);
}

int grafico_iniciar(void)
{
    static const unsigned cores[] = {0x00, 0xFF, 0xE0, 0x1C, 0x03, 0xFC, 0x05, 0x00, 0x73};
    Cena vazia;
    unsigned i;
    if (asm_gpu_init() != 0)
        return -1;
    tem_anterior = 0;
    ultimo_nivel = 0;
    for (i = 0; i < sizeof(cores) / sizeof(cores[0]); ++i)
        asm_pale_definir(cores[i], i);
    cena_iniciar(&vazia, 0);
    grafico_apresentar(&vazia); /* Limpa as 64 instancias, inclusive restos de testes. */
    return 0;
}

int grafico_apresentar(const Cena *cena)
{
    unsigned i;
    int mudou = 0;
    if (cena->excedeu)
        fprintf(stderr, "Cena excedeu 64 sprites.\n");
    if (!tem_anterior || cena->background != anterior.background) {
        asm_bg_tile(cena->background);
        mudou = 1;
    }
    if (deslocamento_fundo != cena->tremor_x) mudou = 1;
    while (deslocamento_fundo < cena->tremor_x) { asm_bg_mover(3); ++deslocamento_fundo; }
    while (deslocamento_fundo > cena->tremor_x) { asm_bg_mover(2); --deslocamento_fundo; }
    for (i = 0; i < MAX_POLIGONOS; ++i)
        if (!tem_anterior || memcmp(&cena->poligonos[i], &anterior.poligonos[i], sizeof(PoligonoCena))) {
            enviar_poligono(i, &cena->poligonos[i]);
            mudou = 1;
        }
    for (i = 0; i < MAX_SPRITES; ++i)
        if (!tem_anterior || memcmp(&cena->sprites[i], &anterior.sprites[i], sizeof(SpriteCena))) {
            enviar_sprite(i, &cena->sprites[i]);
            mudou = 1;
        }
    /* Guarda o que foi enviado para comparar com o proximo quadro. */
    anterior = *cena;
    tem_anterior = 1;
    /* Sem enfileirar ESPERA_VSYNC a cada tick: ele nao bloqueia a CPU. */
    return mudou;
}

int grafico_escurecer_intro(unsigned nivel)
{
    unsigned cor;
    if (nivel > 3)
        nivel = 3;
    if (nivel == ultimo_nivel)
        return 0;
    ultimo_nivel = nivel;
    cor = nivel == 0 ? 0x05u : (nivel == 1 ? 0x01u : 0x00u);
    asm_pale_definir(cor, COR_INTRO);
    return 1;
}

void grafico_finalizar(void)
{
    Cena vazia;
    cena_iniciar(&vazia, 0);
    if (!asm_gpu_erro())
        grafico_apresentar(&vazia);
    asm_gpu_close();
}
