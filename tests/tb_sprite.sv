`timescale 1ns/1ps
module tb_sprite;
    reg clk=0, reset=1, valid=0, mover=0, ativo=1, h=0, v=0, iniciar=0;
    reg [5:0] indice=0;
    reg [8:0] x=0;
    reg [7:0] y=0;
    reg [6:0] imagem=0;
    reg [1:0] escala=0, direcao=0;
    wire busy, done, frame_busy, frame_done, we;
    wire [16:0] address;
    wire [7:0] data_out;
    reg [7:0] framebuffer [0:76799];
    integer escritas=0;
    always #5 clk = ~clk;

    Motor_sprite dut (
        .clk(clk), .reset(reset), .next_x(10'd0), .next_y(10'd0),
        .valid(valid), .indice(indice), .busy(busy), .done(done),
        .config_x(x), .config_y(y), .config_img(imagem), .config_escala(escala),
        .config_ativo(ativo), .config_espelhado_H(h), .config_espelhado_V(v),
        .mover(mover), .direcao(direcao), .cor(), .frame_start(iniciar),
        .frame_busy(frame_busy), .frame_done(frame_done), .frame_we(we),
        .frame_write_address(address), .frame_write_data(data_out)
    );
    always @(posedge clk) if (we) begin
        if (address >= 76800) $fatal(1, "Endereco fora do framebuffer");
        if (data_out == 0) $fatal(1, "Pixel transparente gerou escrita");
        framebuffer[address] = data_out;
        escritas = escritas + 1;
    end

    task configurar(input [5:0] id, input [6:0] img, input [1:0] sc,
                    input [8:0] px, input [7:0] py, input vis,
                    input fh, input fv);
        begin
            @(negedge clk);
            indice=id; imagem=img; escala=sc; x=px; y=py; ativo=vis; h=fh; v=fv;
            mover=0; valid=1;
            @(negedge clk); valid=0;
            wait(done); @(negedge clk);
        end
    endtask

    task limpar;
        integer n;
        begin
            for (n=0; n<76800; n=n+1) framebuffer[n]=8'h55;
            escritas=0;
        end
    endtask

    task comecar;
        begin
            @(negedge clk); iniciar=1;
            @(negedge clk); iniciar=0;
        end
    endtask

    task terminar;
        integer ciclos;
        begin
            ciclos=0;
            while (!frame_done && ciclos < 400000) begin
                @(negedge clk); ciclos=ciclos+1;
            end
            if (!frame_done) $fatal(1, "Timeout na renderizacao");
            @(negedge clk);
        end
    endtask

    task conferir(input integer px, input integer py, input [7:0] esperado);
        begin
            if (framebuffer[py*320+px] !== esperado)
                $fatal(1, "Pixel (%0d,%0d): esperado %h recebido %h", px,py,esperado,framebuffer[py*320+px]);
        end
    endtask

    initial begin
        repeat(3) @(negedge clk);
        reset=0;
        configurar(0,0,1,0,0,1,0,0);
        configurar(63,1,1,0,0,1,0,0);
        limpar; comecar; terminar;
        conferir(0,0,8'hE0); // Transparencia do sprite 63 preserva o 0.
        conferir(1,0,8'h03);
        conferir(15,15,8'hFC);
        conferir(16,0,8'h55);
        if (escritas != 258) $fatal(1, "Contagem de pixels 1x incorreta: %0d", escritas);

        configurar(0,0,1,0,0,0,0,0);
        configurar(63,1,1,0,0,0,0,0);
        configurar(42,94,2,150,110,1,0,0);
        limpar; comecar; terminar;
        conferir(300,220,8'hFF); conferir(301,221,8'hFF);
        conferir(302,220,8'h55);
        if (escritas != 4) $fatal(1, "Corte 2x incorreto: %0d", escritas);

        configurar(42,94,0,64,44,1,0,0);
        limpar; comecar; terminar;
        conferir(256,176,8'hFF); conferir(259,179,8'hFF);
        conferir(316,176,8'h03); conferir(319,239,8'h1C);
        if (escritas != 48) $fatal(1, "Escala legada 4x incorreta");
        configurar(42,94,0,64,44,1,1,0);
        limpar; comecar; terminar;
        conferir(256,176,8'h03); conferir(316,176,8'hFF);
        conferir(256,236,8'h1C);
        configurar(42,94,0,64,44,1,0,1);
        limpar; comecar; terminar;
        conferir(316,176,8'h1C); conferir(256,236,8'hFF);

        configurar(42,94,0,511,255,1,0,0);
        limpar; comecar; terminar;
        if (escritas != 0) $fatal(1, "Coordenada grande deu a volta na tela");
        configurar(42,95,1,0,0,1,0,0);
        limpar; comecar; terminar;
        if (escritas != 0) $fatal(1, "Imagem fora da ROM nao foi ignorada");
        configurar(42,94,1,0,0,0,0,0);

        configurar(0,0,1,0,0,1,0,0);
        limpar; comecar;
        repeat(20) @(negedge clk);
        configurar(0,0,1,30,0,1,0,0); // Comando DURANTE o desenho.
        terminar;
        conferir(0,0,8'hE0); conferir(30,0,8'h55);
        limpar; comecar; terminar;
        conferir(0,0,8'h55); conferir(30,0,8'hE0);

        $display("OK: ROM sincrona, transparencia, prioridade 0/63, imagem 94, escalas 1/2/4, espelhos, corte e snapshot.");
        $finish;
    end
endmodule
