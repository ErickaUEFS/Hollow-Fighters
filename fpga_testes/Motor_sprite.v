`timescale 1ns/1ps
// Sprites sequenciais sobre o framebuffer de tras, sem framebuffer extra.
// reg_imagem[6:0] = imagem; [8:7] = escala: 00=4x, 01=1x, 10=2x, 11=4x.
// X/Y continuam em unidades da escala escolhida (compatibilidade com 80x60).
module Motor_sprite (
    input wire clk,
    input wire reset,
    input wire [9:0] next_x,
    input wire [9:0] next_y,
    input wire valid,
    input wire [5:0] indice,
    output reg busy,
    output reg done,
    input wire [8:0] config_x,
    input wire [7:0] config_y,
    input wire [6:0] config_img,
    input wire [1:0] config_escala,
    input wire config_ativo,
    input wire config_espelhado_H,
    input wire config_espelhado_V,
    input wire mover,
    input wire [1:0] direcao,
    output wire [7:0] cor,
    input wire frame_start,
    output reg frame_busy,
    output reg frame_done,
    output wire frame_we,
    output wire [16:0] frame_write_address,
    output wire [7:0] frame_write_data
);
    // Interface antiga de cor nao participa mais da composicao da base.
    assign cor = 8'd0;

    reg [8:0] sprite_x [0:63];
    reg [7:0] sprite_y [0:63];
    reg [6:0] sprite_img [0:63];
    reg [1:0] sprite_escala [0:63];
    reg sprite_ativo [0:63];
    reg sprite_h [0:63];
    reg sprite_v [0:63];
    reg comando_done;
    integer i;

    function [1:0] deslocamento;
        input [1:0] codigo;
        begin
            case (codigo)
                2'b01: deslocamento = 0;
                2'b10: deslocamento = 1;
                default: deslocamento = 2;
            endcase
        end
    endfunction

    wire [1:0] escala_mov = deslocamento(sprite_escala[indice]);
    wire [8:0] limite_x = (9'd320 >> escala_mov) - 9'd16;
    wire [7:0] limite_y = (8'd240 >> escala_mov) - 8'd16;

    // Receber um comando e terminar um quadro sao operacoes independentes.
    always @(posedge clk or posedge reset) begin
        if (reset) begin
            busy <= 0;
            done <= 0;
            comando_done <= 0;
            for (i = 0; i < 64; i = i + 1) begin
                sprite_x[i] <= 0;
                sprite_y[i] <= 0;
                sprite_img[i] <= 0;
                sprite_escala[i] <= 0;
                sprite_ativo[i] <= 0;
                sprite_h[i] <= 0;
                sprite_v[i] <= 0;
            end
        end else begin
            done <= 0;
            if (comando_done) begin
                busy <= 0;
                done <= 1;
                comando_done <= 0;
            end else if (valid) begin
                busy <= 1;
                comando_done <= 1;
                if (mover) begin
                    case (direcao)
                        0: if (sprite_y[indice] > 0) sprite_y[indice] <= sprite_y[indice] - 1'b1;
                        1: if (sprite_y[indice] < limite_y) sprite_y[indice] <= sprite_y[indice] + 1'b1;
                        2: if (sprite_x[indice] > 0) sprite_x[indice] <= sprite_x[indice] - 1'b1;
                        3: if (sprite_x[indice] < limite_x) sprite_x[indice] <= sprite_x[indice] + 1'b1;
                        default: ;
                    endcase
                end else begin
                    sprite_x[indice] <= config_x;
                    sprite_y[indice] <= config_y;
                    sprite_img[indice] <= config_img;
                    sprite_escala[indice] <= config_escala;
                    sprite_ativo[indice] <= config_ativo;
                    sprite_h[indice] <= config_espelhado_H;
                    sprite_v[indice] <= config_espelhado_V;
                end
            end else begin
                busy <= 0;
            end
        end
    end

    // Fotografia dos atributos no inicio de cada quadro. Comandos novos so
    // alteram a proxima fotografia; um sprite nao se parte durante o desenho.
    reg [8:0] quadro_x [0:63];
    reg [7:0] quadro_y [0:63];
    reg [6:0] quadro_img [0:63];
    reg [1:0] quadro_escala [0:63];
    reg quadro_ativo [0:63];
    reg quadro_h [0:63];
    reg quadro_v [0:63];
    integer k;

    localparam [3:0] R_IDLE=0, R_ESCOLHE=1, R_ENDERECO=2, R_ROM1=3,
               R_ROM2=4, R_LATCH=5, R_WRITE=6, R_NEXT=7, R_DONE=8;
    reg [3:0] estado_render;
    reg [6:0] atual;
    reg [7:0] pixel;
    reg [1:0] sub_x, sub_y;
    reg [7:0] cor_pixel;
    reg [14:0] endereco_rom;
    wire [7:0] cor_rom;
    wire [5:0] id = atual[5:0];
    wire [1:0] escala = deslocamento(quadro_escala[id]);
    wire [2:0] fator = 3'd1 << escala;
    wire [3:0] rom_x = quadro_h[id] ? (4'd15 - pixel[3:0]) : pixel[3:0];
    wire [3:0] rom_y = quadro_v[id] ? (4'd15 - pixel[7:4]) : pixel[7:4];

    sprites95 rom (.address(endereco_rom), .clock(clk), .q(cor_rom));

    // Largura suficiente para detectar corte, sem overflow antes do teste.
    wire [11:0] destino_x = (({3'b0, quadro_x[id]} + {8'b0, pixel[3:0]}) << escala) + {10'b0, sub_x};
    wire [11:0] destino_y = (({4'b0, quadro_y[id]} + {8'b0, pixel[7:4]}) << escala) + {10'b0, sub_y};
    assign frame_we = estado_render == R_WRITE && cor_pixel != 0 &&
                      destino_x < 320 && destino_y < 240;
    assign frame_write_address = {5'b0, destino_y} * 17'd320 + {5'b0, destino_x};
    assign frame_write_data = cor_pixel;

    always @(posedge clk or posedge reset) begin
        if (reset) begin
            estado_render <= R_IDLE;
            frame_busy <= 0;
            frame_done <= 0;
            atual <= 0;
            pixel <= 0;
            sub_x <= 0;
            sub_y <= 0;
            cor_pixel <= 0;
            endereco_rom <= 0;
        end else begin
            frame_done <= 0;
            case (estado_render)
                R_IDLE: if (frame_start) begin
                    for (k = 0; k < 64; k = k + 1) begin
                        quadro_x[k] <= sprite_x[k];
                        quadro_y[k] <= sprite_y[k];
                        quadro_img[k] <= sprite_img[k];
                        quadro_escala[k] <= sprite_escala[k];
                        quadro_ativo[k] <= sprite_ativo[k];
                        quadro_h[k] <= sprite_h[k];
                        quadro_v[k] <= sprite_v[k];
                    end
                    frame_busy <= 1;
                    atual <= 0;
                    pixel <= 0;
                    estado_render <= R_ESCOLHE;
                end
                R_ESCOLHE: begin
                    if (atual == 64)
                        estado_render <= R_DONE;
                    else if (quadro_ativo[id] && quadro_img[id] < 95) begin
                        pixel <= 0;
                        estado_render <= R_ENDERECO;
                    end else
                        atual <= atual + 1'b1;
                end
                R_ENDERECO: begin
                    endereco_rom <= {quadro_img[id], rom_y, rom_x};
                    estado_render <= R_ROM1;
                end
                R_ROM1: estado_render <= R_ROM2;
                R_ROM2: estado_render <= R_LATCH;
                R_LATCH: begin
                    // A ROM enviada registra o endereco e tambem a saida.
                    cor_pixel <= cor_rom;
                    sub_x <= 0;
                    sub_y <= 0;
                    estado_render <= cor_rom == 0 ? R_NEXT : R_WRITE;
                end
                R_WRITE: begin
                    if ({1'b0, sub_x} + 3'd1 < fator)
                        sub_x <= sub_x + 1'b1;
                    else begin
                        sub_x <= 0;
                        if ({1'b0, sub_y} + 3'd1 < fator)
                            sub_y <= sub_y + 1'b1;
                        else
                            estado_render <= R_NEXT;
                    end
                end
                R_NEXT: begin
                    if (pixel == 255) begin
                        atual <= atual + 1'b1;
                        estado_render <= R_ESCOLHE;
                    end else begin
                        pixel <= pixel + 1'b1;
                        estado_render <= R_ENDERECO;
                    end
                end
                R_DONE: begin
                    frame_busy <= 0;
                    frame_done <= 1;
                    estado_render <= R_IDLE;
                end
                default: begin
                    frame_busy <= 0;
                    estado_render <= R_IDLE;
                end
            endcase
        end
    end
endmodule
