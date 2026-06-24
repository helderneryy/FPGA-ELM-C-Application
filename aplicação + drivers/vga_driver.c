/* Driver de controle do módulo VGA do coprocessador ELM na DE1-SoC.
Responsável por inicializar e gerenciar o acesso via MMIO ao controlador
VGA implementado no FPGA, provendo funções para envio de pixels, limpeza
de tela, renderização de imagens 28x28 e modo de desenho interativo com mouse USB. */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h> // Para as funções mmap e munmap
#include <string.h>
#include <termios.h> // Para as funções tcgetattr/tcsetattr
#include "vga_driver.h"

static int fd_mem = -1;               // File descriptor de /dev/mem (-1 = não aberto)
static void *vga_base_virtual = NULL; // Ponteiro p onde o kernel vai mapear a memória física do FPGA no espaço virtual do processo

/* Ponteiros para os registradores individuais do controlador VGA no FPGA.
OBS.: O volatile diz ao compilador "não otimize leituras/escritas aqui, pois
o hardware pode mudar esse valor a qualquer momento"*/
static volatile uint32_t *vga_data_ptr = NULL;
static volatile uint32_t *vga_signals_ptr = NULL;
static volatile uint32_t *vga_status_ptr = NULL;

/* Função responsável por abrir /dev/mem e mapear a região do controlador VGA via MMIO,
inicializando os ponteiros para os registradores de dados, sinais e status */
int vga_iniciar(void)
{
    /* O_RDWR = leitura e escrita.
    O_SYNC = garante que escritas não ficam presas em cache */
    fd_mem = open("/dev/mem", (O_RDWR | O_SYNC));
    if (fd_mem < 0)
    {
        printf("[ERRO VGA] Nao foi possivel abrir /dev/mem\n");
        return -1;
    }

    // Mapeamento de uma região de memória física para um endereço virtual
    vga_base_virtual = mmap(NULL, HW_REGS_SPAN, (PROT_READ | PROT_WRITE), MAP_SHARED, fd_mem, HW_REGS_BASE);
    if (vga_base_virtual == MAP_FAILED)
    {
        printf("[ERRO VGA] Erro no mmap\n");
        close(fd_mem);
        return -1;
    }
    // Divide a janela mapeada em ponteiros específicos para cada registrador do controlador VGA
    vga_status_ptr = (volatile uint32_t *)((char *)vga_base_virtual + VGA_STATUS_OFFSET);
    vga_signals_ptr = (volatile uint32_t *)((char *)vga_base_virtual + VGA_SIGNALS_OFFSET);
    vga_data_ptr = (volatile uint32_t *)((char *)vga_base_virtual + VGA_DATA_OFFSET);

    return 0;
}

// Função responsável por desfazer o mapeamento de memória e fechar o file descriptor de /dev/mem
void vga_fechar(void)
{
    if (vga_base_virtual != NULL)
    {
        munmap(vga_base_virtual, HW_REGS_SPAN);
    }
    if (fd_mem >= 0)
    {
        close(fd_mem);
    }
    printf("[OK] Driver VGA fechado.\n");
}

// Função responsável por enviar um pulso de reset ao controlador VGA via registrador de sinais
void vga_reset(void)
{
    *vga_signals_ptr = 0x02; // Ativa reset
    usleep(1000);            // Aguarda 1ms para o hardware processar
    *vga_signals_ptr = 0x00; // Libera reset
}

/* Função responsável por empacotar as coordenadas e cor em uma palavra de 32 bits e a enviar
ao controlador VGA via handshake com o registrador de status */
void vga_enviar_pixel(uint16_t x, uint16_t y, uint8_t r, uint8_t g, uint8_t b)
{
    if (x >= VGA_WIDTH || y >= VGA_HEIGHT) // Ignora pixels fora da tela
        return;

    /* Empacota todas as informações do pixel em uma única
    palavra de 32 bits, conforme o protocolo do IP-Core VGA */
    uint32_t palavra = ((uint32_t)(y & 0x3FF) << 19) |
                       ((uint32_t)(x & 0x3FF) << 9) |
                       ((uint32_t)(r & 0x07) << 6) |
                       ((uint32_t)(g & 0x07) << 3) |
                       ((uint32_t)(b & 0x03));

    *vga_data_ptr = palavra;
    *vga_signals_ptr = 0x01;

    // Sequência de handshake com o hardware
    while ((*vga_status_ptr & 0x01) == 0)
        ;
    *vga_signals_ptr = 0x00;
}

// Função responsável por preencher todos os pixels da tela com a cor especificada
void vga_limpar_tela(uint8_t r, uint8_t g, uint8_t b)
{
    for (uint16_t y = 0; y < VGA_HEIGHT; y++)
    {
        for (uint16_t x = 0; x < VGA_WIDTH; x++)
        {
            vga_enviar_pixel(x, y, r, g, b);
        }
    }
}

// Renderiza um buffer 28x28 na tela com escala x8 (224x224), centralizado
void vga_desenhar_imagem_mnist(const uint8_t *imagem_buffer)
{
    /* Calcula onde começa o bloco 168×168 para centralizá-lo na tela.
    Cada pixel da imagem 28×28 vira um bloco de 6×6 pixels na tela */
    printf("[VGA] Renderizando imagem 28x28 com escala x8 (224x224)...\n");
    const int escala = 8;
    const int tamanho_redimensionado = 28 * escala;
    uint16_t inicio_x = (VGA_WIDTH - tamanho_redimensionado) / 2;
    uint16_t inicio_y = (VGA_HEIGHT - tamanho_redimensionado) / 2;
    vga_limpar_tela(0, 0, 0);

    for (int y = 0; y < 28; y++)
    {
        for (int x = 0; x < 28; x++)
        {
            uint8_t pixel_tom = imagem_buffer[y * 28 + x];

            // Converte o tom de cinza (0–255) para o formato RGB reduzido do IP-Core
            uint8_t r = (pixel_tom >> 5);
            uint8_t g = (pixel_tom >> 5);
            uint8_t b = (pixel_tom >> 6);

            if (b == 3)
            {
                r = 6;
                g = 6;
            }

            // Para cada pixel da matriz 28×28, pinta um bloco de escala × escala pixels na tela
            for (int dy = 0; dy < escala; dy++)
            {
                for (int dx = 0; dx < escala; dx++)
                {
                    uint16_t tela_x = inicio_x + (x * escala) + dx;
                    uint16_t tela_y = inicio_y + (y * escala) + dy;
                    vga_enviar_pixel(tela_x, tela_y, r, g, b);
                }
            }
        }
    }
    printf("[VGA] Imagem ampliada renderizada com sucesso no monitor.\n");
}

/* Ativa o canvas interativo 224x224: lê eventos do mouse USB para pintar
pixels no buffer e exibe o resultado em tempo real na VGA utilizando
atualização seletiva para eliminar flickers. */
void vga_modo_desenho(uint8_t *imagem_buffer)
{
    /* O_NONBLOCK faz o read retornar imediatamente mesmo sem dados disponíveis,
    em vez de travar o programa esperando */
    int fd_mouse = open("/dev/input/mouse0", O_RDONLY | O_NONBLOCK);
    if (fd_mouse < 0)
    {
        fd_mouse = open("/dev/input/mice", O_RDONLY | O_NONBLOCK);
        if (fd_mouse < 0)
        {
            printf("[ERRO MOUSE] Nao foi possivel abrir /dev/input/mouse0 ou mice.\n");
            return;
        }
    }

    // Reconfigura o terminal para capturar tecla sem Enter.
    struct termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    int oldf = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, oldf | O_NONBLOCK);

    printf("\n>>> MODO DESENHO ATIVADO <<<\n");
    printf("- Arraste com o Botao Esquerdo para pintar\n");
    printf("- Clique com o Botao Direito para limpar\n");
    printf("- Pressione qualquer tecla para SALVAR e SAIR\n\n");
    fflush(stdout);

    // Define os limites do canvas 224×224 centralizado na tela
    const int escala = 8;
    int inicio_x = (VGA_WIDTH - (28 * escala)) / 2;
    int inicio_y = (VGA_HEIGHT - (28 * escala)) / 2;
    int fim_x = inicio_x + (28 * escala);
    int fim_y = inicio_y + (28 * escala);

    // Posiciona o cursor no centro do canvas ao iniciar
    int cursor_x = inicio_x + (14 * escala);
    int cursor_y = inicio_y + (14 * escala);
    int old_cursor_x = cursor_x;
    int old_cursor_y = cursor_y;

    // Limpa a tela inteira apenas uma vez ao iniciar o canvas
    vga_limpar_tela(0, 0, 0);

    // Desenha o conteúdo inicial caso já exista algo no buffer
    for (int y = 0; y < 28; y++) {
        for (int x = 0; x < 28; x++) {
            if (imagem_buffer[y * 28 + x]) {
                for (int dy = 0; dy < escala; dy++) {
                    for (int dx = 0; dx < escala; dx++) {
                        vga_enviar_pixel(inicio_x + (x * escala) + dx, inicio_y + (y * escala) + dy, 6, 6, 3);
                    }
                }
            }
        }
    }

    uint8_t pacote_mouse[3];
    int executando = 1;

    // Limpa qualquer dado pendente no mouse antes de iniciar
    while (read(fd_mouse, pacote_mouse, 3) > 0);

    while (executando)
    {
        int bytes_lidos = read(fd_mouse, pacote_mouse, sizeof(pacote_mouse));

        if (bytes_lidos == 3)
        {
            int botao_esquerdo = pacote_mouse[0] & 0x01;
            int botao_direito = pacote_mouse[0] & 0x02;
            int8_t dx = (int8_t)pacote_mouse[1];
            int8_t dy = (int8_t)pacote_mouse[2];

            if (dx != 0 || dy != 0 || botao_esquerdo || botao_direito)
            {
                // PASSO 1: Apaga a cruz antiga restaurando o pixel original
                // Restaura o eixo horizontal antigo
                for (int d = -8; d <= 7; d++) {
                    int tx = old_cursor_x + d;
                    if (tx >= inicio_x && tx < fim_x) {
                        int mx = (tx - inicio_x) / escala;
                        int my = (old_cursor_y - inicio_y) / escala;
                        if (imagem_buffer[my * 28 + mx]) vga_enviar_pixel(tx, old_cursor_y, 6, 6, 3);
                        else vga_enviar_pixel(tx, old_cursor_y, 0, 0, 0);
                    }
                }
                // Restaura o eixo vertical antigo
                for (int d = -8; d <= 7; d++) {
                    int ty = old_cursor_y + d;
                    if (ty >= inicio_y && ty < fim_y) {
                        int mx = (old_cursor_x - inicio_x) / escala;
                        int my = (ty - inicio_y) / escala;
                        if (imagem_buffer[my * 28 + mx]) vga_enviar_pixel(old_cursor_x, ty, 6, 6, 3);
                        else vga_enviar_pixel(old_cursor_x, ty, 0, 0, 0);
                    }
                }

                // PASSO 2: Atualiza e trava as coordenadas
                cursor_x += dx;
                cursor_y -= dy; // Invertido, já que, no VGA, o Y cresce para baixo
                if (cursor_x < inicio_x) cursor_x = inicio_x;
                if (cursor_x >= fim_x) cursor_x = fim_x - 1;
                if (cursor_y < inicio_y) cursor_y = inicio_y;
                if (cursor_y >= fim_y) cursor_y = fim_y - 1;

                // PASSO 3: Limpeza completa (Botão Direito)
                if (botao_direito)
                {
                    memset(imagem_buffer, 0, 784);
                    // Varre e pinta apenas o quadrado do Canvas de preto (muito mais rápido que limpar a tela toda)
                    for (int ty = inicio_y; ty < fim_y; ty++) {
                        for (int tx = inicio_x; tx < fim_x; tx++) {
                            vga_enviar_pixel(tx, ty, 0, 0, 0);
                        }
                    }
                }

                // PASSO 4: Pintura (Botão Esquerdo)
                if (botao_esquerdo)
                {
                    int matriz_x = (cursor_x - inicio_x) / escala;
                    int matriz_y = (cursor_y - inicio_y) / escala;

                    // Pincel ajustado para a escala 8 (bloco 2x2 na matriz)
                    for (int bmy = 0; bmy <= 1; bmy++)
                    {
                        for (int bmx = 0; bmx <= 1; bmx++)
                        {
                            int ny = matriz_y + bmy;
                            int nx = matriz_x + bmx;
                            if (ny >= 0 && ny < 28 && nx >= 0 && nx < 28)
                            {
                                // Só desenha no hardware se o pixel ainda não estiver pintado
                                if (imagem_buffer[ny * 28 + nx] == 0) 
                                {
                                    imagem_buffer[ny * 28 + nx] = 255;
                                    // Pinta diretamente o bloco 8x8 correspondente no VGA
                                    for (int pdy = 0; pdy < escala; pdy++) {
                                        for (int pdx = 0; pdx < escala; pdx++) {
                                            vga_enviar_pixel(inicio_x + (nx * escala) + pdx, inicio_y + (ny * escala) + pdy, 6, 6, 3);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                // PASSO 5: Desenha a nova cruz na posição atualizada
                // Eixo Horizontal da Cruz
                for (int d = -8; d <= 7; d++) {
                    int tx = cursor_x + d;
                    if (tx >= inicio_x && tx < fim_x) {
                        vga_enviar_pixel(tx, cursor_y, 7, 0, 0); // Vermelho puro
                    }
                }
                // Eixo Vertical da Cruz
                for (int d = -8; d <= 7; d++) {
                    int ty = cursor_y + d;
                    if (ty >= inicio_y && ty < fim_y) {
                        vga_enviar_pixel(cursor_x, ty, 7, 0, 0); // Vermelho puro
                    }
                }

                old_cursor_x = cursor_x;
                old_cursor_y = cursor_y;
            }
        }

        char ch;
        if (read(STDIN_FILENO, &ch, 1) > 0)
        {
            executando = 0;
        }

        usleep(1000); // Pausa de 1ms por iteração para economizar CPU
    }

    // Restaura o terminal ao estado original, fecha o mouse e exibe a imagem final com a escala 6×6
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    fcntl(STDIN_FILENO, F_SETFL, oldf);
    close(fd_mouse);
    vga_desenhar_imagem_mnist(imagem_buffer);
    printf("[VGA] Modo desenho encerrado.\n");
}