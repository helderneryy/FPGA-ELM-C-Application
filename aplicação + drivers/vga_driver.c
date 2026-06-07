#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include "vga_driver.h"

static int fd_mem = -1;
static void *vga_base_virtual = NULL;
static volatile uint32_t *vga_data_ptr = NULL;
static volatile uint32_t *vga_signals_ptr = NULL;
static volatile uint32_t *vga_status_ptr = NULL;

int vga_iniciar(void) {
    fd_mem = open("/dev/mem", (O_RDWR | O_SYNC));
    if (fd_mem < 0) {
        printf("[ERRO VGA] Nao foi possivel abrir /dev/mem\n");
        return -1;
    }

    vga_base_virtual = mmap(NULL, HW_REGS_SPAN, (PROT_READ | PROT_WRITE), MAP_SHARED, fd_mem, HW_REGS_BASE);
    if (vga_base_virtual == MAP_FAILED) {
        printf("[ERRO VGA] Erro no mmap\n");
        close(fd_mem);
        return -1;
    }

    // Mapeamento usando os offsets corretos (30, 40, 50)
    vga_status_ptr  = (volatile uint32_t *)((char *)vga_base_virtual + VGA_STATUS_OFFSET);
    vga_signals_ptr = (volatile uint32_t *)((char *)vga_base_virtual + VGA_SIGNALS_OFFSET);
    vga_data_ptr    = (volatile uint32_t *)((char *)vga_base_virtual + VGA_DATA_OFFSET);

    return 0;
}

void vga_fechar(void) {
    if (vga_base_virtual != NULL) {
        munmap(vga_base_virtual, HW_REGS_SPAN);
    }
    if (fd_mem >= 0) {
        close(fd_mem);
    }
    printf("[OK] Driver VGA fechado.\n");
}

void vga_reset(void) {
    *vga_signals_ptr = 0x02; // Ativa Reset (Bit 1 = 1, Bit 0 = 0)
    usleep(1000);            
    *vga_signals_ptr = 0x00; // Libera Reset
}

void vga_enviar_pixel(uint16_t x, uint16_t y, uint8_t r, uint8_t g, uint8_t b) {
    // Proteção contra coordenadas fora dos limites lógicos da tela de 320x240
    if (x >= VGA_WIDTH || y >= VGA_HEIGHT) return;

    // Montagem da palavra de 32 bits conforme os fios do ghrd_top.v:
    // Bits [28:19] = Y, Bits [18:9] = X, Bits [8:6] = R, Bits [5:3] = G, Bits [2:0] = B
    uint32_t palavra = ((uint32_t)(y & 0x3FF) << 19) |
                       ((uint32_t)(x & 0x3FF) << 9)  |
                       ((uint32_t)(r & 0x07)  << 6)  |
                       ((uint32_t)(g & 0x07)  << 3)  |
                       ((uint32_t)(b & 0x03));

    // Escreve no PIO de dados da VGA
    *vga_data_ptr = palavra;

    // Dá o pulso de Enable (Bit 0 = 1, mantém Reset/Bit 1 = 0)
    *vga_signals_ptr = 0x01;
    
    // Polling: Aguarda o sinal de "done" enviado pelo controlador VGA (PIO de status) ir para 1
    while ((*vga_status_ptr & 0x01) == 0);

    // Retorna o Enable para 0 para fechar o ciclo de escrita
    *vga_signals_ptr = 0x00;
}

void vga_limpar_tela(uint8_t r, uint8_t g, uint8_t b) {
    printf("[VGA] Limpando tela (%dx%d)...\n", VGA_WIDTH, VGA_HEIGHT);
    for (uint16_t y = 0; y < VGA_HEIGHT; y++) {
        for (uint16_t x = 0; x < VGA_WIDTH; x++) {
            vga_enviar_pixel(x, y, r, g, b);
        }
    }
    printf("[VGA] Tela limpa.\n");
}

// Desenha a imagem de 28x28 centralizada na tela de 320x240
void vga_desenhar_imagem_mnist(const uint8_t *imagem_buffer) {
    printf("[VGA] Renderizando imagem 28x28 centralizada...\n");
    
    // Calcula as coordenadas iniciais para centralizar perfeitamente a imagem de 28x28:
    // Centro X: (320 - 28) / 2 = 146
    // Centro Y: (240 - 28) / 2 = 106
    uint16_t inicio_x = (VGA_WIDTH - 28) / 2;
    uint16_t inicio_y = (VGA_HEIGHT - 28) / 2;
    
    for (int y = 0; y < 28; y++) {
        for (int x = 0; x < 28; x++) {
            uint8_t pixel_tom = imagem_buffer[y * 28 + x];

            // Mapeamento dos tons de cinza (0-255) para os níveis RGB do circuito (ex: RGB332)
            uint8_t r = (pixel_tom >> 5); // 3 bits
            uint8_t g = (pixel_tom >> 5); // 3 bits
            uint8_t b = (pixel_tom >> 6); // 2 bits

            // Calcula a coordenada final somando o deslocamento do centro
            uint16_t tela_x = inicio_x + x;
            uint16_t tela_y = inicio_y + y;

            vga_enviar_pixel(tela_x, tela_y, r, g, b);
        }
    }
    printf("[VGA] Imagem renderizada no monitor.\n");
}