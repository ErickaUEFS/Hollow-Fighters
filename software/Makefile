CC = gcc
HOSTCC = gcc
CPPFLAGS = -D_POSIX_C_SOURCE=200809L
CFLAGS = -std=c99 -O2 -Wall -Wextra -pedantic
LDLIBS = -lm -lrt -pthread
LDFLAGS = -no-pie
FONTES = jogo.c entrada.c grafico.c telas.c luta.c
OBJS = main.o desempenho.o jogo.o entrada.o grafico.o telas.o luta.o gpu_driver.o

.PHONY: all clean test previas
all: hollow_fighters

# Executavel para o ARM da placa, com o driver Assembly.
hollow_fighters: $(OBJS)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

%.o: %.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

gpu_driver.o: gpu_driver.S
	$(CC) -c $< -o $@

# Testes no computador, usando uma GPU simulada.
test:
	mkdir -p ../tests/build
	$(HOSTCC) $(CPPFLAGS) $(CFLAGS) -Werror -I. $(FONTES) ../tests/gpu_mock.c ../tests/teste_luta.c $(LDLIBS) -o ../tests/build/teste_jogo
	../tests/build/teste_jogo
	$(HOSTCC) $(CPPFLAGS) $(CFLAGS) -Werror -I. $(FONTES) ../tests/gpu_mock.c ../tests/teste_defesa.c $(LDLIBS) -o ../tests/build/teste_defesa
	../tests/build/teste_defesa
	$(HOSTCC) $(CPPFLAGS) $(CFLAGS) -Werror -I. desempenho.c ../tests/teste_desempenho.c $(LDLIBS) -o ../tests/build/teste_desempenho
	../tests/build/teste_desempenho

previas:
	mkdir -p ../tests/build ../previas/dados
	$(HOSTCC) $(CPPFLAGS) $(CFLAGS) -Werror -I. $(FONTES) ../tests/gpu_mock.c ../tests/gerar_cenas.c $(LDLIBS) -o ../tests/build/gerar_cenas
	../tests/build/gerar_cenas ../previas/dados
	python3 ../tests/renderizar.py ..

clean:
	rm -f *.o *.d hollow_fighters
	rm -rf ../tests/build

-include $(OBJS:.o=.d)
