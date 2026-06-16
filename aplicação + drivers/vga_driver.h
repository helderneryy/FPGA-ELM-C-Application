// Arquivo cabeçalho para o driver do VGA
#ifndef VGA_DRIVER_H
#define VGA_DRIVER_H
#include <stdint.h>

// Endereço base da ponte Lightweight HPS-to-FPGA
#define HW_REGS_BASE 0xFF200000
#define HW_REGS_SPAN 0x00040000 // 256 KB

// Offsets exatos
#define VGA_STATUS_OFFSET 0x00000030 // pio_vga_status
#define VGA_SIGNALS_OFFSET 0x00000040 // pio_vga_signals
#define VGA_DATA_OFFSET 0x00000050 // pio_data_in_vga

// Definições de resolução da tela real
#define VGA_WIDTH 320
#define VGA_HEIGHT 240

// Protótipos das funções do driver VGA
int vga_iniciar(void);
void vga_fechar(void);
void vga_reset(void);
void vga_enviar_pixel(uint16_t x, uint16_t y, uint8_t r, uint8_t g, uint8_t b);
void vga_limpar_tela(uint8_t r, uint8_t g, uint8_t b);
void vga_desenhar_imagem_mnist(const uint8_t *imagem_buffer);
void vga_modo_desenho(uint8_t *imagem_buffer);

#endif // VGA_DRIVER_H