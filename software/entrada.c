/* Recebe eventos do teclado Linux e entrega os comandos dos dois jogadores. */
#include "entrada.h"

#include <errno.h>
#include <fcntl.h>
#include <glob.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <time.h>

#define BITS_BYTES ((KEY_MAX + 8) / 8)

static int tem_bit(const unsigned char *bits, unsigned tecla)
{
    return (bits[tecla / 8] >> (tecla % 8)) & 1;
}

void entrada_iniciar(Entrada *entrada)
{
    memset(entrada, 0, sizeof(*entrada));
}

/* Limpa os cliques ja consumidos. Teclas seguradas continuam ativas. */
void entrada_novo_quadro(Entrada *entrada)
{
    memset(entrada->pressionada, 0, sizeof(entrada->pressionada));
}

void entrada_evento(Entrada *entrada, const struct input_event *evento)
{
    unsigned tecla = evento->code;
    if (evento->type != EV_KEY || tecla > KEY_MAX)
        return;
    if (evento->value == 0) {
        entrada->segurada[tecla] = 0;
    } else if (evento->value == 1) {
        if (!entrada->segurada[tecla])
            entrada->pressionada[tecla] = 1;
        entrada->segurada[tecla] = 1;
    }
    /* value 2 (repeticao do Linux) nao confirma nem navega novamente. */
}

int entrada_tecla(const Entrada *entrada, unsigned tecla)
{
    return tecla <= KEY_MAX && entrada->pressionada[tecla];
}

/* Confere se o dispositivo oferece as teclas usadas pela partida. */
static int e_teclado(int fd)
{
    static const unsigned obrigatorias[] = {
        KEY_W, KEY_A, KEY_S, KEY_D, KEY_SPACE,
        KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_KPENTER
    };
    unsigned char bits[BITS_BYTES] = {0};
    unsigned i;
    if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(bits)), bits) < 0)
        return 0;
    for (i = 0; i < sizeof(obrigatorias) / sizeof(obrigatorias[0]); ++i)
        if (!tem_bit(bits, obrigatorias[i]))
            return 0;
    return 1;
}

int entrada_abrir_teclado(const char *caminho)
{
    glob_t dispositivos;
    size_t i;
    int fd;
    if (caminho) {
        fd = open(caminho, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0)
            return -1;
        if (!e_teclado(fd)) {
            close(fd);
            errno = ENODEV;
            return -1;
        }
        printf("Teclado: %s\n", caminho);
        return fd;
    }
    memset(&dispositivos, 0, sizeof(dispositivos));
    if (glob("/dev/input/event*", 0, NULL, &dispositivos) != 0) {
        globfree(&dispositivos);
        errno = ENODEV;
        return -1;
    }
    for (i = 0; i < dispositivos.gl_pathc; ++i) {
        fd = open(dispositivos.gl_pathv[i], O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0)
            continue;
        if (e_teclado(fd)) {
            printf("Teclado: %s\n", dispositivos.gl_pathv[i]);
            globfree(&dispositivos);
            return fd;
        }
        close(fd);
    }
    globfree(&dispositivos);
    errno = ENODEV;
    return -1;
}

static int relogio_evdev;
static TemposTeclas tempos_pendentes;

int entrada_usa_relogio_evdev(void)
{
    return relogio_evdev;
}

/* Mede somente as teclas mapeadas, no primeiro pressionamento de cada clique. */
static int tecla_de_comando(unsigned tecla)
{
    switch (tecla) {
    case KEY_W: case KEY_A: case KEY_S: case KEY_D: case KEY_SPACE:
    case KEY_UP: case KEY_LEFT: case KEY_DOWN: case KEY_RIGHT:
    case KEY_KPENTER: case KEY_ESC: return 1;
    default: return 0;
    }
}

static void registrar_tecla(TemposTeclas *tempos, const struct input_event *evento)
{
    uint64_t ns;
    if (relogio_evdev) {
#ifdef input_event_sec
        ns = (uint64_t)evento->input_event_sec * 1000000000u +
             (uint64_t)evento->input_event_usec * 1000u;
#else
        ns = (uint64_t)evento->time.tv_sec * 1000000000u +
             (uint64_t)evento->time.tv_usec * 1000u;
#endif
    } else {
        struct timespec agora;
        clock_gettime(CLOCK_MONOTONIC, &agora);
        ns = (uint64_t)agora.tv_sec * 1000000000u + (uint64_t)agora.tv_nsec;
    }
    if (!tempos->quantidade || ns < tempos->mais_antiga_ns)
        tempos->mais_antiga_ns = ns;
    tempos->soma_instantes_ns += (double)ns;
    ++tempos->quantidade;
}

static int ler_eventos(Entrada *entrada, int fd, TemposTeclas *tempos)
{
    struct input_event evento;
    ssize_t lidos;
    for (;;) {
        lidos = read(fd, &evento, sizeof(evento));
        if (lidos == (ssize_t)sizeof(evento)) {
            /* Se o Linux perdeu eventos, le novamente o estado fisico do teclado. */
            if (evento.type == EV_SYN && evento.code == SYN_DROPPED) {
                entrada->sincronizando = 1;
                if (tempos) memset(tempos, 0, sizeof(*tempos));
                entrada_novo_quadro(entrada);
                continue;
            }
            if (entrada->sincronizando) {
                if (evento.type == EV_SYN && evento.code == SYN_REPORT) {
                    unsigned char bits[BITS_BYTES] = {0};
                    unsigned i;
                    if (ioctl(fd, EVIOCGKEY(sizeof(bits)), bits) < 0)
                        return -1;
                    for (i = 0; i <= KEY_MAX; ++i)
                        entrada->segurada[i] = (unsigned char)tem_bit(bits, i);
                    entrada->sincronizando = 0;
                }
                continue;
            }
            if (tempos && evento.type == EV_KEY && evento.value == 1 &&
                tecla_de_comando(evento.code) && !entrada->segurada[evento.code])
                registrar_tecla(tempos, &evento);
            entrada_evento(entrada, &evento);
        } else if (lidos < 0 && errno == EINTR) {
            continue;
        } else if (lidos < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            return 0;
        } else {
            if (lidos >= 0)
                errno = ENODEV;
            return -1;
        }
    }
}

int entrada_ler(Entrada *entrada, int fd)
{
    return ler_eventos(entrada, fd, NULL);
}

/* A thread possui o estado evdev; a thread principal consome um snapshot.
 * O mutex preserva cliques curtos entre quadros e impede data races. */
#include <pthread.h>
#include <poll.h>
static pthread_t leitor;
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static Entrada pendente;
static int parar_leitor, erro_leitor, fd_leitor;
static void *ler_thread(void *arg)
{
    (void)arg;
    for (;;) {
        struct pollfd evento = {fd_leitor, POLLIN, 0};
        int parar, r;
        pthread_mutex_lock(&trava);
        parar = parar_leitor;
        pthread_mutex_unlock(&trava);
        if (parar) break;
        r = poll(&evento, 1, 20);
        if (r < 0 && errno == EINTR) continue;
        pthread_mutex_lock(&trava);
        if (r < 0 || (r > 0 && (evento.revents & (POLLERR|POLLHUP|POLLNVAL))) ||
            (r > 0 && ler_eventos(&pendente, fd_leitor, &tempos_pendentes) < 0)) {
            erro_leitor = 1;
            pthread_mutex_unlock(&trava);
            break;
        }
        pthread_mutex_unlock(&trava);
    }
    return NULL;
}
int entrada_thread_iniciar(int fd)
{
    int r;
    /* O kernel antigo da placa pode oferecer apenas o relogio de parede. */
    relogio_evdev = 0;
#ifdef EVIOCSCLOCKID
    {
        int relogio = CLOCK_MONOTONIC;
        relogio_evdev = ioctl(fd, EVIOCSCLOCKID, &relogio) == 0;
    }
#endif
    memset(&tempos_pendentes, 0, sizeof(tempos_pendentes));
    entrada_iniciar(&pendente);
    parar_leitor = erro_leitor = 0;
    fd_leitor = fd;
    r = pthread_create(&leitor, NULL, ler_thread, NULL);
    if (r) { errno = r; return -1; }
    return 0;
}
int entrada_thread_copiar_medida(Entrada *e, TemposTeclas *tempos)
{
    int erro;
    pthread_mutex_lock(&trava);
    /* Copia o estado e consome os cliques dentro da mesma secao protegida. */
    *e = pendente;
    if (tempos) *tempos = tempos_pendentes;
    memset(&tempos_pendentes, 0, sizeof(tempos_pendentes));
    entrada_novo_quadro(&pendente);
    erro = erro_leitor;
    pthread_mutex_unlock(&trava);
    if (erro) errno = ENODEV;
    return erro ? -1 : 0;
}
int entrada_thread_copiar(Entrada *e)
{
    return entrada_thread_copiar_medida(e, NULL);
}

void entrada_thread_encerrar(void)
{
    pthread_mutex_lock(&trava);
    parar_leitor = 1;
    pthread_mutex_unlock(&trava);
    pthread_join(leitor, NULL);
}
