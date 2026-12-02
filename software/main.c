/* Coordena teclado, regras e desenho durante a execucao do jogo. */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "desempenho.h"
#include "entrada.h"
#include "gpu_isa.h"
#include "grafico.h"
#include "jogo.h"
#include "telas.h"

static volatile sig_atomic_t rodando = 1;

/* O sinal so pede a saida. O loop principal libera os recursos. */
static void encerrar(int sinal)
{
    (void)sinal;
    rodando = 0;
}

static uint64_t agora_ns(void)
{
    struct timespec tempo;
    clock_gettime(CLOCK_MONOTONIC, &tempo);
    return (uint64_t)tempo.tv_sec * 1000000000u + (uint64_t)tempo.tv_nsec;
}

/* Um prazo absoluto evita somar o tempo de processamento ao intervalo entre quadros. */
static void esperar_ate(uint64_t prazo)
{
    struct timespec tempo;
    int erro;
    tempo.tv_sec = (time_t)(prazo / 1000000000u);
    tempo.tv_nsec = (long)(prazo % 1000000000u);
    do {
        erro = clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &tempo, NULL);
    } while (erro == EINTR && rodando);
}

int main(int argc, char **argv)
{
    Desempenho desempenho;
    uint64_t anterior_ms, prazo;
    Entrada entrada;
    Jogo jogo;
    Cena cena;
    int i, fd, resultado = 0, detalhado = 0;
    const char *teclado = NULL;
    struct sigaction acao;

    for (i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--detalhado")) {
            detalhado = 1;
        } else if (argv[i][0] != '-' && !teclado) {
            teclado = argv[i];
        } else {
            int ajuda = !strcmp(argv[i], "--help");
            fprintf(ajuda ? stdout : stderr,
                    "Uso: %s [--detalhado] [/dev/input/eventN]\n"
                    "Sem argumentos, detecta o teclado e exibe o resumo.\n", argv[0]);
            return ajuda ? 0 : 1;
        }
    }
    memset(&acao, 0, sizeof(acao));
    acao.sa_handler = encerrar;
    sigemptyset(&acao.sa_mask);
    sigaction(SIGINT, &acao, NULL);
    sigaction(SIGTERM, &acao, NULL);

    fd = entrada_abrir_teclado(teclado);
    if (fd < 0) {
        perror("Nao foi possivel abrir um teclado evdev (use sudo e confira eventN)");
        return 1;
    }
    if (grafico_iniciar() != 0) {
        fprintf(stderr, "Falha ao abrir/mapear a GPU em /dev/mem.\n");
        close(fd);
        return 1;
    }
    if (entrada_thread_iniciar(fd) < 0) {
        perror("Thread do teclado");
        grafico_finalizar();
        close(fd);
        return 1;
    }
    entrada_iniciar(&entrada);
    jogo_iniciar(&jogo);
    puts("Hollow Fighters | P1: WASD e Espaço | P2: setas e Enter numérico");
    puts("Defesa: segure S (P1) ou seta para baixo (P2).");
    puts("Meta: 60 quadros/s. CPU de 100% equivale a um núcleo.");
    printf("Teclado = tempo médio desde %s até o quadro ficar pronto no ARM.\n",
           entrada_usa_relogio_evdev() ? "o evento no Linux" : "a leitura pela thread");
    puts("Medições a cada 5 s. Ctrl+C encerra e mostra a média da sessão.");
    fflush(stdout);
    prazo = agora_ns();
    desempenho_iniciar(&desempenho, prazo, detalhado);
    anterior_ms = prazo / 1000000u;
    while (rodando && !jogo.sair) {
        uint64_t atual = agora_ns(), atual_ms = atual / 1000000u;
        uint64_t delta = atual_ms - anterior_ms;
        MedidaQuadro medida;
        IdEstado antes = jogo.estado;
        medida.inicio = atual;
        entrada_novo_quadro(&entrada);
        if (entrada_thread_copiar_medida(&entrada, &medida.teclas) < 0) {
            perror("Teclado desconectado ou erro de leitura");
            resultado = 1;
            break;
        }
        medida.recebeu = agora_ns();
        /* Aplica as teclas e o tempo decorrido antes de montar a cena. */
        jogo_atualizar(&jogo, &entrada, delta > UINT32_MAX ? UINT32_MAX : (uint32_t)delta);
        anterior_ms = atual_ms;
        medida.atualizou = agora_ns();
        medida.passos = antes == ESTADO_LUTA ? jogo.luta.passos_do_quadro : 0;
        telas_montar(&jogo, &cena);
        medida.montou = agora_ns();
        medida.enviou = 0;
        if (jogo.estado == ESTADO_INTRO && jogo.tempo_estado_ms >= INTRO_ESCURECER_MS)
            medida.enviou = grafico_escurecer_intro(1u + (jogo.tempo_estado_ms - INTRO_ESCURECER_MS) / 200u);
        if (grafico_apresentar(&cena)) medida.enviou = 1;
        if (asm_gpu_erro()) {
            fprintf(stderr, "GPU parou de aceitar comandos (FIFO cheia). Confira o FPGA carregado.\n");
            resultado = 1;
            break;
        }
        medida.terminou = agora_ns();
        desempenho_quadro(&desempenho, &medida, jogo_nome_estado(jogo.estado));
        if (jogo.estado != antes) {
            printf("Tela: %s\n", jogo_nome_estado(jogo.estado));
            if (jogo.estado == ESTADO_PARTIDA_PRONTA)
                printf("P1=%s P2=%s Arena=%s Dificuldade=%s.\n",
                       jogo_nome_personagem(jogo.partida.personagem[0]),
                       jogo_nome_personagem(jogo.partida.personagem[1]),
                       jogo_nome_arena(jogo.partida.arena),
                       jogo_nome_dificuldade(jogo.partida.dificuldade));
        }
        prazo += PERIODO_QUADRO_NS;
        atual = agora_ns();
        if (prazo < atual)
            prazo = atual; /* Nao cria uma fila de ticks depois de uma pausa do Linux. */
        esperar_ate(prazo);
    }
    desempenho_final(&desempenho, agora_ns());
    /* Espera o leitor terminar antes de fechar o teclado. */
    entrada_thread_encerrar();
    close(fd);
    grafico_finalizar();
    printf("Programa encerrado.\n");
    return resultado;
}
