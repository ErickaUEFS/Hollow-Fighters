/* Entrada ARM das chamadas graficas feitas pelo programa C. */
.syntax unified
.arch armv7-a

/*
 * Driver da GPU - ARMv7/Linux
 *
 * MMIO encapsulado inteiramente no Assembly.
 *
 * API:
 *
 *   int  asm_gpu_init(void);
 *   void asm_gpu_close(void);
 *
 *   void asm_load_reg(unsigned reg, unsigned valor);
 *   void asm_espera_vsync(void);
 *   void asm_pale_definir(unsigned cor, unsigned endereco);
 *
 *   NOVO SPR_CRIAR:
 *
 *   void asm_spr_criar(
 *       unsigned reg_xy,
 *       unsigned indice,
 *       unsigned reg_mif,
 *       unsigned vis,
 *       unsigned esp_h,
 *       unsigned esp_v
 *   );
 *
 *   void asm_spr_mover(unsigned indice, unsigned direcao);
 *
 *   void asm_bg_tile(unsigned indice);
 *   void asm_bg_mover(unsigned direcao);
 *
 *   void asm_poli_definir(
 *       unsigned reg_xy,
 *       unsigned indice,
 *       unsigned largura,
 *       unsigned altura,
 *       unsigned reg_cor,
 *       unsigned tipo,
 *       unsigned vis
 *   );
 *
 *   void asm_poli_mover(unsigned indice, unsigned direcao);
 */


.equ MMIO_BASE,      0xFF200000
.equ MAP_SIZE,       0x1000

.equ MMIO_FIFO,      0x00
.equ MMIO_STATUS,    0x04

.equ O_RDWR_SYNC,    0x00101002
.equ PROT_RW,        0x3
.equ MAP_SHARED_VAL, 0x1


/* =======================================================
 * DADOS
 * ======================================================= */

.section .rodata
.align 2

dev_mem_path:
    .asciz "/dev/mem"


.section .bss
.align 2

mmio_ptr:
    .word 0

driver_error:
    .word 0

.section .data
.align 2
mmio_fd:
    .word -1



/* =======================================================
 * CÓDIGO
 * ======================================================= */

.text
.align 2


.macro FUNC_DEF name
    .global \name
    .type \name, %function
.endm


FUNC_DEF asm_gpu_init
FUNC_DEF asm_gpu_close
FUNC_DEF asm_gpu_erro

FUNC_DEF asm_load_reg
FUNC_DEF asm_espera_vsync
FUNC_DEF asm_pale_definir

FUNC_DEF asm_spr_criar
FUNC_DEF asm_spr_mover

FUNC_DEF asm_bg_tile
FUNC_DEF asm_bg_mover

FUNC_DEF asm_poli_definir
FUNC_DEF asm_poli_mover


.extern open
.extern mmap
.extern munmap
.extern close


/* =======================================================
 * INICIALIZAÇÃO
 * ======================================================= */

asm_gpu_erro:
    LDR R0, =driver_error
    LDR R0, [R0]
    BX LR

asm_gpu_init:

    LDR R0, =driver_error
    MOV R1, #0
    STR R1, [R0]

    PUSH {R4, R5, R6, R7, R8, LR}


    /* Já inicializado? */

    LDR R4, =mmio_ptr
    LDR R5, [R4]

    CMP R5, #0
    BNE .Linit_ok


    /* open("/dev/mem", O_RDWR | O_SYNC) */

    LDR R0, =dev_mem_path
    LDR R1, =O_RDWR_SYNC

    BL open


    CMP R0, #0
    BLT .Linit_open_error


    MOV R5, R0


    LDR R6, =mmio_fd
    STR R5, [R6]


    /* ===================================================
     * mmap(
     *     NULL,
     *     MAP_SIZE,
     *     PROT_READ | PROT_WRITE,
     *     MAP_SHARED,
     *     fd,
     *     MMIO_BASE
     * )
     * =================================================== */


    SUB SP, SP, #8


    /* argumento 5 = fd */

    STR R5, [SP, #0]


    /* argumento 6 = offset */

    LDR R6, =MMIO_BASE
    STR R6, [SP, #4]


    MOV R0, #0

    LDR R1, =MAP_SIZE

    MOV R2, #PROT_RW

    MOV R3, #MAP_SHARED_VAL


    BL mmap


    ADD SP, SP, #8


    /* MAP_FAILED == -1 */

    CMN R0, #1

    BEQ .Linit_mmap_error


    /* Guarda ponteiro MMIO */

    STR R0, [R4]


    MOV R0, #0

    POP {R4, R5, R6, R7, R8, PC}



/* =======================================================
 * ERRO mmap
 * ======================================================= */

.Linit_mmap_error:

    MOV R0, R5

    BL close


    LDR R6, =mmio_fd

    MVN R7, #0

    STR R7, [R6]


    /* return -2 */

    MVN R0, #1

    POP {R4, R5, R6, R7, R8, PC}



/* =======================================================
 * ERRO open
 * ======================================================= */

.Linit_open_error:

    /* return -1 */

    MVN R0, #0

    POP {R4, R5, R6, R7, R8, PC}



/* =======================================================
 * OK
 * ======================================================= */

.Linit_ok:

    MOV R0, #0

    POP {R4, R5, R6, R7, R8, PC}



/* =======================================================
 * FINALIZAÇÃO
 * ======================================================= */

asm_gpu_close:

    PUSH {R4, R5, R6, R7, R8, LR}


    LDR R4, =mmio_ptr

    LDR R0, [R4]


    CMP R0, #0

    BEQ .Lclose_fd


    LDR R1, =MAP_SIZE

    BL munmap


    MOV R5, #0

    STR R5, [R4]



.Lclose_fd:

    LDR R4, =mmio_fd

    LDR R0, [R4]


    CMP R0, #0

    BLT .Lclose_done


    BL close


    MVN R5, #0

    STR R5, [R4]



.Lclose_done:

    POP {R4, R5, R6, R7, R8, PC}



/* =======================================================
 * ENVIO PARA FIFO
 *
 * Entrada:
 *
 * R1 = instrução de 32 bits
 *
 * ======================================================= */

/* As rotinas de desenho passam por aqui para entregar uma instrucao a GPU. */
_send_fifo:
    LDR R2, =driver_error
    LDR R0, [R2]
    CMP R0, #0
    BXNE LR
    LDR R3, =mmio_ptr
    LDR R3, [R3]
    CMP R3, #0
    BEQ .Lfifo_sem_mmio
    LDR R12, =1000000
.Lfifo_wait:
    DMB SY
    LDR R2, [R3, #MMIO_STATUS]
    TST R2, #1
    BEQ .Lfifo_write
    SUBS R12, R12, #1
    BNE .Lfifo_wait
    MOV R0, #2
    B .Lfifo_error
.Lfifo_sem_mmio:
    MOV R0, #1
.Lfifo_error:
    LDR R2, =driver_error
    STR R0, [R2]
    BX LR
.Lfifo_write:
    DMB SY
    STR R1, [R3, #MMIO_FIFO]
    DMB SY
    BX LR


/* =======================================================
 * 1. LOAD_REG
 *
 * ISA:
 *
 * [31:27] opcode = 00000
 * [26:24] registrador
 * [23:0]  valor
 *
 * C:
 *
 * asm_load_reg(reg, valor)
 *
 * ======================================================= */

asm_load_reg:

    AND R0, R0, #7

    LSL R0, R0, #24


    LDR R2, =0xFFFFFF

    AND R1, R1, R2


    ORR R1, R0, R1


    B _send_fifo



/* =======================================================
 * 2. ESPERA_VSYNC
 *
 * opcode = 00001
 *
 * ======================================================= */

asm_espera_vsync:

    LDR R1, =0x08000000

    B _send_fifo



/* =======================================================
 * 3. PALE_DEFINIR
 *
 * [31:27] opcode
 * [26:19] cor
 * [18:11] endereço
 *
 * ======================================================= */

asm_pale_definir:

    AND R0, R0, #0xFF

    LSL R0, R0, #19


    AND R1, R1, #0xFF

    LSL R1, R1, #11


    ORR R1, R0, R1


    LDR R2, =0x10000000

    ORR R1, R1, R2


    B _send_fifo



/* =======================================================
 * 4. SPR_CRIAR
 *
 * NOVO FORMATO:
 *
 * [31:27] opcode = 00011
 *
 * [26:24] registrador contendo X/Y
 *
 * [23:18] índice do sprite
 *         6 bits -> 0..63
 *
 * [17]    vazio
 *
 * [16:14] registrador contendo índice da imagem/MIF
 *
 * [13]    visibilidade
 *
 * [12]    espelhamento horizontal
 *
 * [11]    espelhamento vertical
 *
 * [10:0]  vazios
 *
 *
 * C:
 *
 * asm_spr_criar(
 *     reg_xy,
 *     indice,
 *     reg_mif,
 *     vis,
 *     esp_h,
 *     esp_v
 * )
 *
 *
 * AAPCS:
 *
 * R0 = reg_xy
 * R1 = indice
 * R2 = reg_mif
 * R3 = vis
 *
 * [SP]   = esp_h
 * [SP+4] = esp_v
 *
 * ======================================================= */

asm_spr_criar:

    /*
     * Salvamos 16 bytes.
     *
     * Portanto os argumentos que estavam originalmente:
     *
     * [SP]   -> passam a [SP + 16]
     * [SP+4] -> passam a [SP + 20]
     */

    PUSH {R4, R5, R6, LR}


    /* Opcode SPR_CRIAR */

    LDR R12, =0x18000000


    /* ---------------------------------------------------
     * Registrador X/Y
     *
     * R0 -> bits [26:24]
     * --------------------------------------------------- */

    AND R0, R0, #7

    ORR R12, R12, R0, LSL #24


    /* ---------------------------------------------------
     * Índice do sprite
     *
     * AGORA 6 BITS
     *
     * R1 -> bits [23:18]
     * --------------------------------------------------- */

    AND R1, R1, #0x3F

    ORR R12, R12, R1, LSL #18


    /* ---------------------------------------------------
     * Registrador do MIF
     *
     * NÃO É MAIS O ÍNDICE DA IMAGEM.
     *
     * R2 informa QUAL REGISTRADOR contém o índice.
     *
     * 3 bits -> R0..R7
     *
     * bits [16:14]
     *
     * --------------------------------------------------- */

    AND R2, R2, #7

    ORR R12, R12, R2, LSL #14


    /*
     * Bit 17 não recebe nada.
     *
     * Como R12 começou zerado nessa região,
     * ele permanece 0.
     */


    /* ---------------------------------------------------
     * Visibilidade
     *
     * bit 13
     * --------------------------------------------------- */

    AND R3, R3, #1

    ORR R12, R12, R3, LSL #13


    /* ---------------------------------------------------
     * Espelhamento horizontal
     *
     * argumento 5
     * bit 12
     * --------------------------------------------------- */

    LDR R4, [SP, #16]

    AND R4, R4, #1

    ORR R12, R12, R4, LSL #12


    /* ---------------------------------------------------
     * Espelhamento vertical
     *
     * argumento 6
     * bit 11
     * --------------------------------------------------- */

    LDR R4, [SP, #20]

    AND R4, R4, #1

    ORR R12, R12, R4, LSL #11


    /* Instrução pronta */

    MOV R1, R12


    POP {R4, R5, R6, LR}


    B _send_fifo



/* =======================================================
 * 5. SPR_MOVER
 *
 * IMPORTANTE:
 *
 * Como agora existem 64 sprites, SPR_MOVER também precisa
 * utilizar 6 bits para selecionar o sprite.
 *
 * Estou considerando:
 *
 * [31:27] opcode
 * [26:24] não utilizado
 * [23:18] índice do sprite
 * [17:14] não utilizado
 * [13:12] direção
 * [11:0]  vazios
 *
 * ======================================================= */

asm_spr_mover:

    /* índice 0..63 */

    AND R0, R0, #0x3F

    LSL R0, R0, #18


    /* direção */

    AND R1, R1, #3

    LSL R1, R1, #12


    ORR R1, R0, R1


    /* opcode 00100 */

    LDR R2, =0x20000000

    ORR R1, R1, R2


    B _send_fifo



/* =======================================================
 * 6. BG_TILE
 * ======================================================= */

asm_bg_tile:

    AND R0, R0, #0x1F

    LSL R0, R0, #22


    LDR R1, =0x28000000

    ORR R1, R1, R0


    B _send_fifo



/* =======================================================
 * 7. BG_MOVER
 * ======================================================= */

asm_bg_mover:

    AND R0, R0, #3

    LSL R0, R0, #25


    LDR R1, =0x30000000

    ORR R1, R1, R0


    B _send_fifo



/* =======================================================
 * 8. POLI_DEFINIR
 * ======================================================= */

asm_poli_definir:

    PUSH {R4, R5, R6, LR}


    LDR R12, =0x38000000


    /* Registrador X/Y */

    AND R0, R0, #7

    ORR R12, R12, R0, LSL #24


    /* Índice */

    AND R1, R1, #7

    ORR R12, R12, R1, LSL #21


    /* Largura */

    LDR R4, =0x1FF

    AND R2, R2, R4

    ORR R12, R12, R2, LSL #12


    /* Altura */

    AND R3, R3, #0xFF

    ORR R12, R12, R3, LSL #4


    /* Registrador da cor */

    LDR R4, [SP, #16]

    AND R4, R4, #3

    ORR R12, R12, R4, LSL #2


    /* Tipo */

    LDR R4, [SP, #20]

    AND R4, R4, #1

    ORR R12, R12, R4, LSL #1


    /* Visibilidade */

    LDR R4, [SP, #24]

    AND R4, R4, #1

    ORR R12, R12, R4


    MOV R1, R12


    POP {R4, R5, R6, LR}


    B _send_fifo



/* =======================================================
 * 9. POLI_MOVER
 * ======================================================= */

asm_poli_mover:

    AND R0, R0, #7

    LSL R0, R0, #24


    AND R1, R1, #3

    LSL R1, R1, #22


    ORR R1, R0, R1


    LDR R2, =0x40000000

    ORR R1, R1, R2


    B _send_fifo



/* FPS1: le a ultima janela completa de um segundo da FPGA.
 * Reutiliza mmio_ptr; nenhum ponteiro MMIO e entregue ao C.
 * Retorno: FPS >= 0, ou -1 se a interface nao suporta esta medicao. */
.text
.align 2
FUNC_DEF asm_gpu_ler_fps
asm_gpu_ler_fps:
    LDR R1, =mmio_ptr
    LDR R1, [R1]
    CMP R1, #0
    BEQ .Lfps_indisponivel

    DMB SY
    LDR R2, [R1, #0x0C]
    DMB SY
    LDR R3, =0x46505331
    CMP R2, R3
    BNE .Lfps_indisponivel

    LDR R0, [R1, #0x08]
    DMB SY
    BX LR

.Lfps_indisponivel:
    MVN R0, #0
    BX LR

.section .note.GNU-stack,"",%progbits
