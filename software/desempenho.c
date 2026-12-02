#include "desempenho.h"
#include "gpu_isa.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define SEGUNDO_NS UINT64_C(1000000000)

/* O relogio do processo inclui o trabalho das duas threads, em qualquer nucleo. */
static uint64_t cpu_ns(void)
{
    struct timespec tempo;
    if (clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &tempo) != 0)
        return UINT64_MAX;
    return (uint64_t)tempo.tv_sec * SEGUNDO_NS + (uint64_t)tempo.tv_nsec;
}

void desempenho_iniciar(Desempenho *d, uint64_t agora, int detalhado)
{
    memset(d, 0, sizeof(*d));
    d->detalhado = detalhado;
    d->inicio = d->inicio_janela = agora;
    d->cpu_inicio = d->cpu_janela = cpu_ns();
}

static void acumular(Contadores *c, const MedidaQuadro *q)
{
    uint64_t trabalho = q->terminou - q->inicio;
    unsigned n = q->teclas.quantidade;
    ++c->quadros;
    c->envios += q->enviou;
    c->passos += q->passos;
    c->entrada += q->recebeu - q->inicio;
    c->logica += q->atualizou - q->recebeu;
    c->montagem += q->montou - q->atualizou;
    c->driver += q->terminou - q->montou;
    if (trabalho > PERIODO_QUADRO_NS) ++c->acima_orcamento;
    if (trabalho > c->pior_quadro) c->pior_quadro = trabalho;
    if (n) {
        /* Cada tecla tem seu proprio instante, mesmo compartilhando um quadro. */
        uint64_t entrada = q->recebeu - q->teclas.mais_antiga_ns;
        uint64_t envio = q->terminou - q->teclas.mais_antiga_ns;
        c->teclas += n;
        c->soma_entrada += (double)q->recebeu * n - q->teclas.soma_instantes_ns;
        c->soma_envio += (double)q->terminou * n - q->teclas.soma_instantes_ns;
        if (entrada > c->pior_entrada) c->pior_entrada = entrada;
        if (envio > c->pior_envio) c->pior_envio = envio;
    }
}

/* A linha de acompanhamento cabe em um terminal de 80 colunas. */
static void imprimir(const Contadores *c, uint64_t duracao, uint64_t cpu_inicial,
                     uint64_t cpu_final, const char *rotulo, int detalhado)
{
    double segundos, por_quadro, por_tecla;
    if (!c->quadros || !duracao) return;
    segundos = (double)duracao / SEGUNDO_NS;
    por_quadro = (double)c->quadros * 1e6;
    por_tecla = (double)c->teclas * 1e6;

    printf("[%s] %.1f quadros/s | ", rotulo, c->quadros / segundos);
    if (c->teclas)
        printf("Teclado %.1f ms | ", c->soma_envio / por_tecla);
    else
        printf("Teclado sem amostras | ");
    if (cpu_inicial == UINT64_MAX || cpu_final == UINT64_MAX)
        puts("CPU indisponível");
    else
        printf("CPU %.1f%%\n", 100.0 * (cpu_final - cpu_inicial) / duracao);

    if (detalhado) {
        printf("  Período medido: %.1f s (%" PRIu64 " quadros)\n", segundos, c->quadros);
        if (c->teclas) {
            printf("  Teclado: %" PRIu64 " pressionamentos medidos\n", c->teclas);
            printf("    Até o jogo ler a entrada: média %.2f ms, máxima %.2f ms\n",
                   c->soma_entrada / por_tecla, c->pior_entrada / 1e6);
            printf("    Até o quadro ficar pronto no ARM: média %.2f ms, máxima %.2f ms\n",
                   c->soma_envio / por_tecla, c->pior_envio / 1e6);
        }
        printf("  Quadros com comandos enviados à GPU: %.1f por segundo\n", c->envios / segundos);
        printf("  Passos de física da luta: %.1f por segundo\n", c->passos / segundos);
        printf("  Tempo médio para processar cada quadro:\n"
               "    Ler teclado: %.3f ms    Atualizar regras: %.3f ms\n"
               "    Montar cena: %.3f ms    Enviar ao driver: %.3f ms\n",
               c->entrada / por_quadro, c->logica / por_quadro,
               c->montagem / por_quadro, c->driver / por_quadro);
        printf("  Quadro mais demorado: %.2f ms\n", c->pior_quadro / 1e6);
    }
    if (c->acima_orcamento || detalhado)
        printf("  Quadros que levaram mais de 16,67 ms: %" PRIu64 " de %" PRIu64 "\n",
               c->acima_orcamento, c->quadros);
    if (detalhado && c->acima_orcamento) {
        const char *nomes[] = {"leitura do teclado", "regras do jogo", "montagem da cena", "driver"};
        uint64_t tempos[] = {c->entrada, c->logica, c->montagem, c->driver};
        unsigned i, maior = 0;
        for (i = 1; i < sizeof(tempos) / sizeof(tempos[0]); ++i)
            if (tempos[i] > tempos[maior]) maior = i;
        printf("  Etapa que mais consumiu tempo em média: %s.\n", nomes[maior]);
    } else if (detalhado && segundos >= 1.0 && c->quadros / segundos < 57.0) {
        puts("  A taxa ficou abaixo de 57 quadros/s. Verifique a espera entre quadros.");
    }
    fflush(stdout);
}

void desempenho_quadro(Desempenho *d, const MedidaQuadro *q, const char *estado)
{
    uint64_t janela_ns = q->terminou - d->inicio_janela;
    acumular(&d->janela, q);
    acumular(&d->sessao, q);
    if (janela_ns >= 5 * SEGUNDO_NS) {
        uint64_t cpu = cpu_ns();
        imprimir(&d->janela, janela_ns, d->cpu_janela, cpu, estado, d->detalhado);
        // A taxa logica acima continua usando a janela original de 5 s.
        // A FPGA entrega a contagem da ULTIMA janela completa de 1 s.
        int fps_fpga = asm_gpu_ler_fps();
        if (fps_fpga >= 0)
            printf("  FPGA (ultima janela de 1 s): %d quadros/s\n", fps_fpga);
        else
            puts("  FPGA: medicao indisponivel");
        fflush(stdout);
        memset(&d->janela, 0, sizeof(d->janela));
        d->inicio_janela = q->terminou;
        d->cpu_janela = cpu;
    }
}

void desempenho_final(const Desempenho *d, uint64_t agora)
{
    imprimir(&d->sessao, agora - d->inicio, d->cpu_inicio, cpu_ns(), "Resumo da sessão", d->detalhado);
}
