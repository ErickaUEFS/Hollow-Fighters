VERILATOR ?= verilator
JOBS ?= 2
FLAGS = --binary --timing -j $(JOBS) -Wno-fatal

.PHONY: rtl lint clean
rtl:
	mkdir -p build/sprite build/quadro build/uc
	$(VERILATOR) $(FLAGS) --top-module tb_sprite --Mdir build/sprite ../fpga_testes/Motor_sprite.v rom_model.v tb_sprite.sv
	./build/sprite/Vtb_sprite
	$(VERILATOR) $(FLAGS) --top-module tb_quadro --Mdir build/quadro ../fpga_testes/Renderizador_quadro.v tb_quadro.sv
	./build/quadro/Vtb_quadro
	$(VERILATOR) $(FLAGS) --top-module tb_uc --Mdir build/uc ../fpga_testes/Unidade_Controle.v ../fpga_testes/Motor_sprite.v dependencias/banco_registradores.v rom_model.v tb_uc.sv
	./build/uc/Vtb_uc

lint:
	$(VERILATOR) --lint-only --timing --top-module ghrd_top -Wno-fatal ../fpga_testes/ghrd_top.v ../fpga_testes/Unidade_Controle.v ../fpga_testes/Motor_sprite.v ../fpga_testes/Renderizador_quadro.v rom_model.v dependencias/*.v

clean:
	rm -rf build
