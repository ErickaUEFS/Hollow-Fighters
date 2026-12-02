/* Instantes sinteticos verificam as contas sem depender da velocidade do PC. */
#include "desempenho.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Desempenho d;
    MedidaQuadro q = {0};
    desempenho_iniciar(&d, 0, 0);
    q.inicio = 10000000;
    q.recebeu = 11000000;
    q.atualizou = 12000000;
    q.montou = 13000000;
    q.terminou = 14000000;
    q.teclas.quantidade = 2; /* Cliques em 5 ms e 9 ms. */
    q.teclas.mais_antiga_ns = 5000000;
    q.teclas.soma_instantes_ns = 14000000;
    q.enviou = 1;
    q.passos = 2;
    desempenho_quadro(&d, &q, "teste");
    assert(d.sessao.teclas == 2 && d.sessao.soma_entrada == 8000000);
    assert(d.sessao.soma_envio == 14000000 && d.sessao.pior_envio == 9000000);
    assert(d.sessao.pior_entrada == 6000000 && d.sessao.acima_orcamento == 0);
    assert(d.sessao.entrada == 1000000 && d.sessao.logica == 1000000);
    assert(d.sessao.montagem == 1000000 && d.sessao.driver == 1000000);
    q.teclas.quantidade = q.enviou = q.passos = 0;
    q.inicio = q.recebeu = q.atualizou = q.montou = UINT64_C(4990000000);
    q.terminou = UINT64_C(5010000000);
    desempenho_quadro(&d, &q, "teste");
    assert(!d.janela.quadros && d.sessao.quadros == 2);
    assert(d.sessao.envios == 1 && d.sessao.passos == 2 && d.sessao.teclas == 2);
    assert(d.sessao.acima_orcamento == 1 && d.sessao.pior_quadro == 20000000);
    puts("OK: latencia simultanea, etapas, envio, orcamento e resumo.");
    return 0;
}
