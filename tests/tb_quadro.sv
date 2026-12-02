`timescale 1ns/1ps
module tb_quadro;
    reg clk=0, reset=1, vsync=1, spr_done=0, spr_we=0;
    reg [7:0] cor1=0, cor2=0;
    wire [9:0] x,y;
    wire start, we, buffer_exibicao, quadro_valido;
    wire [16:0] endereco;
    wire [7:0] dado;
    integer escritas_base=0, escritas_sprite=0;
    always #5 clk=~clk;
    // Simula a latencia do background e permite conferir a associacao cor/endereco.
    always @(posedge clk) begin
        cor1 <= x[7:0] ^ y[7:0];
        cor2 <= cor1;
    end

    Renderizador_quadro dut (
        .clk(clk), .reset(reset), .vsync(vsync), .cor_base(cor2), .gpu_x(x), .gpu_y(y),
        .sprite_frame_start(start), .sprite_frame_done(spr_done),
        .sprite_we(spr_we), .sprite_address(17'd123), .sprite_data(8'hA5),
        .write_enable(we), .write_address(endereco), .write_data(dado),
        .buffer_exibicao(buffer_exibicao), .quadro_valido(quadro_valido), .vsync_sincronizado()
    );
    always @(posedge clk) if (we) begin
        if (endereco >= 76800) $fatal(1, "Escrita fora da tela");
        if (spr_we) begin
            if (endereco != 123 || dado != 8'hA5) $fatal(1, "Mux do sprite incorreto");
            escritas_sprite=escritas_sprite+1;
        end else begin
            if ({15'd0, endereco} != escritas_base) $fatal(1, "Base pulou/repetiu pixel: %0d/%0d",endereco,escritas_base);
            if (dado !== (x[7:0] ^ y[7:0])) $fatal(1, "Latencia cor/endereco incorreta");
            escritas_base=escritas_base+1;
        end
    end
    initial begin
        repeat(3) @(negedge clk); reset=0;
        repeat(10) @(negedge clk); vsync=0;
        repeat(8) @(negedge clk); vsync=1;
        if (buffer_exibicao || quadro_valido) $fatal(1, "Troca prematura durante a base");
        wait(start); @(negedge clk);
        if (escritas_base != 76800) $fatal(1, "Base incompleta: %0d",escritas_base);
        @(negedge clk);
        spr_we=1;
        repeat(3) @(negedge clk);
        spr_we=0;
        if (escritas_sprite != 3) $fatal(1, "Escritas de sprite perdidas");
        if (buffer_exibicao) $fatal(1, "Troca antes de frame_done");
        spr_done=1; @(negedge clk); spr_done=0;
        repeat(10) @(negedge clk);
        if (buffer_exibicao) $fatal(1, "Troca sem VSYNC");
        if (we) $fatal(1, "Escrita enquanto aguarda VSYNC");
        vsync=0;
        repeat(4) @(negedge clk);
        if (!buffer_exibicao || !quadro_valido) $fatal(1, "Troca de buffer nao ocorreu");
        $display("OK: 76800 pixels da base, latencia, mux de escrita, espera de sprites e troca somente em VSYNC.");
        $finish;
    end
    initial begin
        #10000000;
        $fatal(1,"Timeout no controlador de quadros");
    end
endmodule
