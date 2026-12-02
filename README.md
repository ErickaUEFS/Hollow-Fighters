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

Os personagens disponíveis são Hornet, Ryu, Chun-Li e Knight. As arenas são Templo, Dragão, Espaço, Castelo e Salão Azul. A dificuldade altera a velocidade horizontal de ambos os jogadores: Fácil (70 pixels/s), Normal (112 pixels/s) e Difícil (392 pixels/s).

## Requisitos de projeto

Os requisitos são organizados em funcionais, relativos ao comportamento da aplicação e às operações do coprocessador, e não funcionais, referentes à arquitetura, ao desempenho, à estabilidade e à reprodução do sistema. Os critérios de validação são apresentados na seção [Testes e resultados](#testes-e-resultados).

### Requisitos funcionais (RF)

| ID | Requisito | Implementação |
|---|---|---|
| RF01 | Disponibilizar abertura, menu e opções | Abertura temporizada e navegação por teclado. |
| RF02 | Permitir seleção de personagens e cenários | Quatro personagens, cinco arenas e confirmação individual dos jogadores. |
| RF03 | Disponibilizar níveis de dificuldade | Três níveis selecionáveis, com alteração da velocidade horizontal dos lutadores. |
| RF04 | Processar comandos simultâneos dos jogadores | Leitura de eventos de teclado USB, com mapeamentos independentes. |
| RF05 | Simular movimentação e combate | Caminhada, salto, gravidade, colisões, ataques normais e especiais, defesa, vida e energia. |
| RF06 | Controlar o andamento da partida | Cronômetro de 99 s, pausa, retomada e retorno ao menu para nova partida. |
| RF07 | Determinar e exibir o resultado | Vitória, empate e classificações de desempenho no combate. |
| RF08 | Compor as telas conforme o estado atual | Máquina de estados e montagem de cenas com sprites, polígonos, textos e fundos. |
| RF09 | Disponibilizar operações gráficas pela API Assembly | Inicialização, configuração de registradores, paleta, seleção de tiles e sprites residentes, desenho de polígonos, controle de sincronização e consulta de status. |
| RF10 | Controlar a transmissão de instruções | Consulta de disponibilidade da FIFO, espera limitada e registro de erros de comunicação. |
| RF11 | Disponibilizar indicadores de desempenho | Contagem de quadros no ARM e na FPGA, tempos de processamento, latência e utilização de CPU. |

### Requisitos não funcionais (RNF)

| ID | Requisito | Critério técnico / situação |
|---|---|---|
| RNF01 | Plataforma de execução | Aplicação em C para ARMv7/Linux embarcado na DE1-SoC; saída VGA gerada pela FPGA. |
| RNF02 | Modularidade e encapsulamento | Separação entre entrada, controle de estados, simulação, composição gráfica e driver; interfaces definidas em cabeçalhos `.h`. |
| RNF03 | Independência do hardware gráfico | Acesso ao coprocessador exclusivamente pela API Assembly, sem escrita direta nos registradores pela aplicação C e sem bibliotecas gráficas de terceiros na execução. |
| RNF04 | Concorrência e integridade dos dados | Duas threads POSIX e proteção do estado compartilhado por mutex. |
| RNF05 | Taxa de atualização lógica | Mínimo de 30 atualizações/s; meta de 60 quadros/s. A amostra registrada apresenta 60,0 iterações/s. |
| RNF06 | Tempo de resposta | Limite de 100 ms; amostra de aproximadamente 5–9 ms até o quadro pronto no ARM. A latência máxima e a latência até a exibição ainda requerem validação. |
| RNF07 | Consistência da simulação | Passo físico fixo de 10 ms, desacoplado da taxa de atualização gráfica. |
| RNF08 | Estabilidade do vídeo | Framebuffer duplo e troca sincronizada ao VSYNC; 59–60 trocas/s registradas. A estabilidade contínua e o fechamento de temporização ainda requerem validação. |
| RNF09 | Eficiência da comunicação | Comparação entre cenas consecutivas e envio seletivo dos objetos modificados. |
| RNF10 | Compatibilidade da interface | Preservação dos nove opcodes originais; adaptação necessária dos formatos de instruções de sprites e da API. |
| RNF11 | Reprodutibilidade e manutenção | Compilação pelo Makefile, projeto Quartus, documentação da API, testes automatizados e registros experimentais. |

Os requisitos funcionais descrevem os recursos implementados, cuja validação experimental é apresentada na seção de testes. As funcionalidades adicionais não implementadas e as restrições de validação são discriminadas em [Limitações e melhorias possíveis](#limitações-e-melhorias-possíveis).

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

### 2. Organização dos arquivos e do game loop

| Arquivo | Responsabilidade |
|---|---|
| `main.c` | Inicialização, coordenação do game loop, temporização e encerramento |
| `entrada.c` / `entrada.h` | Leitura do teclado, armazenamento das teclas e sincronização entre threads |
| `jogo.c` / `jogo.h` | Estados, transições e estruturas compartilhadas do jogo |
| `luta.c` | Física, regras do combate e composição da tela de luta |
| `telas.c` / `telas.h` | Seleção e composição da tela correspondente ao estado atual |
| `grafico.c` / `grafico.h` | Estrutura `Cena`, funções gráficas e envio diferencial de objetos |
| `gpu_isa.h` / `gpu_driver.S` | API em C, codificação da ISA e acesso MMIO |
| `desempenho.c` / `desempenho.h` | Medições de quadros, latência e utilização da CPU |
| `Makefile` | Compilação e ligação dos módulos; execução dos testes |

O loop principal possui uma meta de 60 quadros/s, com intervalo de aproximadamente 16,67 ms. A cada iteração, copia as entradas, atualiza o jogo, monta a cena e chama `grafico_apresentar()`. O uso de `CLOCK_MONOTONIC` e de espera com prazo absoluto evita somar sistematicamente o tempo de processamento ao intervalo entre quadros. A simulação do combate utiliza passos de 10 ms, podendo executar mais de um passo antes da composição de um quadro.

### 3. Comunicação teclado–placa e concorrência

O módulo de entrada utiliza a interface `evdev` do Linux. O teclado é acessado por `/dev/input/eventN`, e os eventos são lidos como estruturas `input_event`. São mantidos dois vetores: `segurada`, para ações contínuas como caminhar e defender, e `pressionada`, para ações pontuais como atacar, pular e confirmar opções. A repetição automática do Linux não gera novos cliques.

O software possui duas threads POSIX no mesmo processo. A thread leitora utiliza `poll()` e `read()` para receber eventos independentemente do game loop. A thread principal consome uma cópia dos dados pendentes, executa as regras e envia os comandos gráficos. A captura de pressionamentos entre quadros evita que um clique curto seja ignorado apenas por ter terminado antes da próxima atualização. O `pthread_mutex` protege a estrutura compartilhada: copiar os dados e limpar os cliques ocorre em uma região crítica, evitando condições de corrida. Esse mecanismo é fundamentado nos conceitos de threads e exclusão mútua apresentados por Tanenbaum e Bos [2].

```mermaid
flowchart LR
    E[Thread leitora] -->|Registra eventos| P[Entrada pendente]
    P -->|Cópia e limpeza dos cliques| M[Thread principal]
    L[Mutex] -. Protege .-> P
    M --> J[Lógica e cena]
```

*Figura 2 — Comunicação entre as threads por memória compartilhada e exclusão mútua.*

### 4. Máquina de estados finitos

Os estados são definidos por uma enumeração em `jogo.h`. Em `jogo.c`, `jogo_atualizar()` direciona a execução conforme o estado atual, utilizando uma tabela de ponteiros de função para as telas iniciais e encaminhando luta, pausa e resultado a `luta_atualizar()`. A função `jogo_transicionar()` centraliza as mudanças de estado e reinicializa o contador de tempo e os dados necessários à entrada na nova tela.

```mermaid
flowchart TD
    I[INTRO] -->|9 s| M[MENU]
    M -->|Opções| O[OPÇÕES]
    O -->|Confirmar / Esc| M
    M -->|Iniciar| P[PERSONAGENS]
    P -->|Esc| M
    P -->|P1 e P2 confirmam| A[ARENA]
    A -->|Esc| P
    A -->|Espaço| L[LUTA]
    L -->|Esc| S[PAUSA]
    S -->|Continuar / Esc| L
    S -->|Menu| M
    L -->|KO / fim do tempo| R[RESULTADO]
    R -->|Esc| M
```

*Figura 3 — Fluxo principal de estados do jogo. O estado PARTIDA_PRONTA permanece declarado, mas não é necessário no fluxo de início direto da luta desta versão.*

Uma mesma tecla pode produzir ações diferentes conforme o estado. Por exemplo, W inicia um salto durante o combate e altera uma opção durante a pausa. A pausa não suspende o processo Linux: o tratamento do estado retorna antes de atualizar a física e o cronômetro. A implementação aplica o modelo de máquina de estados discutido em [1], seção A.10, ao controle em software.

### 5. Mecânicas do combate

A função `luta_iniciar()` posiciona os lutadores em lados opostos, define a vida inicial e inicia um round de 99 segundos. A função `passo()` processa os comandos de ambos os jogadores, verifica os acertos normais e atualiza os especiais. A movimentação horizontal depende da dificuldade. No salto, o impulso inicial é de −330 pixels/s e a gravidade é de 550 pixels/s². A posição vertical é integrada em passos de 0,01 s, com limites que impedem ultrapassar o chão e o topo permitido da arena.

A detecção de colisões considera o formato do ataque: o slash utiliza as faixas de pixels visíveis da imagem; os projéteis e o pé da Chun-Li são verificados contra a região atingível do adversário. O espelhamento horizontal é determinado pela posição relativa dos lutadores e mantido durante os golpes. Os valores de vida são armazenados em centésimos, evitando perdas de precisão no cálculo progressivo dos danos.

| Mecânica | Regra |
|---|---|
| Vida | 100 pontos por jogador; internamente, 10000 centésimos |
| Ataque normal | 4 pontos de dano; 360 ms de duração |
| Energia | 10 por acerto normal no chão, 14 no ar ou 18 no contra-ataque dentro da janela de 250 ms |
| Especial | Ativado pela tecla de ataque com energia 100; consome a barra e causa até 8 pontos de dano |
| Defesa normal | Custa 10 de energia por golpe bloqueado; com energia insuficiente, recebe o dano normal |
| Defesa especial | Custa 20 para bloqueio completo; pode absorver dano proporcionalmente, com paralisia de 1 s se houver dano residual na guarda |
| Resultado | Vitória, empate, Perfect (sem sofrer dano) e Lasquine (KO com especial) |

Cada personagem possui um especial próprio: Hornet utiliza uma agulha que puxa o adversário, Ryu lança o Hadouken, Chun-Li realiza uma sequência de chutes e Knight empurra o oponente. A defesa utiliza a energia acumulada, não um novo botão de ataque.

### 6. Composição gráfica e comunicação com o coprocessador

Após a atualização lógica, `telas_montar()` seleciona a rotina de composição da tela. Nos estados de luta, pausa e resultado, a montagem é delegada a `luta_montar()`, que consulta as informações do combate para selecionar a pose dos lutadores, suas posições, as barras e o cronômetro.

O módulo `grafico.c` reúne os elementos na estrutura `Cena`, com até 64 instâncias de sprites e oito polígonos, além do fundo. `grafico_apresentar()` compara a cena atual com a anterior e chama o driver apenas para os elementos alterados. Por exemplo, para atualizar um sprite, a função `enviar_sprite()` carrega as coordenadas e a informação de imagem/escala em registradores da GPU e solicita a configuração da instância:

```c
asm_load_reg(REG_XY, empacotar_xy(x / escala, y / escala));
asm_load_reg(REG_IMAGEM, imagem | (codigo_escala << 7));
asm_spr_criar(REG_XY, indice, REG_IMAGEM, 1, esp_h, 0);
```

O trecho representa a sequência utilizada pelo módulo gráfico. O driver codifica cada chamada em uma palavra de 32 bits. Em `asm_gpu_init()`, utiliza `/dev/mem` e `mmap()` para acessar o periférico, sem expor o ponteiro MMIO à aplicação C. Antes da escrita, `_send_fifo` verifica o bit de fila cheia e aguarda espaço com um limite de tentativas. As barreiras de memória ordenam os acessos ao dispositivo.

A Unidade de Busca retira as palavras da FIFO; a Unidade de Controle interpreta o opcode e aciona o módulo responsável. O renderizador de quadro escreve a base da cena e os sprites no framebuffer de trás. A troca dos buffers ocorre após a conclusão do desenho e a sincronização vertical (VSYNC), preservando a separação entre o buffer em escrita e o buffer exibido.

### 7. API do driver

A interface pública está em `software/gpu_isa.h`. As funções gráficas recebem parâmetros inteiros de 32 bits, que o Assembly posiciona nos campos das instruções. A aplicação utiliza a convenção de chamadas ARM: os primeiros quatro argumentos são recebidos em R0–R3 e os adicionais pela pilha. A aplicação não recebe um ponteiro MMIO.

| Função | Parâmetros e restrições | Retorno / finalidade |
|---|---|---|
| `asm_gpu_init()` | Sem argumentos; requer acesso a `/dev/mem` e hardware compatível | `0` sucesso, `-1` falha de abertura, `-2` falha de mapeamento |
| `asm_gpu_close()` | Sem argumentos | `void`; desfaz o mapeamento e fecha o descritor |
| `asm_gpu_erro()` | Sem argumentos | `0` sem erro, `1` sem MMIO, `2` timeout da FIFO |
| `asm_gpu_ler_fps()` | Sem argumentos; requer assinatura FPS1 | FPS da última janela de 1 s; `-1` se indisponível |
| `asm_load_reg(reg_dest, valor)` | Registrador 0–7; imediato de 24 bits | `void`; escreve no banco de registradores da GPU |
| `asm_pale_definir(cor, endereco)` | Cor RGB332 de 8 bits; endereço 0–255 | `void`; configura entrada da paleta |
| `asm_spr_criar(reg_fonte, indice, reg_mif, vis, esp_h, esp_v)` | Registradores 0–7; instância 0–63; imagem 0–104 e escala no registrador fonte; flags 0/1 | `void`; configura a instância |
| `asm_spr_mover(indice, direcao)` | Instância 0–63; direção codificada em 2 bits | `void`; desloca instância |
| `asm_bg_tile(indice)` | Tilemap disponível 0–5 | `void`; seleciona cenário residente |
| `asm_bg_mover(direcao)` | Direção codificada em 2 bits | `void`; desloca o fundo |
| `asm_poli_definir(reg_fonte, indice, largura, altura, reg_cor, tipo, vis)` | Registrador XY 0–7; instância 0–7; largura de 9 bits, altura de 8 bits; registrador de cor 0–3; tipo e visibilidade 0/1 | `void`; configura polígono |
| `asm_poli_mover(indice, direcao)` | Instância 0–7; direção codificada em 2 bits | `void`; desloca polígono |
| `asm_espera_vsync()` | Sem argumentos | `void`; enfileira comando de espera de sincronização vertical; não bloqueia o ARM até o quadro aparecer |

O driver deve ser inicializado antes das operações. As rotinas de desenho não retornam confirmação individual de execução; `asm_gpu_erro()` consulta falhas do transporte. Os sinais `valid`, `busy` e `done` são tratados internamente no hardware, pela Unidade de Controle e pelos motores. Os campos binários são mascarados pelo Assembly, portanto o chamador deve respeitar os limites válidos; mascaramento não é validação semântica. A aplicação não utiliza upload dinâmico de tiles ou imagens pela ISA: esses dados são inicializados na síntese por ROMs, e o driver seleciona os recursos existentes.

## Evolução do coprocessador gráfico

### 1. Hardware gráfico

| Recurso | Versão anterior | Versão atual | Justificativa |
|---|---|---|---|
| Instâncias de sprites | 32 | 64 | Exibir personagens, textos, efeitos e indicadores simultaneamente |
| Imagens na ROM de sprites | 32 | 105 (IDs 0–104) | Incluir poses, letras, números, retratos e defesa |
| Escala | Sem seleção individual na ISA | 1×, 2× e 4× por instância | Adequar o tamanho de textos, ícones e personagens |
| Motor de sprites | Composição associada às coordenadas de vídeo | Renderização sequencial, sprite por sprite e pixel por pixel | Controlar a composição e a sobreposição dos objetos |
| Atributos | Configuração das instâncias | Snapshot no início do desenho dos sprites | Manter atributos estáveis durante a renderização |
| Background | 4 tilemaps e ID de tile de 9 bits | 6 tilemaps, ID de 10 bits e ROM `tiles655` | Ampliar a variedade de cenários |
| Controle do quadro | Framebuffer duplo | Framebuffer duplo coordenado por `Renderizador_quadro.v` | Finalizar o desenho antes da troca no VSYNC |
| Instrumentação | Sem a interface FPS1 | Contagem de trocas de framebuffer por segundo | Distinguir o FPS do hardware da taxa do loop no ARM |

No novo motor de sprites, pixels de cor zero não são escritos no framebuffer e instâncias com índice maior são desenhadas posteriormente, ficando por cima das anteriores. O controlador de quadro estabelece a sequência base → sprites → VSYNC → troca de buffer.

### 2. ISA e driver Assembly

Foram preservados os nove opcodes originais, mas não a compatibilidade binária integral com a versão anterior. Uma aplicação ou sequência de palavras antigas que utilize as instruções de sprites precisa ser adaptada aos novos formatos. As alterações concentram-se nas instruções de sprites, que passaram a endereçar 64 instâncias e a obter os dados de imagem e escala do banco de registradores.

| Campo | Versão anterior | Versão atual |
|---|---|---|
| Opcode de `SPR_CRIAR` | `00011` | `00011` (inalterado) |
| Índice de `SPR_CRIAR` e `SPR_MOVER` | 5 bits `[23:19]` | 6 bits `[23:18]` |
| Seleção da imagem em `SPR_CRIAR` | ID direto de 5 bits | Registrador fonte de 3 bits `[16:14]` |
| Conteúdo do registrador fonte | — | Imagem `[6:0]`; escala `[8:7]` |
| `LOAD_REG` | Imediato de 24 bits | Mantido |

A escala utiliza os códigos `00`/`11` para 4×, `01` para 1× e `10` para 2×. O software recebe coordenadas em pixels lógicos de 320×240 e as converte para unidades da escala correspondente. O índice da instância não é o mesmo que o ID da imagem na ROM.

O driver também passou a encapsular a inicialização e o mapeamento de memória, que na etapa anterior eram feitos pela aplicação C. O cabeçalho `gpu_isa.h` deixou de exigir um ponteiro MMIO como argumento das operações gráficas. Foram adicionadas as funções `asm_gpu_erro()` e `asm_gpu_ler_fps()` para tratamento de falhas e instrumentação.

| Endereço físico | Deslocamento | Função |
|---|---|---|
| `0xFF200000` | `0x00` | Escrita da instrução na FIFO |
| `0xFF200004` | `0x04` | Estado da fila (bit 0: cheia) |
| `0xFF200008` | `0x08` | FPS medido pela FPGA na última janela completa de 1 s |
| `0xFF20000C` | `0x0C` | Identificação `FPS1` (`0x46505331`) |

O driver verifica a assinatura antes de ler o contador FPS. Se a interface não oferecer esse recurso, retorna −1 e o software informa que a medição está indisponível. A configuração do Platform Designer deve ser compatível com os quatro endereços.

## Testes e resultados

A validação foi dividida em testes de lógica em computador, simulações RTL, compilação do hardware e demonstração na DE1-SoC. As prévias geradas por software não devem ser confundidas com capturas da saída VGA da placa.

### 1. Testes de software

Com GCC e GNU Make em um computador Linux, no projeto `HollowFighters`:

```bash
cd software
make test
```

O alvo utiliza uma GPU simulada para testar a lógica sem depender da FPGA. Na revisão do pacote de 17/11, os testes de luta e defesa foram executados novamente com sucesso. O teste de desempenho apresentou erro de ligação por ausência de uma implementação simulada de `asm_gpu_ler_fps()` no alvo correspondente. Para executar a bateria completa, é necessário adequar o teste à API atual (por exemplo, fornecer um stub de FPS que retorne −1).

| Teste | Verificação | Resultado registrado |
|---|---|---|
| `teste_luta.c` | Especiais, danos, cliques, pausa, salto, resultados, pulsos e thread | Aprovado na reexecução |
| `teste_defesa.c` | Defesa dos dois jogadores, quatro especiais, quebra de guarda e retorno por Esc | Aprovado na reexecução |
| `teste_desempenho.c` | Acumulação e relatório de métricas | Falha de ligação na versão enviada; pendente de ajuste |

[Log da reexecução dos testes em computador](docs/evidencias/testes-software.log).

### 2. Testes de interface e prévias

O alvo `make previas`, executado em `software/`, compila `tests/gerar_cenas.c` com a GPU simulada, gera descrições JSON das telas em `previas/dados/` e executa `tests/renderizar.py` para produzir as imagens. Requer Python 3 e Pillow. Esse procedimento permite inspecionar a composição da cena, mas não verifica o sinal VGA nem o hardware real.

As imagens a seguir foram produzidas pelo gerador de prévias do pacote, a partir dos atributos gráficos do software. Elas registram etapas da construção da interface; a versão final do combate deve ser demonstrada com capturas da placa.

![Abertura animada do jogo](previas/introducao.gif)

*Figura 4 — Prévia da animação de abertura do Hollow Fighters.*

![Menu, opções e seleção de personagens](previas/telas.png)

*Figura 5 — Conjunto de prévias das telas de navegação e preparação da partida.*

![Seleção de arena](previas/05_arenas.png)

*Figura 6 — Prévia da interface de seleção de arena.*

![Prévia da arena de combate](previas/08_partida_salao.png)

*Figura 7 — Prévia da composição da arena Salão Azul, com os lutadores e indicadores da partida.*

### 3. Simulações RTL e compilação da FPGA

Os testbenches presentes no pacote de software verificam o motor de sprites (`tb_sprite`), o controlador de quadro (`tb_quadro`) e a integração da Unidade de Controle com o banco e o motor (`tb_uc`). O arquivo `VALIDACAO.txt` registra aprovação dessas simulações e do lint da versão parcial utilizada nos testes. A validação deve ser repetida com o RTL completo da entrega final, pois os arquivos parciais são de uma revisão anterior.

```bash
cd tests
make rtl
make lint
```

O relatório `soc_system.fit.summary` do projeto completo registra compilação bem-sucedida em 17/11/2026. A comparação com o relatório da fase anterior permite observar o impacto da evolução do hardware:

| Recurso da FPGA | Versão anterior | Versão atual |
|---|---:|---:|
| ALMs | 6.880 / 32.070 (21%) | 7.391 / 32.070 (23%) |
| Registradores | 7.388 | 10.461 |
| Bits de memória em blocos | 2.025.984 (50%) | 2.353.152 (58%) |
| Blocos RAM | 254 / 397 (64%) | 294 / 397 (74%) |
| Blocos DSP | 87 / 87 (100%) | 87 / 87 (100%) |

[Resumo do Fitter — versão anterior](docs/evidencias/fitter-fase2.txt) · [Resumo do Fitter — versão atual](docs/evidencias/fitter-fase3.txt) · [Resumo do Timing Analyzer — versão atual](docs/evidencias/timing-fase3.txt).

Embora a compilação tenha sido concluída, o relatório de temporização registra slack de setup negativo de −6,129 ns no domínio `clock_50_1` (modelo Slow 1100 mV 85 °C). Portanto, a compilação e a demonstração funcional não comprovam fechamento de timing em todas as condições. O uso integral dos DSPs também deve ser considerado em futuras expansões do projeto.

### 4. Teste de desempenho na placa

Para a avaliação do desempenho, foram utilizadas duas medições distintas de quadros. No ARM, o módulo `desempenho.c` contabiliza as iterações concluídas do game loop em janelas de aproximadamente cinco segundos. Na FPGA, `Renderizador_quadro.v` conta as trocas de framebuffer em uma janela de um segundo, disponibilizando o resultado por MMIO.

O tempo de resposta do teclado é medido desde o evento registrado (ou sua leitura pela thread, se o relógio monotônico do evdev não estiver disponível) até o fim do processamento e da chamada de apresentação no ARM. Essa medida não inclui necessariamente o tempo de espera até a imagem efetivamente aparecer no monitor.

![Resultados de desempenho na DE1-SoC](docs/evidencias/desempenho-slide19.png)

*Figura 8 — Registro de desempenho durante a execução na DE1-SoC (documentação experimental, slide 19).*

| Indicador | Resultado registrado |
|---|---|
| Taxa de atualização no ARM | 60,0 quadros/s |
| Taxa de quadros na FPGA | 59–60 quadros/s |
| Tempo de resposta do teclado ao quadro pronto no ARM | Aproximadamente 5–9 ms (faixa resumida na apresentação) |

Os resultados indicam que, na execução demonstrada, o jogo se manteve próximo da meta de 60 FPS. A taxa lógica do ARM e a contagem do hardware não são necessariamente idênticas, pois representam etapas e janelas de medição diferentes. Os valores acima foram extraídos da apresentação, e não de uma nova medição na placa. O log original, a duração, a arena, a dificuldade, o uso de CPU e as máximas de latência não estão integralmente documentados.

**Análise dos requisitos de desempenho.** O critério de desempenho do projeto estabelece 30 atualizações lógicas/s e resposta em até 100 ms. A amostra apresentada supera a meta de taxa lógica (60,0 contra 30), mas a faixa de médias de latência até o ARM (5–9 ms) não permite garantir o limite máximo de 100 ms até a exibição. A CPU é medida pela razão entre o tempo de CPU do processo (`CLOCK_PROCESS_CPUTIME_ID`, incluindo as duas threads) e o tempo decorrido; 100% corresponde ao trabalho equivalente a um núcleo. O percentual efetivamente medido não está legível na captura disponível e não foi estimado.

Para identificar gargalos, a saída `--detalhado` separa os tempos de entrada, lógica, montagem e driver, registra a média e o máximo da latência, o pior quadro e os quadros que excedem o orçamento de aproximadamente 16,67 ms. Esses dados permitem investigar espera da FIFO, custo da simulação e volume de objetos atualizados. Sem o log integral, não é possível apontar experimentalmente qual etapa foi o principal gargalo. A ocupação de DSPs (100%), a memória de blocos e o slack negativo são restrições de hardware identificadas nos relatórios, não medidas de latência da aplicação.

### 5. Demonstração funcional na DE1-SoC — roteiro de evidências

Os cenários abaixo verificam o funcionamento integrado da aplicação, do driver e do coprocessador. Cada teste apresenta o procedimento, o critério de verificação e o registro disponível.

| Cenário | Procedimento / critério | Situação |
|---|---|---|
| Inicialização | Registrar boot do Linux, programação do `.sof`, inicialização do driver e abertura VGA; sem erro de MMIO | Captura de boot e gravação a inserir |
| Partida completa | Selecionar jogadores/arena, executar golpes, verificar dano e resultado por KO/tempo | Lógica validada em testes de software; registro em vídeo da partida na placa pendente |
| Pausa, reinício e fim | Pausar com Esc, conferir cronômetro e posições, retomar, voltar ao menu e iniciar novo round | Testes de pausa/resultado em software; vídeo real a inserir. Reinício direto indisponível |
| Entradas simultâneas | Mover e atacar com ambos os jogadores, combinar teclas, verificar cliques curtos; registrar resultado | Há testes de entrada e threads no software; validação simultânea no teclado físico a registrar |
| Comandos inválidos | Pressionar tecla não mapeada e verificar ausência de ação; em bancada RTL, enviar opcode não definido e verificar retorno da UC ao monitoramento | Comportamento previsto pelo código; falta registro específico do teste; API não retorna erro semântico |
| Latência e atualização | Executar `--detalhado` durante combate e guardar médias, máximos, passos físicos/s, FPS ARM/FPGA e CPU | FPS e faixa de latência reportados no slide 19; log completo, máximo e CPU pendentes |
| Estabilidade VGA | Observar saída durante uma partida completa com efeitos e trocas de tela, registrar eventuais falhas de sincronismo | Double buffering/VSYNC implementados; teste contínuo de estabilidade a registrar |

Os testes executados em computador verificam a lógica, mas não substituem a validação funcional do sistema integrado na placa.


Para documentar a integração real, as seguintes capturas e gravações devem acompanhar os testes. Os títulos identificam o que deve ser registrado; os arquivos ainda não fornecidos não são apresentados como resultados obtidos.

| Evidência a inserir | O que demonstrar |
|---|---|
| Figura 9 — Montagem experimental da DE1-SoC | Placa, teclado USB, monitor VGA e terminal de execução |
| Vídeo 1 — Fluxo completo da interface | Introdução, menu, opções, confirmação independente dos jogadores e escolha de arena |
| Vídeo 2 — Movimentação e física | Caminhada nas três dificuldades, salto, aterrissagem, limites e espelhamento |
| Vídeo 3 — Combate e colisões | Golpe que acerta e que erra; comparação da vida e da energia antes/depois |
| Vídeo 4 — Golpes especiais | Demonstrar separadamente Hornet, Ryu, Chun-Li e Knight, incluindo animações e efeitos |
| Vídeo 5 — Defesa e quebra de guarda | Bloqueio normal, especial completo e parcial, consumo de energia e recuperação |
| Vídeo 6 — Pausa e resultado | Cronômetro congelado, retomada, KO, fim por tempo e retorno ao menu |
| Figura 10 — Relatório de desempenho detalhado | Terminal durante menu, luta ativa e pausa; FPS ARM/FPGA, CPU e latência |
| Figura 11 — Compilação e análise de recursos | Flow Summary e relatório de timing da versão gravada |

<!-- Inserir fotos em docs/evidencias/ e vídeos com links permanentes após a gravação. Exemplo de imagem: ![Montagem experimental](docs/evidencias/montagem-placa.jpg). Para vídeos, usar links de anexos do GitHub ou do serviço escolhido pela equipe. -->

## Limitações e melhorias possíveis

O escopo funcional implementado concentra-se no combate local por teclado USB. Não estão disponíveis controle por mouse, pontuação acumulada, eliminação de agrupamentos, progressão automática da dificuldade ou reinício direto do round. A dificuldade é selecionada antes da partida, e uma nova partida é iniciada pelo menu.

No hardware, os padrões de tiles e sprites são residentes em ROM; não há carregamento dinâmico desses padrões pela API. A alteração dos formatos de `SPR_CRIAR` e `SPR_MOVER` exige adaptação das aplicações desenvolvidas para a versão anterior. A API identifica falhas de transporte, mas não fornece diagnóstico individual de parâmetros semanticamente inválidos.

| Aspecto | Limitação identificada | Melhoria proposta |
|---|---|---|
| Temporização | Slack de setup negativo e ocupação integral dos DSPs | Revisão dos caminhos críticos e do uso de recursos. |
| Testes automatizados | Falha de ligação no teste de desempenho | Atualização do stub de leitura de FPS e reexecução da bateria de testes. |
| Validação RTL | Simulações registradas para uma revisão parcial do hardware | Reexecução dos testbenches com o RTL completo. |
| Desempenho | Ausência de log integral com CPU e latência máxima | Registro de sessões prolongadas e medição da latência até a saída visível. |
| Integração | Estabilidade contínua e entradas simultâneas ainda sem registro específico | Testes funcionais na DE1-SoC e documentação dos resultados. |

A revisão física da placa e a versão do Linux também devem ser registradas para caracterizar integralmente o ambiente experimental.

## Conclusão

O Hollow Fighters demonstra a utilização de um coprocessador gráfico programável em uma aplicação interativa para sistemas embarcados. A separação entre lógica de jogo, driver Assembly e renderização em FPGA permite que o ARM se concentre no processamento das entradas e das regras de combate, enquanto o hardware realiza as operações gráficas.

A modularização, as máquinas de estados, o uso de threads POSIX e a atualização diferencial das cenas constituem as principais decisões de organização do software. As alterações na ISA e no motor de sprites ampliaram a capacidade de composição gráfica, permitindo a representação simultânea dos personagens, efeitos e elementos da interface.

Os testes de combate e defesa apresentaram resultados satisfatórios em computador. Os registros experimentais indicam 60,0 atualizações/s no ARM, 59–60 trocas de framebuffer/s na FPGA e latência de aproximadamente 5–9 ms até o quadro pronto no ARM. A avaliação completa depende da complementação das medições, da atualização dos testes de desempenho e da revisão das restrições de temporização identificadas.

## Referências

1. PATTERSON, David A.; HENNESSY, John L. *Computer Organization and Design: The Hardware/Software Interface*. ARM Edition. Morgan Kaufmann, 2017. Seções 1.2 (abstração), 2.5 (representação de instruções), 6.6 (GPUs) e A.10 (máquinas de estados).
2. TANENBAUM, Andrew S.; BOS, Herbert. *Sistemas Operacionais Modernos*. 4. ed. São Paulo: Pearson Education do Brasil, 2016. Seções 1.8 (organização em C), 2.2 (threads), 2.3 (sincronização), 5.1.3 (E/S mapeada em memória) e 5.5 (relógios).
3. TOCCI, Ronald J.; WIDMER, Neal S.; MOSS, Gregory L. *Sistemas Digitais: princípios e aplicações*. 12. ed. São Paulo: Pearson Education do Brasil, 2023.
4. TANENBAUM, Andrew S.; AUSTIN, Todd. *Organização Estruturada de Computadores*. 6. ed. São Paulo: Pearson Prentice Hall, 2013.
5. [Coprocessador Gráfico Programável em FPGA](https://github.com/ErickaUEFS/Coprocessador-Grafico-Programavel). Repositório GitHub.
6. ALMEIDA, Ericka; QUEIROZ, Felipe; LEÃO, Gustavo. *Hollow Fighters: desenvolvimento de software para o coprocessador gráfico em FPGA*. Apresentação técnica, 2026. Slides 3–5 (alterações de hardware e ISA), 6–15 (arquitetura e entrada), 16–19 (desempenho) e 20–21 (mecânicas).


## Colaboradores

- [Ericka Almeida](https://github.com/ErickaUEFS)
- Felipe Queiroz
- Gustavo Leão

**Tutor:** Wild Freitas — Universidade Estadual de Feira de Santana (UEFS).
