#ifndef GPU_MOCK_H
#define GPU_MOCK_H
#include <stdint.h>
extern unsigned mock_comandos;
void mock_salvar(const char *caminho);
unsigned mock_imagem(unsigned instancia);
unsigned mock_escala(unsigned instancia);
unsigned mock_visivel(unsigned instancia);
#endif
