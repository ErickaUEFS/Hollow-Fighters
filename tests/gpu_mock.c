/* Substitui o Assembly somente nos testes do computador, nunca na DE1-SoC. */
#include "gpu_mock.h"
#include "gpu_isa.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct { unsigned x, y, imagem, escala, vis, h, v; } Sprite;
typedef struct { unsigned x, y, largura, altura, cor, tipo, vis; } Poli;
static uint32_t regs[8];
static unsigned paleta[256], background;
static Sprite sprites[64];
static Poli polis[8];
unsigned mock_comandos;

int asm_gpu_init(void)
{
    memset(regs, 0, sizeof(regs));
    memset(paleta, 0, sizeof(paleta));
    memset(sprites, 0, sizeof(sprites));
    memset(polis, 0, sizeof(polis));
    background = 0;
    mock_comandos = 0;
    return 0;
}
void asm_gpu_close(void) {}
int asm_gpu_erro(void) { return 0; }
void asm_load_reg(uint32_t reg, uint32_t valor)
{
    assert(reg < 8);
    regs[reg] = valor & 0xFFFFFF;
    ++mock_comandos;
}
void asm_espera_vsync(void) { ++mock_comandos; }
void asm_pale_definir(uint32_t cor, uint32_t endereco)
{
    paleta[endereco & 255] = cor & 255;
    ++mock_comandos;
}
void asm_spr_criar(uint32_t reg_xy, uint32_t id, uint32_t reg_mif,
                   uint32_t vis, uint32_t h, uint32_t v)
{
    Sprite *s;
    assert(id < 64 && reg_xy < 8 && reg_mif < 8);
    s = &sprites[id];
    s->x = (regs[reg_xy] >> 8) & 511;
    s->y = regs[reg_xy] & 255;
    s->imagem = regs[reg_mif] & 127;
    s->escala = (regs[reg_mif] >> 7) & 3;
    s->vis = vis & 1;
    s->h = h & 1;
    s->v = v & 1;
    ++mock_comandos;
}
void asm_spr_mover(uint32_t id, uint32_t direcao) { (void)id; (void)direcao; ++mock_comandos; }
void asm_bg_tile(uint32_t id) { assert(id < 4); background = id; ++mock_comandos; }
void asm_bg_mover(uint32_t direcao) { (void)direcao; ++mock_comandos; }
void asm_poli_definir(uint32_t reg_xy, uint32_t id, uint32_t largura, uint32_t altura,
                      uint32_t reg_cor, uint32_t tipo, uint32_t vis)
{
    Poli *p;
    assert(reg_xy < 8 && reg_cor < 4 && id < 8);
    p = &polis[id];
    p->x = (regs[reg_xy] >> 8) & 511;
    p->y = regs[reg_xy] & 255;
    p->largura = largura;
    p->altura = altura;
    p->cor = regs[reg_cor] & 255;
    p->tipo = tipo;
    p->vis = vis;
    ++mock_comandos;
}
void asm_poli_mover(uint32_t id, uint32_t direcao) { (void)id; (void)direcao; ++mock_comandos; }
unsigned mock_imagem(unsigned id) { assert(id < 64); return sprites[id].imagem; }
unsigned mock_escala(unsigned id) { assert(id < 64); return sprites[id].escala; }
unsigned mock_visivel(unsigned id) { assert(id < 64); return sprites[id].vis; }

void mock_salvar(const char *caminho)
{
    unsigned i;
    FILE *f = fopen(caminho, "w");
    assert(f);
    fprintf(f, "{\"background\":%u,\"paleta\":[", background);
    for (i = 0; i < 256; ++i)
        fprintf(f, "%s%u", i ? "," : "", paleta[i]);
    fprintf(f, "],\"sprites\":[");
    for (i = 0; i < 64; ++i) {
        Sprite *s = &sprites[i];
        fprintf(f, "%s[%u,%u,%u,%u,%u,%u,%u]", i ? "," : "",
                s->x, s->y, s->imagem, s->escala, s->vis, s->h, s->v);
    }
    fprintf(f, "],\"poligonos\":[");
    for (i = 0; i < 8; ++i) {
        Poli *p = &polis[i];
        fprintf(f, "%s[%u,%u,%u,%u,%u,%u,%u]", i ? "," : "",
                p->x, p->y, p->largura, p->altura, p->cor, p->tipo, p->vis);
    }
    fprintf(f, "]}\n");
    fclose(f);
}
