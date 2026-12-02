/* Declaracoes das rotinas Assembly chamadas pelo codigo C. */
#ifndef GPU_ISA_H
#define GPU_ISA_H

#include <stdint.h>

/* Inicialização/finalização do driver.
 * O mapeamento de /dev/mem e do MMIO é feito internamente em gpu_driver.S. */
int  asm_gpu_init(void);
void asm_gpu_close(void);
int asm_gpu_erro(void); /* 0=ok, 1=sem MMIO, 2=timeout da FIFO */

/* Instruções da ISA. A aplicação C não conhece nem recebe ponteiro MMIO. */
void asm_load_reg(uint32_t reg_dest, uint32_t valor);
void asm_espera_vsync(void);
void asm_pale_definir(uint32_t cor, uint32_t endereco);
void asm_spr_criar(uint32_t reg_fonte, uint32_t indice, uint32_t reg_mif,
                   uint32_t vis, uint32_t esp_h, uint32_t esp_v);
void asm_spr_mover(uint32_t indice, uint32_t direcao);
/* Seleciona o tilemap. O comando seguinte permite deslocar o cenario. */
void asm_bg_tile(uint32_t indice);
void asm_bg_mover(uint32_t direcao);
void asm_poli_definir(uint32_t reg_fonte, uint32_t indice,
                      uint32_t largura, uint32_t altura,
                      uint32_t reg_cor, uint32_t tipo, uint32_t vis);
void asm_poli_mover(uint32_t indice, uint32_t direcao);

/* FPS da ultima janela de 1 segundo da FPGA; -1 se indisponivel. */
int asm_gpu_ler_fps(void);

#endif
