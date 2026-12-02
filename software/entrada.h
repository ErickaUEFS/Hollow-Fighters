/* Interface entre o leitor de teclado e a maquina de estados. */
#ifndef ENTRADA_H
#define ENTRADA_H

#include <linux/input.h>
#include <stdint.h>

/* segurada controla movimento continuo. pressionada dispara uma acao por clique. */
typedef struct {
    unsigned char segurada[KEY_MAX + 1];
    unsigned char pressionada[KEY_MAX + 1];
    int sincronizando;
} Entrada;

void entrada_iniciar(Entrada *entrada);
void entrada_novo_quadro(Entrada *entrada);
void entrada_evento(Entrada *entrada, const struct input_event *evento);
int entrada_tecla(const Entrada *entrada, unsigned tecla);
/* Caminho explicito ou NULL para procurar um teclado com WASD/setas. */
int entrada_abrir_teclado(const char *caminho);
int entrada_ler(Entrada *entrada, int fd);

/* Resumo dos cliques recebidos desde o ultimo quadro, inclusive simultaneos. */
typedef struct {
    unsigned quantidade;
    uint64_t mais_antiga_ns;
    double soma_instantes_ns;
} TemposTeclas;

int entrada_thread_iniciar(int fd);
int entrada_usa_relogio_evdev(void);
int entrada_thread_copiar_medida(Entrada *e, TemposTeclas *tempos);
int entrada_thread_copiar(Entrada *e);
void entrada_thread_encerrar(void);
#endif
