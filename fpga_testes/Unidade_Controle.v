`timescale 1ns/1ps
module Unidade_Controle (

    input wire clk,
    input wire reset,

    // =========================================================
    // Unidade de busca
    // =========================================================

    output reg        valid_busca,
    input wire        instrucao_valida,

    // =========================================================
    // Registrador de instrução
    // =========================================================

    input wire [31:0] IR,

    // =========================================================
    // VSYNC
    // =========================================================

    input wire vsync,

    // =========================================================
    // Banco de registradores
    // =========================================================

    output reg        reg_write,
    output reg [2:0]  reg_endereco_escrita,
    output reg [31:0] reg_dado_escrita,

    output reg [2:0]  reg_endereco_leitura1,
    input wire [31:0] reg_dado_leitura1,

    output reg [2:0]  reg_endereco_leitura2,
    input wire [31:0] reg_dado_leitura2,

    // =========================================================
    // Rasterizador
    // =========================================================

    output reg        valid_rasterizador,
    input wire        busy_rasterizador,
    input wire        done_rasterizador,

    output reg [2:0]  raster_indice,
    output reg [8:0]  raster_x,
    output reg [7:0]  raster_y,

    output reg [8:0]  raster_largura,
    output reg [7:0]  raster_altura,

    output reg [7:0]  raster_cor,

    output reg        raster_tipo,
    output reg        raster_visibilidade,

    output reg        raster_mover,
    output reg [1:0]  raster_direcao,

    // =========================================================
    // Sprite
    // =========================================================

    output reg        valid_sprite,
    input wire        busy_sprite,
    input wire        done_sprite,

    // 6 bits = sprites 0..63
    output reg [5:0]  sprite_indice,

    output reg [8:0]  sprite_x,
    output reg [7:0]  sprite_y,

    // 7 bits = imagens 0..127
    output reg [6:0]  sprite_mif,
    output reg [1:0]  sprite_escala,

    output reg        sprite_visibilidade,

    output reg        sprite_espelhado_H,
    output reg        sprite_espelhado_V,

    output reg        sprite_mover,
    output reg [1:0]  sprite_direcao,

    // =========================================================
    // Background
    // =========================================================

    output reg        valid_background,
    input wire        busy_background,
    input wire        done_background,

    output reg [4:0]  background_indice,

    output reg        background_mover,
    output reg [1:0]  background_direcao,

    // =========================================================
    // Palette
    // =========================================================

    output reg        valid_palette,
    input wire        busy_palette,
    input wire        done_palette,

    output reg [7:0]  palette_endereco,
    output reg [7:0]  palette_cor

);


    // =========================================================
    // OPCODES
    // =========================================================

    localparam OP_LOAD_REG      = 5'b00000;
    localparam OP_ESPERA_VSYNC  = 5'b00001;
    localparam OP_PALE_DEFINIR  = 5'b00010;
    localparam OP_SPR_CRIAR     = 5'b00011;
    localparam OP_SPR_MOVER     = 5'b00100;
    localparam OP_BG_TILE       = 5'b00101;
    localparam OP_BG_MOVER      = 5'b00110;
    localparam OP_POLI_DEFINIR  = 5'b00111;
    localparam OP_POLI_MOVER    = 5'b01000;


    // =========================================================
    // ESTADOS DA UNIDADE DE CONTROLE
    // =========================================================

    localparam MONITORAR = 1'b0;
    localparam EXECUTAR  = 1'b1;

    reg estado;


    // =========================================================
    // IDENTIFICAÇÃO DOS MOTORES
    // =========================================================

    localparam MOTOR_NENHUM     = 3'd0;
    localparam MOTOR_RASTER     = 3'd1;
    localparam MOTOR_SPRITE     = 3'd2;
    localparam MOTOR_BACKGROUND = 3'd3;
    localparam MOTOR_PALETTE    = 3'd4;

    reg [2:0] motor_esperado;

    reg esperando_motor;


    // =========================================================
    // OPCODE
    // =========================================================

    wire [4:0] opcode;

    assign opcode = IR[31:27];


    // =========================================================
    // DECODIFICAÇÃO PARA LEITURA DO BANCO DE REGISTRADORES
    // =========================================================
    //
    // POLI_DEFINIR:
    //
    // leitura 1:
    //     IR[26:24] -> registrador X/Y
    //
    // leitura 2:
    //     IR[3:2] -> registrador da cor
    //
    //
    // SPR_CRIAR:
    //
    // leitura 1:
    //     IR[26:24] -> registrador X/Y
    //
    // leitura 2:
    //     IR[16:14] -> registrador contendo índice da imagem
    //
    // =========================================================

    always @(*) begin

        // Valores padrão

        reg_endereco_leitura1 = 3'b000;
        reg_endereco_leitura2 = 3'b000;


        case (opcode)

            // -------------------------------------------------
            // POLÍGONO
            // -------------------------------------------------

            OP_POLI_DEFINIR: begin

                // Registrador contendo X/Y
                reg_endereco_leitura1 = IR[26:24];

                // Registrador contendo cor
                reg_endereco_leitura2 = {1'b0, IR[3:2]};

            end


            // -------------------------------------------------
            // SPRITE
            // -------------------------------------------------

            OP_SPR_CRIAR: begin

                // Registrador contendo X/Y
                reg_endereco_leitura1 = IR[26:24];

                // NOVO:
                // Registrador contendo índice da imagem
                reg_endereco_leitura2 = IR[16:14];

            end


            // -------------------------------------------------
            // DEFAULT
            // -------------------------------------------------

            default: begin

                reg_endereco_leitura1 = 3'b000;
                reg_endereco_leitura2 = 3'b000;

            end

        endcase

    end


    // =========================================================
    // MAPEAMENTO COMBINACIONAL DOS SINAIS PARA OS MOTORES
    // =========================================================

    always @(*) begin

        // =====================================================
        // VALORES PADRÃO - RASTERIZADOR
        // =====================================================

        raster_indice       = 3'b000;

        raster_x            = 9'b0;
        raster_y            = 8'b0;

        raster_largura      = 9'b0;
        raster_altura       = 8'b0;

        raster_cor          = 8'b0;

        raster_tipo         = 1'b0;
        raster_visibilidade = 1'b0;

        raster_mover        = 1'b0;
        raster_direcao      = 2'b00;


        // =====================================================
        // VALORES PADRÃO - SPRITE
        // =====================================================

        sprite_indice        = 6'b000000;

        sprite_x             = 9'b0;
        sprite_y             = 8'b0;

        sprite_mif           = 7'b0000000;
        sprite_escala        = 2'b00;

        sprite_visibilidade  = 1'b0;

        sprite_espelhado_H   = 1'b0;
        sprite_espelhado_V   = 1'b0;

        sprite_mover         = 1'b0;
        sprite_direcao       = 2'b00;


        // =====================================================
        // VALORES PADRÃO - BACKGROUND
        // =====================================================

        background_indice    = 5'b00000;

        background_mover     = 1'b0;
        background_direcao   = 2'b00;


        // =====================================================
        // VALORES PADRÃO - PALETTE
        // =====================================================

        palette_endereco     = 8'b0;
        palette_cor          = 8'b0;


        // =====================================================
        // POLI_DEFINIR
        // =====================================================

        if (opcode == OP_POLI_DEFINIR) begin

            /*
             * Primeiro registrador:
             *
             * [16:8] = X
             * [7:0]  = Y
             */

            raster_x = reg_dado_leitura1[16:8];

            raster_y = reg_dado_leitura1[7:0];


            /*
             * Segundo registrador:
             *
             * [7:0] = cor
             */

            raster_cor = reg_dado_leitura2[7:0];


            /*
             * Dados vindos diretamente da instrução
             */

            raster_indice = IR[23:21];

            raster_largura = IR[20:12];

            raster_altura = IR[11:4];

            raster_tipo = IR[1];

            raster_visibilidade = IR[0];

        end


        // =====================================================
        // POLI_MOVER
        // =====================================================

        else if (opcode == OP_POLI_MOVER) begin

            raster_indice = IR[26:24];

            raster_direcao = IR[23:22];

            raster_mover = 1'b1;

        end


        // =====================================================
        // SPR_CRIAR
        // =====================================================
        //
        // NOVA ISA:
        //
        // [31:27] = opcode
        //
        // [26:24] = registrador contendo X/Y
        //
        // [23:18] = índice do sprite
        //           6 bits -> 0..63
        //
        // [17] = vazio
        //
        // [16:14] = registrador contendo índice da imagem
        //
        // [13] = visibilidade
        //
        // [12] = espelhamento horizontal
        //
        // [11] = espelhamento vertical
        //
        // [10:0] = vazio
        //
        // =====================================================

        else if (opcode == OP_SPR_CRIAR) begin


            // -------------------------------------------------
            // POSIÇÃO
            // -------------------------------------------------
            //
            // reg_dado_leitura1 vem de:
            //
            // R[IR[26:24]]
            //

            sprite_x = reg_dado_leitura1[16:8];

            sprite_y = reg_dado_leitura1[7:0];


            // -------------------------------------------------
            // ÍNDICE DO SPRITE
            //
            // 6 bits
            //
            // 000000 = sprite 0
            // ...
            // 111111 = sprite 63
            // -------------------------------------------------

            sprite_indice = IR[23:18];


            // -------------------------------------------------
            // ÍNDICE DA IMAGEM
            // -------------------------------------------------
            //
            // IR[16:14] seleciona um registrador.
            //
            // reg_dado_leitura2 contém o VALOR desse registrador.
            //
            // Pegamos os 7 bits menos significativos.
            //
            // Isso permite imagens:
            //
            // 0 .. 127
            //
            // Exemplo:
            //
            // LOAD_REG R6, 33
            //
            // SPR_CRIAR ... reg_mif=R6
            //
            // reg_dado_leitura2 = 33
            //
            // sprite_mif = 33
            //
            // -------------------------------------------------

            sprite_mif = reg_dado_leitura2[6:0];
            sprite_escala = reg_dado_leitura2[8:7];


            // -------------------------------------------------
            // CONFIGURAÇÕES
            // -------------------------------------------------

            sprite_visibilidade = IR[13];

            sprite_espelhado_H = IR[12];

            sprite_espelhado_V = IR[11];

        end


        // =====================================================
        // SPR_MOVER
        // =====================================================
        //
        // Novo formato considerado:
        //
        // [31:27] opcode
        //
        // [23:18] índice do sprite
        //
        // [13:12] direção
        //
        // =====================================================

        else if (opcode == OP_SPR_MOVER) begin

            // 6 bits -> 64 sprites
            sprite_indice = IR[23:18];

            sprite_direcao = IR[13:12];

            sprite_mover = 1'b1;

        end


        // =====================================================
        // BG_TILE
        // =====================================================

        else if (opcode == OP_BG_TILE) begin

            background_indice = IR[26:22];

        end


        // =====================================================
        // BG_MOVER
        // =====================================================

        else if (opcode == OP_BG_MOVER) begin

            background_direcao = IR[26:25];

            background_mover = 1'b1;

        end


        // =====================================================
        // PALE_DEFINIR
        // =====================================================

        else if (opcode == OP_PALE_DEFINIR) begin

            palette_cor = IR[26:19];

            palette_endereco = IR[18:11];

        end

    end


    // =========================================================
    // MÁQUINA DE ESTADOS
    // =========================================================

    always @(posedge clk) begin

        // =====================================================
        // RESET
        // =====================================================

        if (reset) begin

            estado <= MONITORAR;

            motor_esperado <= MOTOR_NENHUM;

            esperando_motor <= 1'b0;


            // -------------------------------------------------
            // Busca
            // -------------------------------------------------

            valid_busca <= 1'b0;


            // -------------------------------------------------
            // Banco
            // -------------------------------------------------

            reg_write <= 1'b0;

            reg_endereco_escrita <= 3'b000;

            reg_dado_escrita <= 32'b0;


            // -------------------------------------------------
            // Motores
            // -------------------------------------------------

            valid_rasterizador <= 1'b0;

            valid_sprite <= 1'b0;

            valid_background <= 1'b0;

            valid_palette <= 1'b0;

        end


        // =====================================================
        // FUNCIONAMENTO NORMAL
        // =====================================================

        else begin

            /*
             * Todos esses sinais são pulsos.
             *
             * Portanto voltam automaticamente para zero
             * a cada clock.
             */

            valid_busca <= 1'b0;

            reg_write <= 1'b0;

            valid_rasterizador <= 1'b0;

            valid_sprite <= 1'b0;

            valid_background <= 1'b0;

            valid_palette <= 1'b0;


            // =================================================
            // FSM
            // =================================================

            case (estado)


                // =============================================
                // MONITORAR
                // =============================================

                MONITORAR: begin

                    esperando_motor <= 1'b0;

                    motor_esperado <= MOTOR_NENHUM;


                    /*
                     * Solicita próxima instrução.
                     */

                    valid_busca <= 1'b1;


                    /*
                     * A Unidade de Busca informa que existe
                     * uma instrução válida no IR.
                     */

                    if (instrucao_valida) begin

                        estado <= EXECUTAR;

                    end

                end


                // =============================================
                // EXECUTAR
                // =============================================

                EXECUTAR: begin


                    // =========================================
                    // JÁ ENVIOU UMA OPERAÇÃO PARA UM MOTOR
                    // =========================================

                    if (esperando_motor) begin


                        case (motor_esperado)


                            // ---------------------------------
                            // Rasterizador
                            // ---------------------------------

                            MOTOR_RASTER: begin

                                if (done_rasterizador) begin

                                    esperando_motor <= 1'b0;

                                    estado <= MONITORAR;

                                end

                            end


                            // ---------------------------------
                            // Sprite
                            // ---------------------------------

                            MOTOR_SPRITE: begin

                                if (done_sprite) begin

                                    esperando_motor <= 1'b0;

                                    estado <= MONITORAR;

                                end

                            end


                            // ---------------------------------
                            // Background
                            // ---------------------------------

                            MOTOR_BACKGROUND: begin

                                if (done_background) begin

                                    esperando_motor <= 1'b0;

                                    estado <= MONITORAR;

                                end

                            end


                            // ---------------------------------
                            // Palette
                            // ---------------------------------

                            MOTOR_PALETTE: begin

                                if (done_palette) begin

                                    esperando_motor <= 1'b0;

                                    estado <= MONITORAR;

                                end

                            end


                            // ---------------------------------
                            // Segurança
                            // ---------------------------------

                            default: begin

                                esperando_motor <= 1'b0;

                                estado <= MONITORAR;

                            end

                        endcase

                    end


                    // =========================================
                    // NOVA INSTRUÇÃO
                    // =========================================

                    else begin


                        case (opcode)


                            // =================================
                            // LOAD_REG
                            // =================================
                            //
                            // [26:24] = registrador destino
                            //
                            // [23:0] = valor
                            //
                            // =================================

                            OP_LOAD_REG: begin

                                reg_write <= 1'b1;

                                reg_endereco_escrita <= IR[26:24];


                                /*
                                 * Zero extension:
                                 *
                                 * 24 bits -> 32 bits
                                 */

                                reg_dado_escrita <= {
                                    8'b00000000,
                                    IR[23:0]
                                };


                                /*
                                 * LOAD_REG não utiliza motor.
                                 */

                                estado <= MONITORAR;

                            end


                            // =================================
                            // ESPERA_VSYNC
                            // =================================

                            OP_ESPERA_VSYNC: begin

                                /*
                                 * Permanece neste estado enquanto
                                 * VSYNC estiver baixo.
                                 */

                                if (vsync) begin

                                    estado <= MONITORAR;

                                end

                            end


                            // =================================
                            // PALETTE
                            // =================================

                            OP_PALE_DEFINIR: begin

                                valid_palette <= 1'b1;

                                esperando_motor <= 1'b1;

                                motor_esperado <= MOTOR_PALETTE;

                            end


                            // =================================
                            // SPRITE
                            // =================================

                            OP_SPR_CRIAR,
                            OP_SPR_MOVER: begin

                                valid_sprite <= 1'b1;

                                esperando_motor <= 1'b1;

                                motor_esperado <= MOTOR_SPRITE;

                            end


                            // =================================
                            // BACKGROUND
                            // =================================

                            OP_BG_TILE,
                            OP_BG_MOVER: begin

                                valid_background <= 1'b1;

                                esperando_motor <= 1'b1;

                                motor_esperado <= MOTOR_BACKGROUND;

                            end


                            // =================================
                            // RASTERIZADOR
                            // =================================

                            OP_POLI_DEFINIR,
                            OP_POLI_MOVER: begin

                                valid_rasterizador <= 1'b1;

                                esperando_motor <= 1'b1;

                                motor_esperado <= MOTOR_RASTER;

                            end


                            // =================================
                            // OPCODE INVÁLIDO
                            // =================================

                            default: begin

                                estado <= MONITORAR;

                            end

                        endcase

                    end

                end


                // =============================================
                // SEGURANÇA
                // =============================================

                default: begin

                    estado <= MONITORAR;

                    esperando_motor <= 1'b0;

                    motor_esperado <= MOTOR_NENHUM;

                end

            endcase

        end

    end

endmodule
