// Bibliotecas necessárias
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/time.h>
#include <math.h>
#include "funcoes.h"
#include "vga_driver.h"

#define STB_IMAGE_IMPLEMENTATION // Inclui o corpo das funções da biblioteca, não só as declarações
#define STBI_ONLY_PNG // Otimiza a compilação focando apenas no formato PNG
#include "stb_image.h"

// Tamanhos dos buffers
#define IMAGE_SIZE 784
#define W_IN_COUNT 100352
#define W_IN_BYTES (W_IN_COUNT * 2)
#define B_COUNT 128
#define B_BYTES (B_COUNT * 2)
#define BETA_COUNT 1280
#define BETA_BYTES (BETA_COUNT * 2)

// Buffers para armazenar os dados lidos dos arquivos binários
static uint8_t image_buffer[IMAGE_SIZE];
static uint16_t weights_buffer[W_IN_COUNT];
static uint16_t bias_buffer[B_COUNT];
static uint16_t beta_buffer[BETA_COUNT];

// Variáveis globais dinâmicas para os caminhos dos arquivos (configuráveis via scanf)
static char image_path[256] = "test/1/5.png";
static char weights_path[256] = "bins/W_in_q.bin";
static char bias_path[256] = "bins/b_q.bin";
static char beta_path[256] = "bins/beta_q.bin";
static char benchmark_path[256] = "test"; // Novo caminho raiz do benchmark

// Flags de controle de estado
static int hardware_init = 0;
static int img_carregada = 0;
static int pesos_carregados = 0;
static int bias_carregado = 0;
static int beta_carregado = 0;

// Carrega arquivo binário no buffer
static int carregar_arquivo(const char *caminho, void *buffer, size_t tamanho)
{
    FILE *f = fopen(caminho, "rb"); // "rb" = read binary
    if (!f)
    {
        printf("[ERRO] Nao foi possivel abrir: %s\n", caminho);
        fflush(stdout);
        return -1;
    }

    // Detecção de arquivos truncados ou corrompidos
    size_t lido = fread(buffer, 1, tamanho, f);
    fclose(f);
    if (lido != tamanho)
    {
        printf("[ERRO] Leitura incompleta em %s: %zu/%zu bytes\n", caminho, lido, tamanho);
        fflush(stdout);
        return -1;
    }
    printf("[OK] Arquivo carregado: %s\n", caminho);
    return 0;
}

// Função para carregar e validar arquivos PNG
static int carregar_png(const char *caminho, uint8_t *buffer_destino)
{
    // Conversão para escala de cinza
    int largura, altura, canais;
    uint8_t *dados_pixels = stbi_load(caminho, &largura, &altura, &canais, 1);
    if (!dados_pixels)
    {
        printf("[ERRO PNG] Nao foi possivel abrir ou decodificar: %s\n", caminho);
        fflush(stdout);
        return -1;
    }

    // Validação das dimensões das imagens 28x28
    if (largura != 28 || altura != 28)
    {
        printf("[ERRO PNG] Dimensoes invalidas: %dx%d. A imagem DEVE ser 28x28.\n", largura, altura);
        fflush(stdout);
        stbi_image_free(dados_pixels);
        return -1;
    }

    // Copia os 784 bytes para o buffer destino e libera a memória alocada internamente pela stbi_load
    memcpy(buffer_destino, dados_pixels, IMAGE_SIZE);
    stbi_image_free(dados_pixels);

    printf("[OK] PNG carregado com sucesso (%dx%d): %s\n", largura, altura, caminho);
    return 0;
}

// Função para realizar a inferência completa em sequência automática
static void inferencia_completa(void)
{
    resetar();
    limpar();
    printf("[OK] Reset e limpeza aplicados\n");

    if (carregar_png(image_path, image_buffer) != 0)
        return;

    vga_desenhar_imagem_mnist(image_buffer);
    send_image(image_buffer);
    printf("[OK] Imagem enviada ao coprocessador e exibida na VGA\n");

    if (carregar_arquivo(weights_path, weights_buffer, W_IN_BYTES) != 0)
        return;
    send_weights(weights_buffer, W_IN_COUNT);
    printf("[OK] Pesos enviados\n");

    if (carregar_arquivo(bias_path, bias_buffer, B_BYTES) != 0)
        return;
    send_bias(bias_buffer, B_COUNT);
    printf("[OK] Bias enviado\n");

    if (carregar_arquivo(beta_path, beta_buffer, BETA_BYTES) != 0)
        return;
    send_beta(beta_buffer, BETA_COUNT);
    printf("[OK] Beta enviado\n");

    send_start();
    printf("[OK] Inferencia iniciada, aguardando resultado...\n");

    polling();
    int digito = ler_resultado();
    printf("\n>>> Digito predito: %d <<<\n\n", digito);
}

// Função para aplicar suavização (blur) imitando as bordas em tons de cinza do MNIST
static void aplicar_blur(uint8_t* imagem) {
    uint8_t temp[784] = {0};
    for (int y = 0; y < 28; y++) {
        for (int x = 0; x < 28; x++) {
            int soma = 0, count = 0;
            for (int dy = -1; dy <= 1; dy++) {
                for (int dx = -1; dx <= 1; dx++) {
                    int ny = y + dy, nx = x + dx;
                    if (ny >= 0 && ny < 28 && nx >= 0 && nx < 28) {
                        soma += imagem[ny * 28 + nx];
                        count++;
                    }
                }
            }
            temp[y * 28 + x] = soma / count;
        }
    }
    for (int i = 0; i < 784; i++) imagem[i] = temp[i];
}

// Função de inferência para o modo desenho (BRAM já carregada)
static void inferencia_do_desenho(uint8_t *imagem_buffer)
{
    resetar();
    limpar();
    printf("[OK] Reset e limpeza aplicados ao hardware\n");

    // Aplica o filtro de suavização para aproximar o traço do mouse ao padrão do MNIST
    aplicar_blur(imagem_buffer);

    send_image(imagem_buffer);
    printf("[OK] Imagem desenhada enviada ao coprocessador\n");

    if (carregar_arquivo(weights_path, weights_buffer, W_IN_BYTES) != 0)
        return;
    send_weights(weights_buffer, W_IN_COUNT);
    printf("[OK] Pesos enviados\n");

    if (carregar_arquivo(bias_path, bias_buffer, B_BYTES) != 0)
        return;
    send_bias(bias_buffer, B_COUNT);
    printf("[OK] Bias enviado\n");

    if (carregar_arquivo(beta_path, beta_buffer, BETA_BYTES) != 0)
        return;
    send_beta(beta_buffer, BETA_COUNT);
    printf("[OK] Beta enviado\n");
    
    send_start();
    printf("[OK] Inferencia iniciada, aguardando hardware...\n");

    polling();

    int digito = ler_resultado();
    printf("\n>>> Resultado da predição: %d <<<\n\n", digito);
}
/* OBS.: A função inferencia_do_desenho possui diferença em relação à
função inferencia_completa pois a primeira não tem vga_desenhar_imagem_mnist,
dado que o canvas já está sendo exibido em tempo real pelo modo desenho */

// Função para o Modo de Validação / Benchmark Automatizado
static void executar_benchmark(void)
{
    printf("\n--------------- INICIANDO MODO BENCHMARK / VALIDAÇÃO ---------------\n");
    if (carregar_arquivo(weights_path, weights_buffer, W_IN_BYTES) != 0 ||
        carregar_arquivo(bias_path, bias_buffer, B_BYTES) != 0 ||
        carregar_arquivo(beta_path, beta_buffer, BETA_BYTES) != 0)
    {
        printf("[ERRO] Falha ao carregar os arquivos de parametros para o benchmark.\n");
        return;
    }

    // Carrega os parâmetros uma única vez antes do loop, já que os pesos não mudam entre inferências
    send_weights(weights_buffer, W_IN_COUNT);
    send_bias(bias_buffer, B_COUNT);
    send_beta(beta_buffer, BETA_COUNT);

    int total_imagens = 0;
    int total_acertos = 0;
    int acertos_por_digito[10] = {0};
    int total_por_digito[10] = {0};

    // Aloca dinamicamente espaço para até 10000 latências
    double *latencias = malloc(10000 * sizeof(double));
    double soma_latencias = 0.0;
    
    // Abertura do arquivo de log tabular (CSV)
    FILE *csv_log = fopen("benchmark_log.csv", "w");
    if (!csv_log)
    {
        printf("[ERRO] Nao foi possivel criar o arquivo de log CSV.\n");
        free(latencias);
        return;
    }

    // Abertura do arquivo de sumário estatístico (TXT)
    FILE *txt = fopen("sumario.txt", "w");
    if (!txt)
    {
        printf("[ERRO] Nao foi possivel criar o arquivo de txt TXT.\n");
        fclose(csv_log);
        free(latencias);
        return;
    }

    // O header define estritamente as colunas do CSV
    fprintf(csv_log, "Caminho_Imagem,Gabarito,Predicao,Resultado,Latencia_us\n");

    struct timeval t_ini_global, t_fim_global;
    gettimeofday(&t_ini_global, NULL);

    // Itera pelas pastas benchmark_path/0 a benchmark_path/9
    for (int digito_atual = 0; digito_atual <= 9; digito_atual++)
    {
        char caminho_subpasta[512];
        sprintf(caminho_subpasta, "%s/%d", benchmark_path, digito_atual);

        DIR *dir = opendir(caminho_subpasta);
        if (!dir)
        {
            printf("[AVISO] Nao foi possivel abrir a pasta: %s (Pulando...)\n", caminho_subpasta);
            continue;
        }

        struct dirent *entrada;
        while ((entrada = readdir(dir)) != NULL)
        {
            if (strcmp(entrada->d_name, ".") == 0 || strcmp(entrada->d_name, "..") == 0)
            {
                continue;
            }

            if (strstr(entrada->d_name, ".png") || strstr(entrada->d_name, ".PNG"))
            {
                char caminho_completo_img[512];
                sprintf(caminho_completo_img, "%s/%s", caminho_subpasta, entrada->d_name);

                if (carregar_png(caminho_completo_img, image_buffer) != 0)
                {
                    continue;
                }

                resetar();
                limpar();
                send_image(image_buffer);

                struct timeval t_ini_inf, t_fim_inf;

                // Mede apenas o tempo de inferência no hardware
                gettimeofday(&t_ini_inf, NULL);
                send_start();
                polling();
                gettimeofday(&t_fim_inf, NULL);

                int predicao = ler_resultado();

                double latencia_us = (double)(t_fim_inf.tv_sec - t_ini_inf.tv_sec) * 1000000.0 +
                                     (double)(t_fim_inf.tv_usec - t_ini_inf.tv_usec);

                total_imagens++;
                total_por_digito[digito_atual]++;
                latencias[total_imagens - 1] = latencia_us;
                soma_latencias += latencia_us;

                int acerto = (predicao == digito_atual);
                if (acerto)
                {
                    total_acertos++;
                    acertos_por_digito[digito_atual]++;
                }

                // Registros no arquivo CSV (Apenas linhas puras de dados)
                fprintf(csv_log, "%s,%d,%d,%s,%.2f\n",
                        caminho_completo_img,
                        digito_atual,
                        predicao,
                        acerto ? "Acerto" : "Erro",
                        latencia_us);
            }
        }
        closedir(dir);
    }

    gettimeofday(&t_fim_global, NULL);

    if (total_imagens == 0)
    {
        printf("[ERRO] Nenhuma imagem valida foi processada no benchmark.\n");
        fclose(csv_log);
        fclose(txt);
        free(latencias);
        return;
    }

    // Cálculo das métricas
    double tempo_total_global_s = (double)(t_fim_global.tv_sec - t_ini_global.tv_sec) +
                                  (double)(t_fim_global.tv_usec - t_ini_global.tv_usec) / 1000000.0;
    double latencia_media = soma_latencias / total_imagens;
    double throughput = (double)total_imagens / tempo_total_global_s;
    double acuracia_global = ((double)total_acertos / total_imagens) * 100.0;
    double soma_variancia = 0.0;
    for (int i = 0; i < total_imagens; i++)
    {
        soma_variancia += pow(latencias[i] - latencia_media, 2);
    }
    double desvio_padrao = sqrt(soma_variancia / total_imagens);

    // Exibição das métricas no terminal
    printf("\n\n--------------- RESULTADOS DO BENCHMARK ---------------\n");
    printf("Total de imagens processadas: %d\n", total_imagens);
    printf("Acuracia Global: %.2f%%\n", acuracia_global);
    printf("Throughput Medio: %.2f imagens/segundo\n", throughput);
    printf("Latencia Media: %.2f us\n", latencia_media);
    printf("Desvio Padrao da Latencia: %.2f us\n", desvio_padrao);
    printf("\nACURÁCIA DETALHADA POR DÍGITO:\n");
    for (int i = 0; i <= 9; i++)
    {
        if (total_por_digito[i] > 0)
        {
            double acuracia_digito = ((double)acertos_por_digito[i] / total_por_digito[i]) * 100.0;
            printf("  Digito %d: %3d/%3d acertos -> Metrica: %.2f%%\n",
                   i, acertos_por_digito[i], total_por_digito[i], acuracia_digito);
        }
        else
        {
            printf("  Digito %d: Nenhuma imagem encontrada.\n", i);
        }
    }

    // Gravação das métricas estruturadas no arquivo .TXT
    fprintf(txt, "Total de Imagens Processadas: %d\n", total_imagens);
    fprintf(txt, "Acuracia Global: %.2f%%\n", acuracia_global);
    fprintf(txt, "Throughput Medio: %.2f img/s\n", throughput);
    fprintf(txt, "Latencia Media: %.2f us\n", latencia_media);
    fprintf(txt, "Desvio Padrao da Latencia: %.2f us\n", desvio_padrao);
    fprintf(txt, "\n\n          ACURACIA DETALHADA POR DIGITO:          \n");

    for (int i = 0; i <= 9; i++)
    {
        if (total_por_digito[i] > 0)
        {
            double acuracia_digito = ((double)acertos_por_digito[i] / total_por_digito[i]) * 100.0;
            fprintf(txt, "Digito %d: %3d/%3d acertos -> Metrica: %.2f%%\n", 
                    i, acertos_por_digito[i], total_por_digito[i], acuracia_digito);
        }
        else
        {
            fprintf(txt, "  Digito %d: Nenhuma imagem encontrada.\n", i);
        }
    }

    // Fecha os arquivos de forma independente e limpa a memória
    fclose(csv_log);
    fclose(txt);
    free(latencias); 

    printf("\n[OK] Log salvo em: benchmark_log.csv\n");
    printf("[OK] txt estatistico salvo em: sumario.txt\n\n");
}

// Exibição do menu
static void exibir_menu(void)
{
    printf("\n--------------- ELM Digit Classifier ---------------\n");
    printf("  [1] Executar inferencia completa\n");
    printf("  [2] Carregar, enviar e exibir imagem na VGA\n");
    printf("  [3] Carregar e enviar pesos\n");
    printf("  [4] Carregar e enviar bias\n");
    printf("  [5] Carregar e enviar beta\n");
    printf("  [6] Ler registrador de resultado bruto\n");
    printf("  [7] Desenhar digito com o mouse\n");
    printf("  [8] Executar Modo Validação / Benchmark\n");
    printf("  [9] Alterar caminho da imagem (atual: %s)\n", image_path);
    printf("  [10] Alterar caminho dos pesos (atual: %s)\n", weights_path);
    printf("  [11] Alterar caminho do bias (atual: %s)\n", bias_path);
    printf("  [12] Alterar caminho do beta (atual: %s)\n", beta_path);
    printf("  [13] Alterar caminho raiz do benchmark (atual: %s)\n", benchmark_path);
    printf("  [0] Sair\n");
    printf("\nNumero da opcao desejada: ");
}

int main(void)
{
    int opcao;

    // Inicialização automática de hardware
    int ret = iniciar();
    int vga_ret = vga_iniciar();

    if (ret == 0 && vga_ret == 0)
    {
        hardware_init = 1;
        vga_reset();
        vga_limpar_tela(0, 0, 0);
    }
    else
    {
        printf("[ERRO] Falha ao inicializar os barramentos (Copro: %d | VGA: %d).\n", ret, vga_ret);
        return -1;
    }

    while (1)
    {
        exibir_menu();

        // Validação da entrada fornecida pelo usuário
        if (scanf("%d", &opcao) != 1)
        {
            while (getchar() != '\n');
            printf("[ERRO] Entrada invalida. Digite um numero.\n");
            continue;
        }

        // Captura e invalida qualquer resíduo na mesma linha (ex: "7.5" ou "7abc")
        char c_extra;
        int entrada_suja = 0;
        while ((c_extra = getchar()) != '\n' && c_extra != EOF)
        {
            if (c_extra != ' ' && c_extra != '\t')
            {
                entrada_suja = 1;
            }
        }
        if (entrada_suja)
        {
            printf("[ERRO] Entrada invalida. Numeros decimais ou caracteres extras nao sao permitidos.\n");
            continue;
        }

        // Switch case que chama a respectiva funcao escolhida pelo usuario
        switch (opcao)
        {

        case 0:
            fechar();
            vga_fechar();
            printf("Hardware liberado. Encerrando.\n");
            return 0;

        case 1:
            inferencia_completa();
            break;

        case 2:
            // Aplica reset implícito antes de carregar e transferir a imagem
            resetar();
            limpar();
            if (carregar_png(image_path, image_buffer) == 0)
            {
                vga_desenhar_imagem_mnist(image_buffer);
                send_image(image_buffer);
                img_carregada = 1;
                printf("[OK] Imagem copiada para o hardware e plotada no monitor.\n");
            }
            break;

        case 3:
            if (carregar_arquivo(weights_path, weights_buffer, W_IN_BYTES) == 0)
            {
                send_weights(weights_buffer, W_IN_COUNT);
                pesos_carregados = 1;
            }
            break;

        case 4:
            if (carregar_arquivo(bias_path, bias_buffer, B_BYTES) == 0)
            {
                send_bias(bias_buffer, B_COUNT);
                bias_carregado = 1;
            }
            break;

        case 5:
            if (carregar_arquivo(beta_path, beta_buffer, BETA_BYTES) == 0)
            {
                send_beta(beta_buffer, BETA_COUNT);
                beta_carregado = 1;
            }
            break;

        case 6:
            printf("\n>>> Valor authual no barramento de saida: %d <<<\n\n", ler_resultado());
            break;

        case 7:
            memset(image_buffer, 0, 784);
            vga_modo_desenho(image_buffer);
            inferencia_do_desenho(image_buffer);
            break;

        case 8:
            executar_benchmark();
            break;

        case 9:
            printf("Novo caminho da imagem: ");
            scanf("%255s", image_path);
            printf("[OK] Caminho da imagem updated.\n");
            if (carregar_png(image_path, image_buffer) == 0)
            {
                vga_desenhar_imagem_mnist(image_buffer);
                img_carregada = 1;
            }
            break;

        case 10:
            printf("Novo caminho dos pesos: ");
            scanf("%255s", weights_path);
            printf("[OK] Caminho dos pesos atualizado.\n");
            break;

        case 11:
            printf("Novo caminho do bias: ");
            scanf("%255s", bias_path);
            printf("[OK] Caminho dos bias atualizado.\n");
            break;

        case 12:
            printf("Novo caminho do beta: ");
            scanf("%255s", beta_path);
            printf("[OK] Caminho do beta atualizado.\n");
            break;
            
        case 13:
            printf("Novo caminho raiz do benchmark: ");
            scanf("%255s", benchmark_path);
            printf("[OK] Caminho raiz do benchmark updated.\n");
            break;

        default:
            printf("[ERRO] Opcao invalida.\n");
            break;
        }
    }
    return 0;
}