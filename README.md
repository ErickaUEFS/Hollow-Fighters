# Hollow Fighters — Jogo de luta em plataforma ARM/FPGA

### Universidade Estadual de Feira de Santana (UEFS) | MI de Sistemas Digitais

---

## Sumário

- [Introdução](#introdução)
- [Requisitos e características do projeto](#requisitos-e-características-do-projeto)
- [Recursos utilizados](#recursos-utilizados)
- [Pré-requisitos](#pré-requisitos)
- [Como instalar e executar](#como-instalar-e-executar)
- [Como jogar](#como-jogar)
- [Metodologia](#metodologia)
- [Evolução do coprocessador gráfico](#evolução-do-coprocessador-gráfico)
- [Testes](#testes)
  - [Testes da lógica do jogo](#1-testes-da-lógica-do-jogo)
  - [Simulações de hardware](#2-simulações-de-hardware)
  - [Avaliação de desempenho](#3-avaliação-de-desempenho)
  - [Utilização dos recursos da FPGA](#4-utilização-dos-recursos-da-fpga)
- [Resultados](#resultados)
  - [Abertura e interfaces](#1-abertura-e-interfaces)
  - [Mecânicas de combate](#2-mecânicas-de-combate)
  - [Controle da partida](#3-controle-da-partida)
  - [Resultados do combate](#4-resultados-do-combate)
  - [Partida completa](#5-partida-completa)
- [Limitações e melhorias possíveis](#limitações-e-melhorias-possíveis)
- [Conclusão](#conclusão)
- [Referências](#referências)
- [Colaboradores](#colaboradores)

## Introdução

O **Hollow Fighters** é um jogo de luta para dois jogadores, desenvolvido em linguagem de programação C para a plataforma DE1-SoC. A aplicação utiliza um [coprocessador gráfico programável](https://github.com/ErickaUEFS/Coprocessador-Grafico-Programavel), implementado em Verilog, com conjunto de instruções (ISA) próprio de 32 bits e interface de acesso em Assembly ARM.

A lógica do jogo é executada no processador ARM do HPS (*Hard Processor System*) sob o sistema operacional Linux, responsável pelo gerenciamento dos recursos computacionais e dos dispositivos de entrada. O coprocessador, implementado na FPGA, realiza a composição gráfica e gera o sinal VGA. A comunicação entre o processador ARM e o coprocessador gráfico ocorre por meio de entrada/saída mapeada em memória (MMIO). O driver em Assembly ARM disponibiliza funções que permitem à aplicação em C enviar instruções ao coprocessador gráfico sem acessar diretamente os registradores do hardware.

O sistema contempla navegação por menus, seleção de personagens e arenas, níveis de dificuldade e combate com movimentação, ataques, defesa e golpes especiais. A implementação integra máquinas de estados, execução concorrente, sincronização por exclusão mútua e gerenciamento de recursos gráficos.

### Estrutura do repositório

| Diretório | Conteúdo |
|---|---|
| `fpga/` | Projeto completo Quartus, código RTL, IPs, ROMs, `.sof` e relatórios originais. |
| `software/` | Código C, driver Assembly ARM, cabeçalhos e Makefile. |
| `assets/` | Recursos gráficos do pacote de software. |
| `tests/` | Testes automatizados da lógica do jogo em C e simulações dos módulos de hardware do coprocessador gráfico. |
| `fpga_testes/` | Módulos em Verilog utilizados nos testes de simulação do coprocessador gráfico. |
| `previas/` | Pré-visualizações e dados de cenas. |
| `docs/` | Evidências e documentos originais de validação. |


## Requisitos e características do projeto

O desenvolvimento do Hollow Fighters considera os requisitos de integração entre hardware e software, as funcionalidades necessárias à realização das partidas e as condições de desempenho do sistema.

- **Plataforma de execução:** funcionamento na DE1-SoC, com a aplicação executada no processador ARM sob o sistema operacional Linux e a geração do sinal VGA realizada pela FPGA.

- **Arquitetura do sistema:** organização em três camadas, constituídas pela aplicação em C, pelo driver em Assembly ARM e pelo coprocessador gráfico desenvolvido em Verilog.

- **Comunicação entre hardware e software:** acesso ao coprocessador exclusivamente por meio das funções disponibilizadas pelo driver, sem manipulação direta dos registradores do hardware pela aplicação em C.

- **Interface do jogo:** disponibilização de abertura animada, menu inicial, configurações de dificuldade, seleção de personagens e arenas, tela de combate, pausa e apresentação do resultado.

- **Mecânica de combate:** interação entre dois jogadores, contemplando movimentação, saltos, colisões, ataques normais e especiais, defesa e gerenciamento de vida e energia.

- **Controle dos jogadores:** processamento de comandos simultâneos por meio de um teclado USB, com teclas específicas para cada jogador.

- **Controle da partida:** gerenciamento do tempo de combate, pausa, retomada, determinação do vencedor e possibilidade de iniciar novas partidas.

- **Processamento gráfico:** composição das imagens utilizando sprites, tiles, polígonos e paletas de cores, sem utilização de bibliotecas gráficas externas para renderização durante a execução do jogo.

- **Compatibilidade:** manutenção das operações gráficas do coprocessador original, com adaptações nos formatos das instruções necessárias à implementação do jogo.

- **Taxa de atualização:** frequência mínima de 30 atualizações da lógica por segundo, com meta de 60 atualizações por segundo.

- **Tempo de resposta:** processamento dos comandos dos jogadores em um intervalo máximo de 100 ms.

- **Estabilidade do vídeo:** exibição contínua das imagens, sem perda de sincronismo durante a execução.

- **Reprodutibilidade:** disponibilização dos códigos-fonte, dos arquivos de configuração do hardware e das instruções necessárias à compilação e à execução do projeto.

O atendimento aos critérios de desempenho e estabilidade é analisado nas seções [Testes](#testes) e [Resultados](#resultados). As adaptações de escopo, as funcionalidades não implementadas e as restrições do sistema são apresentadas na seção [Limitações e melhorias possíveis](#limitações-e-melhorias-possíveis).

## Recursos utilizados

| Recurso | Aplicação |
|---|---|
| DE1-SoC — ARM Cortex-A9 e Cyclone V | Execução do jogo e implementação do coprocessador |
| Verilog e Quartus Prime Lite | Descrição, síntese e programação do hardware |
| Platform Designer (Qsys) | Integração da interface MMIO com o HPS |
| C, Assembly ARMv7, GCC e Make | Desenvolvimento e compilação do software e do driver |
| Linux, evdev e Pthreads | Aquisição de entradas e execução concorrente |
| ROMs MIF, tilemaps HEX e paleta RGB | Armazenamento e representação dos recursos gráficos |
| GCC, GPU simulada e Verilator | Testes de software e simulações RTL |
| SSH, SCP e GitHub | Transferência, versionamento e documentação |


## Pré-requisitos

- Kit de desenvolvimento DE1-SoC (Cyclone V, dispositivo 5CSEMA5F31C6), com Linux embarcado no HPS e acesso à ponte HPS–FPGA.
- Quartus Prime Lite Edition com suporte à família Cyclone V. 
- Cabo USB-Blaster para programação da FPGA, monitor VGA e teclado USB com teclas W-A-S-D, setas e Enter do teclado numérico.
- GCC para ARMv7/Linux, GNU Make e acesso ao terminal da placa com permissões para `/dev/mem` e `/dev/input/eventN`.
- Para transferência pela rede: SSH e SCP. Para testes em computador: GCC.

## Como instalar e executar

A instalação e a execução do Hollow Fighters envolvem duas etapas, correspondentes à implementação do hardware e à execução do software na plataforma DE1-SoC.

Na primeira etapa, a FPGA é configurada com o circuito digital do coprocessador gráfico por meio do arquivo .sof, gerado pelo Quartus Prime e disponibilizado no diretório fpga/. Após a configuração, o coprocessador estará apto a receber instruções gráficas do processador ARM e gerar as imagens exibidas no monitor VGA.

Na segunda etapa, os arquivos do diretório software/, que incluem a aplicação em C e o driver em Assembly ARM, devem ser transferidos para o ambiente Linux da placa, compilados e executados. A aplicação é responsável pelo processamento das entradas do teclado, pela lógica do jogo e pelo envio de instruções ao coprocessador gráfico.

### 1. Configuração do coprocessador gráfico na FPGA

1. Acessar o [repositório do Hollow Fighters](https://github.com/ErickaUEFS/Hollow-Fighters), selecionar **Code > Download ZIP** e extrair os arquivos no computador.
2. Conectar a placa DE1-SoC ao computador por meio da interface USB-Blaster e ligar a placa.
3. Abrir o Quartus Prime e acessar **Tools > Programmer**.
4. Em **Hardware Setup**, selecionar o USB-Blaster.
5. Em **Add File**, selecionar o arquivo `fpga/output_files/soc_system.sof`, disponibilizado no repositório.
6. Marcar a opção **Program/Configure** e clicar em **Start** para configurar a FPGA.
7. Conectar o monitor à saída VGA e o teclado à porta USB da placa.
8. Inicializar o sistema operacional Linux da placa, assegurando que a interface de comunicação entre o HPS e a FPGA esteja habilitada.

### 2. Compilação e execução do jogo na DE1-SoC

Após configurar o coprocessador gráfico na FPGA, é necessário transferir os arquivos do jogo para o sistema operacional Linux da placa, compilar o código-fonte e executar a aplicação.

#### Transferência dos arquivos para a DE1-SoC

1. Acessar a pasta em que o arquivo ZIP do repositório foi baixado e extrair seu conteúdo.
2. Abrir a pasta extraída `Hollow-Fighters-main`, que contém os diretórios `fpga/`, `software/`, `assets/`, entre outros.
3. Abrir um terminal nesse diretório. No Windows, clicar com o botão direito do mouse em um espaço vazio da pasta e selecionar **Abrir no Terminal**.
4. Com o computador e a placa DE1-SoC conectados à mesma rede, executar o seguinte comando:

```bash
scp -r software usuario@192.168.1.100:~/
```

Substituir `usuario` pelo nome de usuário do Linux da placa e `192.168.1.100` pelo endereço IP da DE1-SoC.

Caso seja solicitada uma senha, informar a senha do usuário do Linux da placa. Após a conclusão da transferência, o diretório `software/` estará disponível na pasta pessoal desse usuário na DE1-SoC.

#### 2.3. Compilação do jogo

Acessar o diretório transferido para a placa:

```bash
cd ~/software
```

Remover possíveis arquivos de compilações anteriores:

```bash
make clean
```

Compilar o jogo:

```bash
make
```

Ao término da compilação, será gerado o arquivo executável `hollow_fighters`.

#### 2.4. Execução do jogo

Com o monitor conectado à saída VGA e o teclado USB conectado à placa, executar:

```bash
sudo ./hollow_fighters
```

O comando `sudo` permite executar a aplicação com as permissões necessárias para acessar os dispositivos de entrada e os registradores do coprocessador gráfico.

O programa identifica automaticamente um teclado compatível e inicia o jogo, cuja interface gráfica será exibida no monitor VGA.

Para conhecer os controles e as regras da partida, consultar a seção **Como jogar**.

Para encerrar a aplicação, pressionar `Ctrl+C` no terminal utilizado para iniciar o jogo.

## Como jogar

A abertura dura nove segundos e não pode ser pulada. No menu, W/S ou ↑/↓ selecionam **INICIAR** ou **OPCOES**, e Espaço ou Enter numérico confirmam a opção. Em opções, é possível alterar a dificuldade. Cada jogador seleciona e confirma seu personagem de forma independente. Após as duas confirmações, o P1 escolhe a arena e inicia o combate com Espaço.

| Ação durante a luta | Jogador 1 | Jogador 2 |
|---|---|---|
| Andar para a esquerda | A | ← |
| Andar para a direita | D | → |
| Pular | W | ↑ |
| Defender (segurar) | S | ↓ |
| Atacar / especial | Espaço | Enter numérico |
| Pausar / retomar | Esc | Esc |

Na pausa, W/S ou ↑/↓ alternam entre **CONTINUAR** e **MENU**; Espaço ou Enter numérico confirmam. Na tela de resultado, um novo pressionamento de Esc retorna ao menu, conforme a versão de software de 17/11.

Os jogadores podem escolher entre quatro personagens: Hornet, Ryu, Chun-Li e Knight. As partidas podem ser realizadas em cinco arenas: Templo, Lua, Espaço, Castelo e Cidade Toro.

O jogo disponibiliza três níveis de dificuldade — Fácil, Normal e Difícil — que determinam a velocidade de deslocamento horizontal de ambos os lutadores, correspondendo a 70, 112 e 392 pixels por segundo, respectivamente.


## Metodologia

### 1. Arquitetura do sistema

A organização do jogo separa a lógica de aplicação da execução das operações gráficas. O ARM determina o que acontece na partida e quais objetos devem ser exibidos. A FPGA busca e executa as instruções gráficas, compõe a imagem e controla a saída VGA. Essa divisão aplica o princípio de abstração da interface hardware/software discutido por Patterson e Hennessy [1].

```mermaid
flowchart LR
    K[Teclado USB] --> E[evdev / entrada.c]
    E --> M[main.c]
    M --> J[jogo.c / luta.c]
    J --> T[telas.c]
    T --> G[grafico.c]
    G --> D[gpu_driver.S]
    D -->|MMIO| F[FIFO / UC]
    F --> R[Motores gráficos]
    R --> V[VGA]
```

*Figura 1 — Fluxo de informações entre a entrada do usuário, a aplicação no ARM e o coprocessador na FPGA.*

### 2. Organização dos módulos de software

Os arquivos com extensão `.c` contêm a implementação das funções, enquanto os arquivos de cabeçalho (`.h`) apresentam as declarações de funções, constantes e estruturas de dados utilizadas na comunicação entre os módulos. O arquivo `.S` contém as rotinas implementadas em Assembly ARM.

| Arquivo | Responsabilidade |
|---|---|
| `main.c` | Inicializa os componentes do jogo, coordena o ciclo principal de execução, controla a frequência de atualização e realiza o encerramento da aplicação. |
| `entrada.c` / `entrada.h` | Realizam a leitura dos comandos do teclado, identificam as teclas pressionadas e mantêm essas informações disponíveis para a lógica do jogo. |
| `jogo.c` / `jogo.h` | Definem os estados do jogo, controlam as transições entre as telas e armazenam as informações relacionadas aos jogadores e à partida. |
| `luta.c` | Implementa as regras do combate, incluindo movimentação, gravidade, colisões, ataques, defesa, vida e energia, além de definir os elementos gráficos da tela de luta. |
| `telas.c` / `telas.h` | Selecionam e organizam os elementos gráficos que compõem a tela correspondente ao estado atual do jogo. |
| `grafico.c` / `grafico.h` | Organizam os elementos gráficos de cada cena e encaminham ao driver as instruções necessárias para atualizar a imagem. |
| `gpu_isa.h` | Declara as funções do driver em Assembly que podem ser chamadas pelos módulos escritos em C. |
| `gpu_driver.S` | Implementa as funções responsáveis pela codificação e transmissão das instruções ao coprocessador gráfico. |
| `desempenho.c` / `desempenho.h` | Realizam as medições de desempenho da aplicação, considerando a taxa de atualização, o tempo de processamento, a latência dos comandos e a utilização do processador. |
| `Makefile` | Automatiza a compilação dos arquivos, a geração do executável e a execução dos testes de software. |

### 3. Comunicação teclado–placa e concorrência

O módulo de entrada utiliza a interface `evdev` do Linux. O teclado é acessado por `/dev/input/eventN`, e os eventos são lidos como estruturas `input_event`. São mantidos dois vetores: `segurada`, para ações contínuas como caminhar e defender, e `pressionada`, para ações pontuais como atacar, pular e confirmar opções. A repetição automática do Linux não gera novos cliques.

O software utiliza duas threads POSIX executadas no mesmo processo. A thread de entrada utiliza as funções poll() e read() para receber os eventos do teclado independentemente do ciclo principal do jogo. A thread principal obtém uma cópia dos comandos recebidos, atualiza a lógica do jogo e envia as instruções gráficas ao coprocessador. Essa organização permite registrar pressionamentos rápidos de teclas, mesmo quando ocorrem entre duas atualizações consecutivas.

O acesso aos dados compartilhados entre as threads é protegido por um mecanismo de exclusão mútua (pthread_mutex). Dessa forma, a cópia dos dados e a limpeza dos registros de pressionamento ocorrem sem interferência simultânea da outra thread, evitando inconsistências nas informações. Essa abordagem fundamenta-se nos conceitos de threads, regiões críticas e exclusão mútua apresentados por Tanenbaum e Bos [2].

```mermaid
flowchart LR
    E[Thread leitora] -->|Registra eventos| P[Entrada pendente]
    P -->|Cópia e limpeza dos cliques| M[Thread principal]
    L[Mutex] -. Protege .-> P
    M --> J[Lógica e cena]
```

*Figura 2 — Comunicação entre as threads por memória compartilhada e exclusão mútua.*

### 4. Máquina de estados finitos

A máquina de estados finitos controla o fluxo do jogo, determinando quais ações devem ser executadas em cada etapa. Os estados são definidos em `jogo.h`, enquanto a função `jogo_atualizar()`, em `jogo.c`, seleciona a rotina correspondente ao estado atual. Os estados de luta, pausa e resultado são tratados pela função `luta_atualizar()`. As transições são realizadas por `jogo_transicionar()`, que reinicia o contador de tempo do estado e prepara os dados necessários à próxima etapa.

O diagrama a seguir apresenta os estados do jogo e as condições necessárias para realizar cada transição.

```mermaid
flowchart TD
    I[ABERTURA] -->|9 segundos| M[MENU]
    M -->|Opções| O[OPÇÕES]
    O -->|Confirmar ou Esc| M
    M -->|Iniciar| P[SELEÇÃO DE PERSONAGENS]
    P -->|Esc| M
    P -->|Ambos os jogadores confirmam| A[SELEÇÃO DE ARENA]
    A -->|Esc| P
    A -->|Espaço| L[LUTA]
    L -->|Esc| S[PAUSA]
    S -->|Continuar ou Esc| L
    S -->|Retornar ao menu| M
    L -->|Nocaute ou fim do tempo| R[RESULTADO]
    R -->|Esc| M
```

*Figura 3 — Máquina de estados do jogo e suas condições de transição.*

O significado de cada comando depende do estado atual. Por exemplo, a tecla W permite saltar durante o combate e navegar entre as opções durante a pausa. Nesse último estado, a aplicação permanece em execução, mas interrompe a atualização dos movimentos dos personagens e do cronômetro da partida. Essa organização aplica os conceitos de máquinas de estados finitos apresentados por Patterson e Hennessy [1], seção A.10, ao controle da aplicação em software.

### 5. Mecânicas do combate

A função `luta_iniciar()` posiciona os lutadores em lados opostos da arena, inicializa seus atributos e estabelece a duração da partida em 99 segundos. A função `passo()` atualiza a lógica do combate em intervalos fixos de 10 ms, processando os comandos dos jogadores, a movimentação, os ataques, a defesa e as colisões.

A velocidade de deslocamento horizontal é determinada pela dificuldade selecionada. A trajetória dos saltos, tanto verticais quanto acompanhados de deslocamento horizontal, fundamenta-se nas equações horárias do movimento de um projétil. A implementação utiliza um impulso vertical inicial de −330 pixels/s e uma aceleração gravitacional de 550 pixels/s², atualizando a posição e a velocidade vertical a cada passo da simulação. O chão da arena, definido pela constante `CHAO = 152`, estabelece o limite inferior da coordenada Y dos personagens. Ao atingir esse limite, a velocidade vertical é zerada, encerrando a queda.

A detecção de colisões considera as características de cada golpe. No slash, são verificadas as regiões correspondentes aos pixels visíveis do arco de ataque em relação à área atingível do adversário. Dessa forma, o dano é aplicado somente quando ocorre a sobreposição dessas regiões, conforme demonstrado na seção [Resultados](#resultados).

As principais regras do combate são apresentadas a seguir:

| Mecânica | Regra |
|---|---|
| Vida | 100 pontos por jogador. |
| Ataque normal | 4 pontos de dano e duração de 360 ms. |
| Energia | 10 pontos por acerto no chão, 14 no ar e 18 em contra-ataques realizados em até 250 ms. |
| Ataque especial | Disponível quando a energia atinge 100 pontos, consumindo toda a barra e causando até 8 pontos de dano. |
| Defesa | Consome 10 pontos de energia para bloquear ataques normais e 20 para bloquear completamente ataques especiais. |
| Resultado | Vitória, empate, Perfect (vitória sem sofrer dano) ou Lasquinê (vitória por nocaute com ataque especial). |

Cada personagem possui um ataque especial próprio: Hornet utiliza uma agulha para puxar o adversário, Ryu lança o Hadouken, Chun-Li executa uma sequência de chutes e Knight empurra o oponente.

### 6. Composição gráfica e comunicação com o coprocessador

Após a atualização da lógica do jogo, a função `telas_montar()` seleciona os elementos gráficos da tela correspondente ao estado atual. Durante o combate, `luta_montar()` determina as posições e animações dos lutadores, as barras de vida e energia e o cronômetro.

Esses elementos são organizados na estrutura `Cena`, que comporta até 64 sprites, oito polígonos e um plano de fundo. A função `grafico_apresentar()` compara a cena atual com a anterior, enviando ao coprocessador apenas as instruções referentes aos elementos modificados. Essa estratégia reduz a quantidade de informações transmitidas entre o ARM e a FPGA.

O driver em Assembly converte as chamadas de funções em instruções de 32 bits e as encaminha à fila de instruções (FIFO) do coprocessador. Antes de cada transmissão, é verificada a disponibilidade de espaço na fila, evitando o envio de instruções quando ela está cheia.

Na FPGA, a Unidade de Busca recupera as instruções da fila, enquanto a Unidade de Controle identifica a operação solicitada e aciona o circuito responsável por sua execução. As imagens são renderizadas em uma memória de quadro (framebuffer) diferente daquela utilizada para exibição. A troca entre essas memórias ocorre de forma sincronizada com o sinal VSYNC, evitando a exibição de quadros parcialmente desenhados.

## Evolução do coprocessador gráfico

A implementação do Hollow Fighters exigiu alterações no coprocessador gráfico original para ampliar a quantidade de elementos exibidos simultaneamente e possibilitar a composição das telas e animações do jogo.

### 1. Alterações no hardware

| Recurso | Versão anterior | Versão atual |
|---|---|---|
| Sprites simultâneos | 32 | 64 |
| Imagens armazenadas | 32 | 105 |
| Escala dos sprites | Sem seleção individual | 1×, 2× e 4× |
| Quantidade de tilemaps | 4 | 6 |
| Identificação dos tiles | 9 bits | 10 bits |
| Renderização dos sprites | Associada às coordenadas do vídeo | Sequencial, sprite por sprite |
| Atributos dos sprites | Configuração das instâncias | Cópia dos atributos no início da renderização |
| Medição de FPS na FPGA | Indisponível pela interface FPS1 | Contagem das trocas de framebuffer por segundo |

A ampliação da quantidade de sprites e imagens permitiu representar simultaneamente personagens, animações, efeitos, textos e indicadores da partida.

O motor de sprites passou a realizar a renderização sequencial dos objetos, desconsiderando os pixels transparentes. Os sprites de maior índice são desenhados posteriormente, permitindo controlar a sobreposição dos elementos gráficos.

### 2. Alterações no conjunto de instruções e no driver

Os nove códigos de operação (opcodes) do coprocessador original foram preservados. Entretanto, os formatos das instruções relacionadas aos sprites foram modificados para comportar a ampliação dos recursos gráficos.

| Campo da instrução | Versão anterior | Versão atual |
|---|---|---|
| Índice do sprite | 5 bits `[23:19]` | 6 bits `[23:18]` |
| Seleção da imagem | Identificador direto de 5 bits | Registrador fonte de 3 bits `[16:14]` |
| Identificador da imagem no registrador | — | 7 bits `[6:0]` |
| Seleção da escala | — | 2 bits `[8:7]` |

Os códigos `01`, `10` e `00`/`11` correspondem às escalas 1×, 2× e 4×, respectivamente.

O driver em Assembly também foi modificado para realizar internamente o mapeamento dos endereços do coprocessador, eliminando a necessidade de a aplicação em C manipular diretamente esses endereços.

A interface de comunicação passou a disponibilizar os seguintes registradores:

| Endereço | Finalidade |
|---|---|
| `0xFF200000` | Envio de instruções à FIFO. |
| `0xFF200004` | Consulta da disponibilidade da FIFO. |
| `0xFF200008` | Leitura da taxa de quadros da FPGA. |
| `0xFF20000C` | Identificação da disponibilidade do recurso de medição de FPS. |

## Testes

### 1. Testes da lógica do jogo

Os testes executam as funções originais de `jogo.c` e `luta.c` em um computador Linux. Os comandos do teclado são fornecidos pelo próprio programa de teste, enquanto `gpu_mock.c` substitui as funções do driver gráfico. Dessa forma, é possível verificar a movimentação, o dano, a defesa e as transições de estado sem depender da FPGA.

Por exemplo, o trecho de `tests/teste_luta.c` verifica se um ataque normal reduz a vida do adversário de 100 para 96 pontos, mesmo quando a tecla de ataque permanece pressionada. A função `assert()` interrompe o teste caso o resultado seja diferente do esperado.

```c
start(&j, RYU);
e.pressionada[KEY_SPACE] = 1;
e.segurada[KEY_SPACE] = 1;
tick(&j, 150);
assert(j.luta.lutador[1].vida == 9600);
assert(j.luta.lutador[0].energia == 10);
```

Na reexecução dos testes em computador, a partir da raiz do repositório, foi utilizado:

```bash
cd software
make test
```

```text
OK: especiais, dano, clique, pausa, pulo, resultados, pulsos e thread.
OK: guarda dos dois jogadores, quatro especiais, quebra e resultado por Esc.
```

Os testes de combate e defesa foram aprovados. O teste de desempenho automatizado apresentou erro de ligação por ausência da função simulada `asm_gpu_ler_fps()`.

Para complementar a verificação, foram executados cenários específicos com registro dos valores obtidos e geração de imagens a partir das funções gráficas originais do jogo.

| Cenário | Resultado esperado | Resultado obtido |
|---|---|---|
| Ataque normal | Vida do alvo: 96; energia do atacante: 10 | 96; 10 |
| Defesa de ataque normal | Vida: 100; energia restante: 10 | 100; 10 |
| Salto e aterrissagem | Altura entre 95 e 100 pixels; retorno a Y = 152 | 97,35 pixels; Y = 152 |
| Pausa | Cronômetro inalterado | 98.500 ms antes e depois |
| Vitória e Perfect | Resultado correspondente à condição de vitória | Ambos confirmados |
| Partida completa | P1 vence por especial sem sofrer dano | P1: 100; P2: 0; Lasquinê e Perfect |

![Saída dos testes lógicos](docs/evidencias/resultado-testes-software.png)

*Valores obtidos na execução dos cenários de teste em Linux, apresentados em formato visual.*

O código utilizado para gerar as evidências está em [`tests/visualizacao/`](tests/visualizacao/README.md), com instruções para reprodução. As animações resultantes são apresentadas na seção [Resultados](#resultados).

### 2. Simulações de hardware

As simulações com o Verilator verificam o comportamento dos circuitos descritos em Verilog, utilizando os arquivos de teste `tb_sprite.sv`, `tb_quadro.sv` e `tb_uc.sv`. São verificadas a renderização dos sprites, a troca das memórias de quadro e a comunicação entre os módulos de controle.

```bash
cd tests
make rtl
make lint
```

O registro de validação dos módulos de referência indica aprovação das simulações. A validação integral do hardware é complementada pela execução na placa.

### 3. Avaliação de desempenho

![Medições de desempenho](docs/evidencias/metricas.jpeg)

*Registro das medições durante a execução na DE1-SoC.*

| Indicador | Resultado observado |
|---|---:|
| Taxa de atualização no ARM | 60,0 quadros/s |
| Taxa de quadros na FPGA (registro da apresentação) | 59–60 quadros/s |
| Tempo médio de resposta durante o combate | 6,9–13,7 ms |
| Utilização da CPU durante o combate | 0,3–0,4% |

A taxa de atualização registrada supera o mínimo de 30 atualizações por segundo. Os tempos de resposta correspondem às médias até a conclusão do processamento no ARM; a latência máxima até a exibição no monitor não foi medida integralmente.

### 4. Utilização dos recursos da FPGA

A compilação no Quartus foi concluída com sucesso. A ampliação dos recursos gráficos resultou na seguinte ocupação do hardware:

| Recurso | Versão anterior | Versão atual |
|---|---:|---:|
| Módulos lógicos (ALMs) | 6.880 (21%) | 7.391 (23%) |
| Registradores | 7.388 | 10.461 |
| Bits de memória | 2.025.984 (50%) | 2.353.152 (58%) |
| Blocos RAM | 254 (64%) | 294 (74%) |
| Blocos DSP | 87 (100%) | 87 (100%) |

A análise de temporização registra margem negativa de −6,129 ns; portanto, ainda há caminhos que não atendem às restrições de tempo. [Relatório de compilação](docs/evidencias/fitter-fase3.txt) e [análise de temporização](docs/evidencias/timing-fase3.txt).

## Resultados

### 1. Abertura e interfaces

![Abertura animada](previas/introducao.gif)

*Animação de abertura — pré-visualização em software.*

![Interfaces do jogo](previas/telas.png)

*Menus, opções, seleção de personagens e arenas — pré-visualizações do desenvolvimento.*

### 2. Mecânicas de combate

![Alcance do slash](docs/evidencias/Hollow_Fighters_Colisoes.gif)

*Alcance do slash: comparação entre um golpe que atinge o adversário e outro que não o alcança — ilustração da colisão.*

![Ataque normal](docs/evidencias/sim_ataque.gif)

*Ataque normal: redução da vida do adversário de 100 para 96 pontos — teste em software.*

![Defesa](docs/evidencias/sim_defesa.gif)

*Defesa: bloqueio do ataque com consumo de energia e preservação da vida — teste em software.*

![Salto](docs/evidencias/sim_salto.gif)

*Salto com deslocamento horizontal e retorno ao chão da arena — teste em software.*

### 3. Controle da partida

![Pausa e retomada](docs/evidencias/sim_pausa.gif)

*Pausa e retomada: interrupção temporária da luta e do cronômetro — teste em software.*

### 4. Resultados do combate

![Vitória](docs/evidencias/sim_vitoria.gif)

*Vitória por nocaute com ataque normal — teste em software.*

![Perfect](docs/evidencias/sim_perfect.gif)

*Perfect: vitória sem sofrer dano — teste em software.*

![Lasquinê](docs/evidencias/lasquine_real.gif)

*Lasquinê: vitória com ataque especial — gravação real da execução na DE1-SoC.*

![Empate](docs/evidencias/empate.jpeg)

*Resultado de empate exibido no monitor VGA durante a execução na DE1-SoC.*

### 5. Partida completa

![Trecho de partida na placa](docs/evidencias/partida_real.gif)

*Trecho integral do vídeo registrado na DE1-SoC, com o especial da Hornet e o resultado da luta.*

![Partida completa](docs/evidencias/sim_partida_completa.gif)

*Partida completa de Ryu contra Knight, da inicialização ao nocaute com Hadouken, resultando em Lasquinê e Perfect — execução automatizada da lógica do jogo, com pré-visualização das cenas.*

## Limitações e melhorias possíveis

Apesar dos recursos implementados, foram identificadas limitações e possibilidades de aprimoramento:

- **Recursos gráficos:** as imagens de sprites e tiles são armazenadas previamente nas memórias da FPGA, sem possibilidade de carregamento dinâmico durante a execução.
- **Compatibilidade:** as alterações nos formatos das instruções de sprites exigem a adaptação de aplicações desenvolvidas para a versão anterior do coprocessador.
- **Tratamento de erros:** possibilidade de ampliar a identificação de comandos e parâmetros inválidos pelo driver.
- **Desempenho:** realização de medições prolongadas, incluindo utilização da CPU, latência máxima e tempo de resposta até a exibição no monitor.
- **Hardware:** otimização dos caminhos críticos do circuito e redução da utilização dos recursos da FPGA.

## Conclusão

O Hollow Fighters demonstra a aplicação de um coprocessador gráfico programável em um sistema interativo desenvolvido para a plataforma DE1-SoC.

A integração entre a aplicação em C, o driver em Assembly ARM e o hardware em Verilog possibilitou distribuir o processamento entre o ARM e a FPGA, permitindo que a lógica do jogo e a renderização das imagens fossem executadas por componentes distintos.

A ampliação dos recursos gráficos do coprocessador possibilitou a implementação das interfaces, dos personagens, das animações e das mecânicas de combate. Os resultados experimentais demonstram uma taxa de atualização de aproximadamente 60 quadros por segundo, evidenciando a viabilidade da arquitetura adotada, embora ainda existam oportunidades de aprimoramento na validação e na utilização dos recursos de hardware.

## Referências

1. PATTERSON, David A.; HENNESSY, John L. *Computer Organization and Design: The Hardware/Software Interface*. ARM Edition. Morgan Kaufmann, 2017.
2. TANENBAUM, Andrew S.; BOS, Herbert. *Sistemas Operacionais Modernos*. 4. ed. São Paulo: Pearson Education do Brasil, 2016.
3. TOCCI, Ronald J.; WIDMER, Neal S.; MOSS, Gregory L. *Sistemas Digitais: princípios e aplicações*. 12. ed. São Paulo: Pearson Education do Brasil, 2023.
4. TANENBAUM, Andrew S.; AUSTIN, Todd. *Organização Estruturada de Computadores*. 6. ed. São Paulo: Pearson Prentice Hall, 2013.
5. [Coprocessador Gráfico Programável em FPGA](https://github.com/ErickaUEFS/Coprocessador-Grafico-Programavel). Repositório GitHub.
6. ALMEIDA, Ericka; QUEIROZ, Felipe; LEÃO, Gustavo. *Hollow Fighters: desenvolvimento de software para o coprocessador gráfico em FPGA*. Apresentação técnica, 2026.


## Colaboradores

- [Ericka Almeida](https://github.com/ErickaUEFS)
- Felipe Queiroz
- Gustavo Leão

**Tutor:** Wild Freitas — Universidade Estadual de Feira de Santana (UEFS).
