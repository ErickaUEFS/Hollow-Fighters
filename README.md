# Hollow Fighters — Jogo de luta em plataforma ARM/FPGA

### Universidade Estadual de Feira de Santana (UEFS) | MI de Sistemas Digitais

---

## Sumário

- [Introdução](#introdução)
- [Pré-requisitos](#pré-requisitos)
- [Como instalar e executar](#como-instalar-e-executar)
- [Como jogar](#como-jogar)
- [Requisitos de projeto](#requisitos-de-projeto)
- [Recursos utilizados](#recursos-utilizados)
- [Metodologia](#metodologia)
- [Evolução do coprocessador gráfico](#evolução-do-coprocessador-gráfico)
- [Testes e resultados](#testes-e-resultados)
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

- **Taxa de atualização:** manutenção de uma frequência de 60 atualizações da lógica do jogo por segundo.

- **Tempo de resposta:** processamento dos comandos dos jogadores em um intervalo máximo de 100 ms.

- **Estabilidade do vídeo:** exibição contínua das imagens, sem perda de sincronismo durante a execução.

- **Reprodutibilidade:** disponibilização dos códigos-fonte, dos arquivos de configuração do hardware e das instruções necessárias à compilação e à execução do projeto.

O atendimento aos critérios de desempenho e estabilidade é analisado na seção [Testes e resultados](#testes-e-resultados). As adaptações de escopo, as funcionalidades não implementadas e as restrições do sistema são apresentadas na seção [Limitações e melhorias possíveis](#limitações-e-melhorias-possíveis).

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

A detecção de colisões considera as características de cada golpe. No slash, são verificadas as regiões correspondentes aos pixels visíveis do arco de ataque em relação à área atingível do adversário. Dessa forma, o dano é aplicado somente quando ocorre a sobreposição dessas regiões, conforme demonstrado na animação a seguir.

![Demonstração da região de alcance do slash](docs/evidencias/Hollow_Fighters_Colisoes.gif)

*Figura 4 — Demonstração da detecção de colisão e da região de alcance do slash do Knight.*

As principais regras do combate são apresentadas a seguir:

| Mecânica | Regra |
|---|---|
| Vida | 100 pontos por jogador. |
| Ataque normal | 4 pontos de dano e duração de 360 ms. |
| Energia | 10 pontos por acerto no chão, 14 no ar e 18 em contra-ataques realizados em até 250 ms. |
| Ataque especial | Disponível quando a energia atinge 100 pontos, consumindo toda a barra e causando até 8 pontos de dano. |
| Defesa | Consome 10 pontos de energia para bloquear ataques normais e 20 para bloquear completamente ataques especiais. |
| Resultado | Vitória, empate, Perfect (vitória sem sofrer dano) ou Lasquine (vitória por nocaute com ataque especial). |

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

## Testes e resultados

A avaliação do projeto compreende testes da lógica do jogo, simulações dos circuitos digitais, análise dos recursos utilizados na FPGA e medições de desempenho durante a execução na DE1-SoC.

### 1. Testes de software

Os testes de software verificam as regras do jogo utilizando funções que simulam o comportamento do driver, permitindo sua execução em um computador sem a necessidade da FPGA.

Para executar os testes, acessar o diretório `software/` e utilizar:

```bash
make test
```

| Teste | Funcionalidades verificadas | Resultado |
|---|---|---|
| `teste_luta.c` | Movimentação, ataques, especiais, danos, pausa e resultado. | Aprovado |
| `teste_defesa.c` | Bloqueio de ataques, consumo de energia e quebra de guarda. | Aprovado |
| `teste_desempenho.c` | Cálculo e apresentação das métricas de desempenho. | Pendente de atualização |

O teste de desempenho apresentou uma falha durante a compilação por não possuir uma implementação simulada da função de leitura do FPS da FPGA.

[Consultar registro dos testes de software](docs/evidencias/testes-software.log).

### 2. Pré-visualização das interfaces

As pré-visualizações permitem verificar a organização dos elementos gráficos das telas antes da execução na placa. São geradas a partir dos atributos gráficos definidos pela aplicação em C, utilizando Python e a biblioteca Pillow.

Para gerar as imagens, executar no diretório `software/`:

```bash
make previas
```

![Abertura animada](previas/introducao.gif)

*Pré-visualização da animação de abertura.*

![Telas do jogo](previas/telas.png)

*Pré-visualização das telas de navegação e preparação da partida.*

![Seleção de arena](previas/05_arenas.png)

*Interface de seleção de arena.*

![Tela de combate](previas/08_partida_salao.png)

*Pré-visualização da arena de combate.*

As imagens foram produzidas por simulação em software e não correspondem a capturas da saída VGA da placa.

### 3. Simulações de hardware

As simulações realizadas com o Verilator verificam o comportamento dos circuitos digitais a partir de sinais de entrada e resultados esperados.

| Arquivo | Funcionalidade verificada |
|---|---|
| `tb_sprite.sv` | Renderização, transparência, escala e sobreposição dos sprites. |
| `tb_quadro.sv` | Composição da imagem e troca dos framebuffers. |
| `tb_uc.sv` | Integração entre a Unidade de Controle, o banco de registradores e o motor de sprites. |

Para executar as simulações e verificar a estrutura dos circuitos, acessar o diretório `tests/` e utilizar:

```bash
make rtl
make lint
```

As simulações foram aprovadas conforme o [registro original de validação](docs/pacote_original/VALIDACAO.txt).

### 4. Compilação e utilização dos recursos da FPGA

A compilação do projeto no Quartus Prime foi concluída com sucesso. A tabela apresenta a comparação entre os recursos utilizados pelo coprocessador original e pela versão desenvolvida para o Hollow Fighters.

| Recurso | Versão anterior | Versão atual |
|---|---:|---:|
| Módulos lógicos (ALMs) | 6.880 (21%) | 7.391 (23%) |
| Registradores | 7.388 | 10.461 |
| Bits de memória | 2.025.984 (50%) | 2.353.152 (58%) |
| Blocos de memória RAM | 254 (64%) | 294 (74%) |
| Blocos DSP | 87 (100%) | 87 (100%) |

O aumento da utilização de memória e registradores acompanha a ampliação dos recursos gráficos do coprocessador. Os blocos DSP permanecem totalmente ocupados, e a análise de temporização apresenta uma margem negativa de −6,129 ns, indicando caminhos do circuito que não atendem integralmente às restrições de tempo estabelecidas.

Relatórios: [versão anterior](docs/evidencias/fitter-fase2.txt), [versão atual](docs/evidencias/fitter-fase3.txt) e [análise de temporização](docs/evidencias/timing-fase3.txt).

### 5. Desempenho do sistema

O desempenho é avaliado por meio da taxa de atualização da lógica do jogo no ARM, da taxa de quadros produzidos pela FPGA, do tempo de resposta aos comandos e da utilização do processador.

![Medições de desempenho](docs/evidencias/desempenho-slide19.png)

*Registro das medições durante a execução na DE1-SoC.*

| Indicador | Requisito ou meta | Resultado registrado |
|---|---|---|
| Atualização da lógica | Mínimo de 30 atualizações/s | 60,0 atualizações/s |
| Taxa de quadros na FPGA | Meta de 60 FPS | 59–60 FPS |
| Tempo de resposta | Máximo de 100 ms | Aproximadamente 5–9 ms até o quadro estar pronto no ARM |

Os resultados indicam que o sistema superou a frequência mínima de atualização exigida e manteve a produção de imagens próxima de 60 FPS.

A medição do tempo de resposta considera o intervalo entre o recebimento do comando e a conclusão do processamento no ARM, não incluindo necessariamente o tempo até a exibição da imagem no monitor. O percentual de utilização da CPU e a latência máxima não estão disponíveis nos registros apresentados.

Para obter as medições detalhadas durante a execução do jogo na placa, utilizar:

```bash
sudo ./hollow_fighters --detalhado | tee -i desempenho.log
```

O relatório apresenta os tempos de leitura do teclado, atualização da lógica, montagem das cenas e comunicação com o coprocessador, permitindo identificar as etapas com maior custo de processamento.

### 6. Demonstração funcional

A validação do sistema integrado considera os seguintes cenários:

- **Inicialização:** configuração da FPGA, execução da aplicação e apresentação da abertura.
- **Navegação:** funcionamento dos menus, seleção de personagens, dificuldade e arenas.
- **Movimentação:** caminhada, salto, aterrissagem e limites da arena.
- **Combate:** ataques normais, especiais, defesa e detecção de colisões.
- **Comandos simultâneos:** processamento das ações dos dois jogadores e tratamento de teclas não utilizadas pelo jogo.
- **Controle da partida:** pausa, retomada, encerramento e início de uma nova partida.
- **Estabilidade:** continuidade da exibição das imagens durante o combate e as transições entre telas.

A demonstração na DE1-SoC permite avaliar a integração entre a aplicação, o driver e o coprocessador gráfico, complementando os testes realizados separadamente em software e hardware.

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
