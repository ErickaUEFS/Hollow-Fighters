# Testes visuais do combate

Programa auxiliar de validação executado em computador Linux. Os cenários curtos preparam posições, vida ou energia para isolar regras específicas. A partida completa começa com a vida e a energia originais e reproduz a sequência de comandos do teste já existente em `tests/teste_luta.c`. As verificações usam `assert()` e imprimem os valores observados. As cenas são geradas pelas funções originais do jogo, usando `gpu_mock.c` e o renderizador de prévias com as ROMs do projeto Quartus. O script utiliza a arena Templo e não representa o tremor do fundo nem o sinal VGA real.

A partir da raiz do repositório, com GCC, Python 3 e Pillow instalados:

```bash
mkdir -p tests/build /tmp/hfscenes
cd software
gcc -D_POSIX_C_SOURCE=200809L -std=c99 -O2 -I. -I../tests \
    jogo.c entrada.c grafico.c telas.c luta.c ../tests/gpu_mock.c \
    ../tests/visualizacao/gerar_evidencias.c -lm -lrt -pthread \
    -o ../tests/build/gerar_evidencias
../tests/build/gerar_evidencias /tmp/hfscenes
cd ..
python3 tests/visualizacao/renderizar_evidencias.py /tmp/hfscenes docs/evidencias
```

Utilizar um diretório de cenas vazio a cada execução. Os GIFs são registrados a cada 100 ms e destinam-se à inspeção visual, não à medição de FPS.
