# Hollow Fighters - inicializacao do jogo

Esta entrega implementa a abertura e as telas que preparam a partida no ARM/Linux da DE1-SoC. Usa os sprites e os cenarios dos arquivos enviados pela equipe. A logica fica em C; todo o acesso a `/dev/mem`, MMIO e FIFO continua no driver Assembly.

## Defesa e tela de resultado

Durante a luta, segure **S** no P1 ou **seta para baixo** no P2. A guarda funciona no chão, enquanto o personagem está livre de ataque, especial ou paralisia. O personagem fica parado e precisa soltar a tecla para andar, pular ou atacar. Segurar a guarda sem receber golpes é gratuito.

Cada ataque normal bloqueado custa **10 pontos** da barra amarela. Com menos de 10 pontos, o ataque normal causa o dano inteiro. O slash é consumido no primeiro contato com a guarda e o atacante ganha energia somente se causar dano à vida.

O especial custa **20 pontos** para ser bloqueado por completo. Se faltar energia, o saldo inteiro é consumido e a vida recebe a fração restante do dano no primeiro contato. Cada ponto absorve 0,4% de vida do dano especial. Com 10 pontos, por exemplo, o defensor gasta os 10 pontos, recebe 4% de dano e fica **1 segundo paralisado**. Com exatamente 20 pontos, a defesa chega a zero e absorve todo o dano.

O bloqueio resolve o golpe uma única vez, incluindo a sequência de chutes da Chun-Li e a volta da agulha da Hornet. A guarda impede os efeitos de captura, puxão e empurrão daquele especial. A Hornet recolhe a agulha e a Chun-Li completa a animação. Uma quebra de guarda causa a paralisia de um segundo. Esses custos foram escolhidos para esta primeira versão da defesa.

| Personagem | Sprite de defesa |
|---|---|
| Hornet | 101 |
| Ryu | 102 |
| Chun-Li | 103 |
| Knight | 104 |

As quatro poses usam escala 4x e espelhamento conforme o lado do adversário. A ROM nova enviada pela equipe está em `assets/sprites_rrrgggbb.mif`, junto do binário utilizado pelo renderizador de prévias. O FPGA deve estar carregado com essa ROM para mostrar os IDs 101 a 104.

Ao terminar em vitória, empate, Lasquine ou Perfect, a tela aguarda um **novo toque em Esc** para voltar ao menu. A instrução **ESC PARA MENU** aparece com as letras da ROM. Segurar o botão usado no golpe final mantém o resultado na tela.

Execute `make test` em `software` para verificar guarda dos dois jogadores, sprites, custos, quatro especiais, quebra de guarda, recuperação após um segundo e saída manual dos resultados.

## Medições no terminal da DE1-SoC

Com o FPGA carregado e o teclado conectado, entre no diretório do projeto extraído e execute:

```bash
cd software
make
sudo ./hollow_fighters | tee -i desempenho.log
```

A cada cinco segundos o terminal mostra a tela atual e três medidas. Exemplo ilustrativo:

```text
[LUTA] 60.0 quadros/s | Teclado 8.2 ms | CPU 12.0%
```

**Quadros/s** mostra quantas vezes o jogo atualizou o quadro no ARM por segundo (meta de 60). **Teclado** mostra o tempo médio entre o pressionamento registrado e o fim do quadro no ARM. “Sem amostras” significa que ninguém pressionou uma tecla de comando naquele intervalo. **CPU** mostra quanto tempo de processador o jogo usou (100% equivale a um núcleo). Se algum quadro levar mais de 16,67 ms de processamento, uma linha adicional informa quantos passaram desse tempo. Ao sair, aparece a média da sessão inteira. A tela entre colchetes é aquela em que o intervalo terminou.

Para demonstrar as medições completas, incluindo máximas de latência e tempo por etapa, execute:

```bash
sudo ./hollow_fighters --detalhado | tee -i desempenho.log
```

O teclado é detectado automaticamente. Para escolher um dispositivo, acrescente, por exemplo, `/dev/input/event0` antes do pipe.

| Campo no terminal | Como interpretar |
|---|---|
| Quadros/s | Ciclos concluídos de entrada, lógica e apresentação no ARM por segundo real. A meta do laço é 60. |
| Quadros com envio/s | Quadros em que houve pelo menos uma escrita gráfica (fundo, paleta, sprite ou polígono). Uma tela parada pode ter zero envios mesmo com o laço a 60 Hz. |
| Passos de luta/s | Passos de física efetivamente executados por segundo da janela. Cada passo simula 10 ms. Em luta contínua o valor esperado é próximo de 100. Pausa e menus não executam esses passos. |
| CPU | Tempo de CPU do processo, somando as threads, dividido pelo tempo real. 100% corresponde a um núcleo ocupado. A espera entra no tempo real. |
| Média ms/quadro | Custo de obter a entrada, atualizar as regras, montar a cena e chamar o driver. O driver inclui a comparação com o quadro anterior e eventual espera por espaço na FIFO. |
| Pior quadro e trabalho acima de 16,67 ms | Maior duração do processamento de um quadro e número de quadros cujo trabalho ultrapassou o orçamento. O sono entre quadros fica fora dessa duração. A taxa de quadros/s inclui os intervalos e as impressões no terminal. |
| Latência média/máxima | Tempo de cada nova pressão de tecla mapeada até a cópia da entrada pelo laço e até o retorno da apresentação daquele quadro no ARM. As duas teclas de um ataque simultâneo entram como duas amostras. Repetições automáticas, solturas e teclas sem mapeamento ficam fora. Sem cliques, o terminal mostra “Teclado sem amostras”. |

Na inicialização, o terminal identifica a origem da latência. Quando o Linux aceita `EVIOCSCLOCKID`, usa-se o instante do evento do teclado no relógio monotônico do kernel. Em kernels antigos que recusam esse recurso, a amostra começa quando a thread lê a tecla. Neste caso a espera anterior à leitura fica fora da medição. O quadro que recebeu uma tecla pode ter uma ação bloqueada pelas regras ou um passo de física pendente.

**Roteiro para a demonstração.** Execute com `--detalhado` e deixe o menu parado por dez segundos. Entre na luta, movimente os dois jogadores e pressione Espaço e Enter do numpad simultaneamente. Segure uma tecla de ataque e observe que as repetições não geram novas amostras. Pause por dez segundos, retome o combate e encerre com Ctrl+C. Compare janelas inteiras de cada estado no log. Se houver estouro, o relatório destaca a etapa de maior custo médio; a média não identifica sozinha a causa de um pico. Uma conexão serial lenta também pode diminuir a taxa do laço ao imprimir os relatórios.

**Limite da medição.** O driver informa o envio à FIFO. A troca do framebuffer e a varredura VGA acontecem depois, sem confirmação por quadro para o ARM. Para registrar a frequência física do vídeo na demonstração, meça o período entre bordas equivalentes de `VGA_VS` na placa (frequência = 1 / período em segundos). Para latência até a imagem visível, é necessária uma referência externa de entrada e de exibição. Os valores de desempenho em hardware devem vir do log e da medição na própria placa.

## Fluxo implementado

1. **INTRO:** fundo azul, estrela amarela cruzando a tela, rastro branco, brilhos e HOLLOW FIGHTERS aparecendo letra por letra. Dura 9 segundos. Nenhuma tecla pula a animacao.
2. **MENU:** INICIAR ou OPCOES, selecionados pelo teclado e desenhados com as letras da ROM.
3. **OPCOES:** FACIL, NORMAL ou DIFICIL. Salvar retorna ao menu.
4. **PERSONAGENS:** grade 2x2, retratos e personagem ampliado de cada jogador. Navegar muda a escolha; confirmar trava somente aquele jogador. A proxima tela exige as DUAS confirmacoes, em qualquer ordem ou no mesmo quadro.
5. **ARENAS:** somente o P1 escolhe entre TEMPLO, DRAGAO e ESPACO e confirma.
6. **PARTIDA PRONTA:** mostra o cenario escolhido e os dois personagens parados. Este e o ponto de integracao da futura luta. Ainda nao ha movimentacao, golpes, dano, cronometro ou regras de combate.

A abertura reproduz o movimento de estrela e brilhos da referencia Game Freak com os recursos existentes. Nao reproduz o video como um arquivo na VGA. O titulo usa a fonte arcade fornecida e aparece em duas linhas para caber em 320x240.

O fundo das telas de menu e selecao usa o tilemap 3 que veio no projeto. Paineis pretos deixam os textos legiveis. As imagens do PDF serviram como referencia de distribuicao; nenhum novo cenario foi criado. `previas/telas.png` mostra as telas e `previas/introducao.gif` mostra a abertura.

## Controles

| Tela | Navegar | Confirmar | ESC |
|---|---|---|---|
| Intro | Aguarde a animacao | Sem efeito | Sem efeito |
| Menu | W/S ou cima/baixo | Espaco ou Enter | Encerra |
| Opcoes | WASD ou setas | Espaco ou Enter salva | Cancela a edicao e volta |
| Personagens P1 | WASD | Espaco | Volta ao menu |
| Personagens P2 | Setas | Enter | Volta ao menu |
| Arena | Somente P1: A/D ou W/S | Somente P1: Espaco | Volta aos personagens |
| Partida pronta | Personagens permanecem parados | Sem efeito | Volta ao menu |

Segurar uma tecla nao repete selecoes nem confirma a tela seguinte. Cada pressionamento navega uma posicao. Ctrl+C encerra pelo terminal.

Os dois jogadores podem escolher o mesmo personagem. Voltar da arena preserva as escolhas, mas exige que os dois confirmem novamente. Uma vez confirmado, o jogador nao navega mais naquela tela; ESC permite recomecar a selecao pelo menu.

## Dificuldade

| Opcao | Multiplicador para os dois jogadores | Indicacao na tela |
|---|---:|---|
| FACIL | 1x | VEL 100 |
| NORMAL | 1,6x | VEL 160 |
| DIFICIL | 5,6x | VEL 560 |

`VEL` indica porcentagem da velocidade base. NORMAL e o padrao. A escolha e preservada entre telas durante a execucao; reiniciar o programa restaura NORMAL.

A luta usa `jogo_velocidade_mil()` para aplicar a dificuldade de `jogo.partida.dificuldade` ao movimento horizontal dos dois jogadores. A opcao nao muda a duracao da introducao nem a taxa de atualizacao dos menus.

## 1. Atualizar a FPGA

**Esta versao precisa dos ajustes Verilog incluidos. Compilar somente o C sobre o FPGA antigo deixa as letras grandes demais e nao oferece a renderizacao sequencial.**

Na pasta extraida do projeto original **PBL 3 FPGA DEFINITIVA**, copie o conteudo de `fpga/` deste pacote para os caminhos correspondentes:

| Arquivo | Motivo |
|---|---|
| `Motor_sprite.v` | Leitura sequencial da ROM, transparencias, escala 1x/2x/4x e fotografia dos atributos por quadro |
| `Renderizador_quadro.v` | Novo controlador da base, sprites e troca dos framebuffers existentes |
| `Unidade_Controle.v` | Encaminha os dois bits de escala do registrador da imagem |
| `ghrd_top.v` | Integra os sinais de renderizacao, sincroniza VSYNC e mantem os dois framebuffers |
| `sprites95.v` | Mantem a IP original e corrige o caminho relativo do MIF |
| `Memoria/sprites95.mif` | Mesmos 95 sprites atualizados fornecidos pela equipe |
| `soc_system.qsf` | Mesmo projeto/pinos, acrescentando o novo modulo Renderizador_quadro |

Abra o `soc_system.qpf` original, compile o projeto no Quartus e programe a placa com o **novo** `output_files/soc_system.sof`. Depois pressione e solte **KEY[0]** para resetar a logica. So entao execute o programa C.

A pasta `fpga/` e um conjunto de substituicoes para o projeto enviado, nao um projeto Quartus independente. Os outros arquivos originais, IPs, tilemaps e tiles precisam continuar presentes. Se o projeto local tiver mudancas posteriores ao ZIP enviado, aplique as alteracoes nele sem substituir suas atribuicoes de pinos por uma versao anterior.

**Nunca adicione `tests/` ao projeto Quartus.** Ele contem ROMs sinteticas e definicoes reduzidas de IPs exclusivamente para simulacao/lint.

## 2. Compilar e executar na DE1-SoC

Copie a pasta `software/` para o Linux do HPS e execute nela:

```bash
make clean
make
sudo ./hollow_fighters
```

O programa procura um teclado evdev que ofereca WASD, setas, Espaco e Enter. Tambem e possivel informar o dispositivo:

```bash
sudo ./hollow_fighters /dev/input/event1
```

Se houver mais de um teclado compativel, o caminho explicito permite escolher qual usar. Os dois jogadores compartilham o teclado selecionado.

Para compilar em outro computador com toolchain ARM instalado:

```bash
make clean
make CC=arm-linux-gnueabihf-gcc
```

Nao reutilize os `.o` ou executaveis do prototipo anterior. O driver deste pacote usa a mesma base MMIO `0xFF200000`, FIFO no offset `0x00` e status no offset `0x04` do projeto enviado.

## Organizacao do C

| Arquivo | Responsabilidade |
|---|---|
| `main.c` | Inicializacao, loop de 60 atualizacoes/s, sinais e encerramento |
| `entrada.c/h` | Teclado nao bloqueante, pressionamentos e recuperacao de eventos perdidos |
| `jogo.c/h` | Estados, regras de navegacao, confirmacoes e dados da futura partida |
| `telas.c/h` | Posicao dos elementos de cada tela e animacao de estrelas |
| `grafico.c/h` | Montagem da cena e envio apenas dos atributos que mudaram |
| `gpu_driver.S` | MMIO e codificacao da ISA; inclui barreiras e limite de espera da FIFO |
| `gpu_isa.h` | Assinaturas das funcoes Assembly |

A tabela de funcoes de `jogo.c` faz o despacho do estado ativo, mantendo a ideia do prototipo enviado. As transicoes ficam em `jogo_transicionar()`. Os dados da futura luta estao juntos em `DadosPartida`.

## Escalas e compatibilidade da ISA

Um sprite ampliado 4x ocupa 64x64 pixels no framebuffer. Isso serve para os personagens, mas impediria escrever FIGHTERS na mesma linha. Por isso, cada instancia agora seleciona sua escala.

O formato das instrucoes de 32 bits e seus opcodes permanecem iguais. A extensao usa bits antes ignorados no **conteudo do registrador da imagem**:

| Bits do registrador | Conteudo |
|---|---|
| 6:0 | ID da imagem, de 0 a 94 |
| 8:7 = 00 | Escala 4x, igual ao comportamento anterior |
| 8:7 = 01 | Escala 1x, letras e numeros pequenos |
| 8:7 = 10 | Escala 2x, titulo e retratos |
| 8:7 = 11 | Escala 4x |

Na interface Assembly, X/Y continuam em unidades da escala escolhida. `grafico.c` recebe coordenadas em pixels 320x240 e faz a divisao por 1, 2 ou 4 antes de empacotar. Posicoes de sprites ampliados sao arredondadas para baixo ao multiplo da escala.

O terceiro argumento de `asm_spr_criar()` e o **numero do registrador**, nao o ID da imagem. Exemplo de uma estrela pequena na instancia 0:

```c
asm_load_reg(7, (120u << 8) | 80u);   /* X/Y em escala 1x */
asm_load_reg(6, 55u | (1u << 7));     /* imagem 55, escala 1x */
asm_spr_criar(7, 0, 6, 1, 0, 0);    /* R7 XY, instancia 0, R6 imagem */
```

O banco do ZIP fornecido armazena efetivamente 24 bits por registrador; os campos usados cabem nesse tamanho. A `ghrd_top` explicita a extensao por zeros na ligacao com as portas de 32 bits da UC.

Os indices 0..63 sao instancias simultaneas, independentes dos IDs 0..94 da ROM. IDs maiores sao desenhados depois. Pixel 00 de sprite nao escreve no framebuffer. O MIF continua com DEPTH 32768, como a IP de endereco de 15 bits enviada.

Os textos usam somente A-Z, numeros e espacos. Por isso aparecem OPCOES, FACIL e CHUNLI, sem acentos/hifen. Letras 59..84 e numeros 85..94 seguem a tabela atualizada; a estrela amarela e 55 e o brilho branco e 56.

## Testes e previas

Em um computador com GCC:

```bash
cd software
make test
make previas
```

`make previas` requer Python 3 e Pillow. As imagens e o GIF sao reconstruidos dos atributos realmente enviados por `grafico.c`, usando os mesmos sprites e tiles. O simulador de comandos nao faz parte do executavel da placa.

Com Verilator e compilador C++ instalados:

```bash
cd tests
make rtl
make lint
```

Os testes cobrem tempo/teclas da abertura, cancelamento e persistencia de opcoes, confirmacoes em ambas as ordens, confirmacoes simultaneas, bloqueio do jogador confirmado, escolha do mesmo personagem, controles exclusivos da arena, limpeza de sprites antigos e todas as combinacoes de personagens. O maior consumo medido e **61/64 instancias**.

As simulacoes RTL verificam ROM com endereco/saida registrados, transparencia, prioridade entre instancias 0 e 63, imagem 94, escalas, espelhos, corte nas bordas, atributos congelados por quadro, integracao UC/banco/motor e os 76800 pixels da base antes dos sprites. O controlador troca o framebuffer somente apos terminar o desenho e receber uma borda de VSYNC.

O programa foi compilado para ARMv7 Cortex-A9/Linux com ABI hard-float. Os testes C e as simulacoes passaram neste ambiente. **Ainda falta compilar/sintetizar o projeto completo no Quartus e testar a execucao na DE1-SoC.** As previas nao comprovam timing, recursos ou a taxa de quadros na placa. O lint usa definicoes reduzidas para IPs do fabricante e pode apresentar avisos dos modulos originais.
