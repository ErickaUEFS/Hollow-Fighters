/* Medicoes no ARM, desde a entrada do Linux ate o retorno do driver. */
#ifndef DESEMPENHO_H
#define DESEMPENHO_H

#include "entrada.h"

#define PERIODO_QUADRO_NS 16666667u

typedef struct {
    uint64_t inicio, recebeu, atualizou, montou, terminou;
    unsigned passos, enviou;
    TemposTeclas teclas;
} MedidaQuadro;

typedef struct {
    uint64_t quadros, envios, passos, teclas, acima_orcamento;
    uint64_t entrada, logica, montagem, driver, pior_quadro, pior_entrada, pior_envio;
    double soma_entrada, soma_envio;
} Contadores;

typedef struct {
    Contadores janela, sessao;
    int detalhado;
    uint64_t inicio, inicio_janela, cpu_inicio, cpu_janela;
} Desempenho;

void desempenho_iniciar(Desempenho *d, uint64_t agora, int detalhado);
void desempenho_quadro(Desempenho *d, const MedidaQuadro *q, const char *estado);
void desempenho_final(const Desempenho *d, uint64_t agora);

#endif
