`timescale 1ns/1ps
// SOMENTE lint e simulacao de conexoes. NUNCA adicionar estas definicoes ao Quartus.
module clknew(input wire refclk, input wire rst, output wire outclk_0, output wire locked);
    assign outclk_0=refclk;
    assign locked=~rst;
endmodule
module altsource_probe #(
    parameter sld_instance_index=0, source_width=32, probe_width=10,
    parameter source_initial_value="0", enable_metastability="NO"
) (output wire [source_width-1:0] source, input wire [probe_width-1:0] probe);
    assign source=0;
endmodule
module tiles400(input wire [14:0] address, input wire clock, output reg [7:0] q);
    always @(posedge clock) q <= 0;
endmodule
