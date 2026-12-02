`timescale 1ns/1ps
// Modelo APENAS para simulacao: endereco e saida registrados, como na IP.
module sprites95(input wire [14:0] address, input wire clock, output reg [7:0] q);
    reg [7:0] memoria [0:32767];
    reg [14:0] endereco;
    integer i;
    initial begin
        for (i=0; i<32768; i=i+1) memoria[i] = 0;
        for (i=0; i<256; i=i+1) memoria[i] = 8'hE0;
        memoria[256+1] = 8'h03;
        memoria[256+255] = 8'hFC;
        memoria[94*256] = 8'hFF;
        memoria[94*256+15] = 8'h03;
        memoria[94*256+255] = 8'h1C;
    end
    always @(posedge clock) begin
        endereco <= address;
        q <= memoria[endereco];
    end
endmodule
