`timescale 1ns/1ps
// Coordena a base, sprites e troca dos DOIS framebuffers que ja existem.
// Quatro ciclos por pixel da base acomodam endereco/saida registrados da ROM.
module Renderizador_quadro (
    input wire clk,
    input wire reset,
    input wire vsync,
    input wire [7:0] cor_base,
    output reg [9:0] gpu_x,
    output reg [9:0] gpu_y,
    output wire sprite_frame_start,
    input wire sprite_frame_done,
    input wire sprite_we,
    input wire [16:0] sprite_address,
    input wire [7:0] sprite_data,
    output wire write_enable,
    output wire [16:0] write_address,
    output wire [7:0] write_data,
    output reg buffer_exibicao,
    output reg quadro_valido,
    output wire vsync_sincronizado,
    output reg [31:0] fps_fpga
);
    localparam [2:0] F_ENDERECO=0, F_ROM1=1, F_ROM2=2, F_WRITE=3,
               F_INICIA_SPR=4, F_ESPERA_SPR=5, F_ESPERA_VSYNC=6;
    reg [2:0] estado;
    (* ASYNC_REG = "TRUE" *) reg vsync_meta, vsync_sync;
    reg vsync_anterior;
    wire vsync_borda = vsync_anterior && !vsync_sync;
    assign vsync_sincronizado = vsync_sync;
    assign sprite_frame_start = estado == F_INICIA_SPR && !reset;
    wire escrita_sprite = estado == F_ESPERA_SPR;
    assign write_enable = !reset && (estado == F_WRITE || (escrita_sprite && sprite_we));
    assign write_address = escrita_sprite ? sprite_address : {7'b0, gpu_y} * 17'd320 + {7'b0, gpu_x};
    assign write_data = escrita_sprite ? sprite_data : cor_base;

    always @(posedge clk or posedge reset) begin
        if (reset) begin
            vsync_meta <= 1;
            vsync_sync <= 1;
            vsync_anterior <= 1;
        end else begin
            vsync_meta <= vsync;
            vsync_sync <= vsync_meta;
            vsync_anterior <= vsync_sync;
        end
    end

    always @(posedge clk or posedge reset) begin
        if (reset) begin
            estado <= F_ENDERECO;
            gpu_x <= 0;
            gpu_y <= 0;
            buffer_exibicao <= 0;
            quadro_valido <= 0;
        end else begin
            case (estado)
                F_ENDERECO: estado <= F_ROM1;
                F_ROM1: estado <= F_ROM2;
                F_ROM2: estado <= F_WRITE;
                F_WRITE: begin
                    if (gpu_x == 319) begin
                        gpu_x <= 0;
                        if (gpu_y == 239) begin
                            gpu_y <= 0;
                            estado <= F_INICIA_SPR;
                        end else begin
                            gpu_y <= gpu_y + 1'b1;
                            estado <= F_ENDERECO;
                        end
                    end else begin
                        gpu_x <= gpu_x + 1'b1;
                        estado <= F_ENDERECO;
                    end
                end
                F_INICIA_SPR: estado <= F_ESPERA_SPR;
                F_ESPERA_SPR: if (sprite_frame_done) estado <= F_ESPERA_VSYNC;
                F_ESPERA_VSYNC: if (vsync_borda) begin
                    buffer_exibicao <= ~buffer_exibicao;
                    quadro_valido <= 1;
                    estado <= F_ENDERECO;
                end
                default: estado <= F_ENDERECO;
            endcase
        end
    end

    // Conta trocas reais em janelas de um segundo no CLOCK_50 (50 MHz).
    // O resultado permanece estavel ate terminar a proxima janela.
    reg [25:0] ciclos_janela;
    reg [31:0] quadros_janela;
    wire troca_framebuffer = !reset && estado == F_ESPERA_VSYNC && vsync_borda;

    always @(posedge clk or posedge reset) begin
        if (reset) begin
            ciclos_janela <= 0;
            quadros_janela <= 0;
            fps_fpga <= 0;
        end else if (ciclos_janela == 26'd49999999) begin
            ciclos_janela <= 0;
            // Uma troca no ultimo ciclo tambem pertence a esta janela.
            fps_fpga <= quadros_janela + (troca_framebuffer ? 32'd1 : 32'd0);
            quadros_janela <= 0;
        end else begin
            ciclos_janela <= ciclos_janela + 1'b1;
            if (troca_framebuffer)
                quadros_janela <= quadros_janela + 1'b1;
        end
    end
endmodule