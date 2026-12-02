`timescale 1ns/1ps
module tb_uc;
    reg clk=0, reset=1, instrucao_valida=0;
    reg [31:0] ir=0;
    wire valid_busca, escrever, valid_sprite, busy_sprite, done_sprite;
    wire [2:0] escrita, leitura1, leitura2;
    wire [31:0] dado_escrita;
    wire [23:0] dado1, dado2;
    wire [5:0] id;
    wire [8:0] x;
    wire [7:0] y;
    wire [6:0] imagem;
    wire [1:0] escala, direcao;
    wire vis, h, v, mover;
    always #5 clk=~clk;

    banco_registradores banco (
        .clk(clk), .reset(reset), .escrever(escrever), .endereco_escrita(escrita),
        .dado_escrita(dado_escrita[23:0]), .endereco_leitura_1(leitura1),
        .dado_leitura_1(dado1), .endereco_leitura_2(leitura2), .dado_leitura_2(dado2)
    );
    Unidade_Controle uc (
        .clk(clk), .reset(reset), .valid_busca(valid_busca), .instrucao_valida(instrucao_valida),
        .IR(ir), .vsync(1'b1), .reg_write(escrever), .reg_endereco_escrita(escrita),
        .reg_dado_escrita(dado_escrita), .reg_endereco_leitura1(leitura1),
        .reg_dado_leitura1({8'd0,dado1}), .reg_endereco_leitura2(leitura2),
        .reg_dado_leitura2({8'd0,dado2}), .busy_rasterizador(1'b0), .done_rasterizador(1'b0),
        .valid_sprite(valid_sprite), .busy_sprite(busy_sprite), .done_sprite(done_sprite),
        .sprite_indice(id), .sprite_x(x), .sprite_y(y), .sprite_mif(imagem), .sprite_escala(escala),
        .sprite_visibilidade(vis), .sprite_espelhado_H(h), .sprite_espelhado_V(v),
        .sprite_mover(mover), .sprite_direcao(direcao),
        .busy_background(1'b0), .done_background(1'b0), .busy_palette(1'b0), .done_palette(1'b0)
    );
    Motor_sprite motor (
        .clk(clk), .reset(reset), .next_x(10'd0), .next_y(10'd0),
        .valid(valid_sprite), .indice(id), .busy(busy_sprite), .done(done_sprite),
        .config_x(x), .config_y(y), .config_img(imagem), .config_escala(escala),
        .config_ativo(vis), .config_espelhado_H(h), .config_espelhado_V(v),
        .mover(mover), .direcao(direcao), .frame_start(1'b0)
    );

    task enviar(input [31:0] palavra);
        begin
            wait(valid_busca);
            @(negedge clk); ir=palavra; instrucao_valida=1;
            @(negedge clk); instrucao_valida=0;
            // Aguarda a UC voltar a solicitar uma nova instrucao.
            wait(!valid_busca); wait(valid_busca);
            @(negedge clk);
        end
    endtask

    initial begin
        repeat(3) @(negedge clk); reset=0;
        enviar(32'h07001234); // LOAD R7, (18,52)
        enviar(32'h0600015E); // LOAD R6, imagem 94 + escala 2x
        enviar(32'h1FFDA000); // SPR_CRIAR R7, 63, R6, visivel
        if (motor.sprite_img[63] != 94 || motor.sprite_escala[63] != 2)
            $fatal(1,"Imagem/escala truncada entre banco, UC e motor");
        if (motor.sprite_x[63] != 18 || motor.sprite_y[63] != 52 || !motor.sprite_ativo[63])
            $fatal(1,"Posicao/visibilidade incorreta");
        enviar(32'h20FC3000); // SPR_MOVER 63, direita
        if (motor.sprite_x[63] != 19) $fatal(1,"Indice 63 truncado no movimento");
        $display("OK: instrucoes LOAD_REG/SPR_CRIAR/SPR_MOVER, banco de 24 bits, imagem 94 e instancia 63.");
        $finish;
    end
    initial begin
        #10000;
        $fatal(1,"Timeout na integracao UC/banco/motor");
    end
endmodule
