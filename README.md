# Classificador de Dígitos Numéricos com ELM em FPGA — Interface HPS–FPGA

**Problema 2026.1 – Sistemas Digitais (TEC499)**  
**Universidade Estadual de Feira de Santana (UEFS)**  

[![DE1-SoC](https://img.shields.io/badge/Platform-DE1--SoC-blue.svg)](https://www.terasic.com.tw/cgi-bin/page/archive.pl?Language=English&No=836)
[![Quartus](https://img.shields.io/badge/Quartus-Prime-orange.svg)](https://www.intel.com/content/www/us/en/software/programmable/quartus-prime/overview.html)
[![ARM](https://img.shields.io/badge/ARM-Cortex--A9-green.svg)](https://developer.arm.com/ip-products/processors/cortex-a/cortex-a9)
[![C](https://img.shields.io/badge/Language-C-lightblue.svg)](https://devdocs.io/c/)

# Sumário 
- [1. Sobre o Projeto](#1-sobre-o-projeto)
- [2. Declaração do Problema e Requisitos](#2-declaração-do-problema-e-requisitos)
  - [2.1 Contexto](#21-contexto)
  - [2.2 Requisitos Funcionais](#22-requisitos-funcionais)
- [3. Fundamentação Teórica](#3-fundamentação-teórica)
  - [3.1 Controladora VGA e MMIO](#31-controladora-vga-e-mmio)
  - [3.2 Protocolo de Empacotamento do Pixel VGA](#32-protocolo-de-empacotamento-do-pixel-vga)
  - [3.3 Entrada via Mouse no Linux](#33-entrada-via-mouse-no-linux)
  - [3.4 Polling](#34-polling)
  - [3.5 Dataset MNIST](#35-dataset-mnist)
- [4. Arquitetura da Solução](#4-arquitetura-da-solução)
  - [4.1 Visão Geral](#41-visão-geral)
  - [4.2 Fluxo de Dados e Controle](#42-fluxo-de-dados-e-controle)
- [5. Manual do Sistema](#5-manual-do-sistema)
  - [5.1 Aplicação C](#51-aplicação-c)
  - [5.2 Driver VGA](#52-driver-vga)
- [6. Manual do Usuário](#6-manual-do-usuário)
  - [6.1 Requisitos de Hardware e Software](#61-requisitos-de-hardware-e-software)
  - [6.2 Compilação e Execução](#62-compilação-e-execução)
  - [6.3 Como Usar Cada Modo](#63-como-usar-cada-modo)
- [7. Testes e Validação](#7-testes-e-validação)
- [8. Resultados](#8-resultados)
- [9. Uso de IA no Projeto](#9-uso-de-ia-no-projeto)
- [10. Registro de Desenvolvimento](#10-registro-de-desenvolvimento)
- [11. Conclusão](#11-conclusão)
- [12. Referências](#12-referências)
<details>
<summary><h2> 1. Sobre o Projeto</h2></summary>

Este projeto foi desenvolvido como parte do Problema 2026.1 da disciplina Sistemas Digitais (TEC499) da Universidade Estadual de Feira de Santana (UEFS). A disciplina adota a metodologia de Aprendizagem Baseada em Problemas, onde os alunos desenvolvem soluções de forma progressiva ao longo de sessões tutoriais com metas definidas a cada encontro. O objetivo central é construir um classificador de imagens de dígitos numéricos embarcado em um SoC heterogêneo (ARM + FPGA), conectando na prática os conceitos de arquitetura de computadores, aceleração por hardware e interface sistema operacional/hardware.

O projeto é construído de forma progressiva ao longo de três marcos, onde cada um expande o anterior: o primeiro estabelece o núcleo de inferência em hardware, o segundo integra esse núcleo ao sistema operacional Linux via driver em Assembly, e o terceiro entrega a aplicação final com interface completa para o usuário. Este repositório documenta o sistema completo, com foco especial no Marco 3.

O sistema recebe uma imagem 28×28 pixels em escala de cinza representando um dígito (0–9), processa a classificação através de uma rede neural ELM (Extreme Learning Machine) acelerada na FPGA, e retorna o dígito previsto.

 </details>

 
<details>
<summary><h2> 2. Declaração do Problema e Requisitos</h2></summary>

A seguir, o contexto em que o Marco 3 se insere dentro do projeto e os requisitos funcionais que guiaram o desenvolvimento da aplicação.

### 2.1 Contexto

O Marco 3 representa a etapa final do projeto, onde todo o trabalho desenvolvido nos marcos anteriores é integrado em uma aplicação completa e utilizável. O desafio aqui não é mais construir o hardware ou o driver, mas sim criar uma interface que conecte o usuário ao sistema de forma intuitiva e funcional.

A aplicação foi desenvolvida em linguagem C e oferece três modos de operação distintos. No primeiro, o usuário fornece o caminho de uma imagem PNG via linha de comando e o sistema retorna o dígito classificado. No segundo, o usuário desenha o próprio dígito diretamente na tela usando o mouse, e o sistema classifica o que foi desenhado em tempo real. No terceiro, a aplicação processa um dataset inteiro de imagens e computa métricas de desempenho como acurácia, latência média, desvio padrão e throughput.

Toda a parte visual, tanto a exibição das imagens quanto a interface de desenho, é gerenciada pelo IP-Core VGA, integrado ao projeto nessa etapa. Isso torna o sistema não apenas funcional, mas também capaz de apresentar os resultados de forma visual e interativa.

### 2.2 Requisitos Funcionais

A tabela a seguir lista todos os requisitos funcionais do sistema e seus respectivos status de implementação:

![Tabela de Requisitos Funcionais](imagens/tabela%20de%20requisitos.png)

</details>

<details>
<summary><h2> 3. Fundamentação Teórica</h2></summary>

Antes de detalhar a arquitetura e a implementação do sistema, esta seção apresenta os conceitos técnicos fundamentais que sustentam o funcionamento do projeto, desde a comunicação entre processador e FPGA até a captura de dispositivos de entrada no Linux.

### 3.1 Controladora VGA e MMIO

A saída de vídeo da placa DE1-SoC é controlada por um IP-Core dedicado, acessível através da ponte Lightweight HPS-to-FPGA. Os registradores desse IP são mapeados em endereços físicos da memória do processador ARM através de uma técnica chamada MMIO (Memory-Mapped Input/Output), onde o processador não precisa de instruções especiais para acessar o hardware: basta ler ou escrever em um endereço de memória específico, como faria com qualquer variável na RAM. Na prática, a aplicação abre o dispositivo /dev/mem e utiliza *mmap()* para mapear a região física a partir de 0xFF200000 no espaço virtual do processo, obtendo ponteiros diretos para os registradores do controlador VGA e do co-processador ELM. A mesma técnica é utilizada pelo driver em Assembly para acessar os registradores do co-processador.

### 3.2 Protocolo de Empacotamento do Pixel VGA

O IP-Core VGA recebe um pixel por vez, codificado em uma única palavra de 32 bits. Essa palavra empacota as coordenadas X e Y do pixel junto com os componentes de cor no formato RGB 3-3-2: 3 bits para vermelho, 3 para verde e 2 para azul. Os 10 bits superiores (28:19) carregam a coordenada Y, os 10 seguintes (18:9) carregam a coordenada X, e os 8 bits inferiores carregam a cor. Após a escrita no registrador de dados, o driver aciona um pulso no registrador de sinais e aguarda o bit de conclusão (done) no registrador de status via polling, garantindo que o controlador processou o pixel antes de enviar o próximo.

### 3.3 Entrada via Mouse no Linux

No modo de desenho, a aplicação precisa capturar os movimentos e cliques do mouse em tempo real. No Linux, o dispositivo /dev/input/mouse0 fornece eventos brutos em pacotes de 3 bytes: o primeiro byte carrega as flags dos botões e os bits de sinal dos deslocamentos, enquanto o segundo e o terceiro byte carregam os deltas de movimento nos eixos X e Y como valores com sinal. A leitura desse dispositivo é feita em modo não-bloqueante, permitindo que o loop de desenho continue executando mesmo quando o mouse está parado, sem travar a aplicação esperando por novos eventos.

### 3.4 Polling
Para sincronizar o software com o hardware, o sistema utiliza polling. Após enviar os dados e acionar o sinal de start, a aplicação entra em um laço que lê repetidamente o registrador de status até que o sinal de done seja detectado. Essa técnica é utilizada tanto na comunicação com o co-processador ELM (aguardando o fim da inferência) quanto na comunicação com o controlador VGA (aguardando a confirmação de escrita de cada pixel). Embora existam alternativas mais eficientes como interrupções, o polling foi a escolha adequada para este projeto porque as operações são rápidas o suficiente para que o custo de espera ativa seja desprezível.

### 3.5 Dataset MNIST

As imagens utilizadas pelo sistema seguem o formato do dataset MNIST (Modified National Institute of Standards and Technology), uma base de dados clássica na área de aprendizado de máquina composta por 70.000 imagens de dígitos manuscritos (0–9), cada uma com 28×28 pixels em escala de cinza. O MNIST é amplamente utilizado como benchmark para avaliar algoritmos de classificação, e por isso foi adotado como referência neste projeto tanto para a inferência individual quanto para a avaliação de desempenho no modo benchmark.

</details>


<details>
<summary><h2> 4. Arquitetura da Solução</h2></summary>

Aqui é descrito como o sistema está organizado internamente, desde as camadas que o compõem até o caminho que os dados e comandos percorrem durante a operação.

### 4.1 Visão Geral

O sistema é composto por três camadas que trabalham em conjunto para realizar a classificação de dígitos. A camada mais próxima do usuário é a aplicação em C, responsável por gerenciar os modos de operação, capturar entradas e exibir os resultados via VGA. Abaixo dela está o driver em Assembly ARM, que faz a ponte entre o software e o hardware, controlando o co-processador via MMIO. Na base do sistema está o co-processador ELM implementado na FPGA, onde a inferência da rede neural é de fato executada.

Essa divisão em camadas garante que cada parte do sistema tenha uma responsabilidade bem definida, tornando o projeto mais organizado, fácil de manter e de expandir. A figura abaixo ilustra essa organização:

![Visão Geral do Sistema](imagens/Diagrama_de_fluxo.png)

Ao longo do Marco 3, algumas decisões de projeto foram tomadas para que essa integração funcionasse de forma estável. O driver do IP-Core VGA foi implementado em C em vez de Assembly porque lida com lógica mais complexa, como loops de renderização, leitura de dispositivos de entrada e cálculos de mapeamento de coordenadas. Dessa forma, o Assembly ficou restrito à comunicação direta com o hardware via MMIO, que é onde ele se destaca.

Para leitura de imagens PNG, a escolha foi a biblioteca *stb_image.h*, um arquivo único que não exige instalação de pacotes externos na placa. Ela carrega a imagem, extrai apenas os valores dos pixels descartando os metadados do formato PNG, e entrega os 784 bytes prontos para o co-processador. A comunicação com o IP-Core VGA seguiu o mesmo padrão de projeto do co-processador, usando três PIOs independentes na ponte Lightweight HPS-FPGA: um para os dados do pixel empacotados em 32 bits, um para os sinais de controle e um para o sinal de retorno *done*.

Em ambos os modos de operação, a escala de exibição foi fixada em 8 vezes, ampliando a imagem de 28×28 para 224×224 pixels na tela. Esse fator único simplifica o código e garante que a mesma resolução visual seja usada tanto na exibição de arquivos PNG quanto no canvas de desenho. O mapeamento matemático garante que o canvas exibido na tela e a matriz 28×28 enviada ao co-processador estejam sempre em sincronia, sem distorções.

A leitura do mouse foi feita via /dev/input/mouse0 em modo não-bloqueante, evitando que o loop de desenho travasse enquanto aguardava movimentos. O cursor foi implementado como uma cruz vermelha com clipping nos limites da área de desenho, impedindo que suas pontas deixassem rastros fora do canvas. Para eliminar o *flicker* causado pelo redesenho completo da tela a cada movimento, o modo de desenho utiliza atualização seletiva: apenas os pixels afetados pelo cursor e pelo pincel são redesenhados, enquanto o restante da tela permanece intacto. 

Para garantir que o buffer do desenho nunca fosse sobrescrito pelo carregamento de um arquivo PNG, a inferência do modo desenho e a inferência por arquivo foram separadas em funções distintas. No modo de desenho, um filtro de suavização (blur) é aplicado à imagem antes da inferência, aproximando o traço binário do mouse ao padrão de tons de cinza do dataset MNIST e melhorando a taxa de acerto.


### 4.2 Fluxo de Dados e Controle

O fluxo de dados do sistema varia conforme o modo de operação escolhido pelo usuário, mas em todos os casos o destino final é o mesmo: a imagem 28×28 pixels chega ao co-processador ELM, que executa a inferência e devolve o dígito previsto.

No modo de inferência por arquivo, o usuário informa o caminho de uma imagem PNG pelo menu. A aplicação C carrega o arquivo usando a biblioteca *stb_image.h*, que já entrega os 784 bytes em escala de cinza prontos para uso. Esses bytes são enviados ao co-processador via driver Assembly, enquanto a imagem ampliada em 8 vezes é renderizada simultaneamente no monitor pelo driver VGA.

No modo de desenho, o fluxo começa com o usuário traçando o dígito na tela com o mouse. Cada movimento capturado via /dev/input/mouse0 atualiza o canvas de 224×224 pixels exibido no monitor e, ao mesmo tempo, atualiza a matriz interna 28×28 através do mapeamento matemático inverso. Quando o usuário confirma o desenho, um filtro de suavização é aplicado à matriz para aproximar o traço ao padrão do MNIST, e então os dados são enviados ao co-processador para inferência.

Do ponto de vista do controle, a sequência de comandos entre as camadas segue sempre a mesma lógica independente do modo. A aplicação C inicia o fluxo chamando as funções do driver Assembly, que escrevem os dados diretamente nos registradores mapeados em memória via MMIO na ponte Lightweight HPS-FPGA. Em seguida, a aplicação aciona o sinal de *start* do co-processador e entra em *polling*, aguardando o sinal de *done* que confirma o fim da inferência. Para evitar uma condição de corrida causada pela diferença de velocidade entre o processador ARM e o clock da FPGA, uma pequena espera é inserida entre o envio do *start* e o início do *polling*. Quando o *done* é detectado, a aplicação lê o resultado e o exibe no terminal.

A figura abaixo ilustra a sequência de interações entre os componentes durante uma inferência:

```mermaid
sequenceDiagram
    participant User as Usuário
    participant App as Aplicação C
    participant DRV as Driver Assembly
    participant PIO as PIOs (LW Bridge)
    participant ELM as Co-processador ELM

    User->>App: Seleciona modo (arquivo / desenho / benchmark)
    App->>App: Carrega PNG ou captura mouse

    App->>DRV: Envia imagem (784 bytes)
    DRV->>PIO: Escreve via MMIO
    PIO->>ELM: Dados na BRAM

    App->>DRV: Envia pesos, bias e beta
    DRV->>PIO: Escreve via MMIO
    PIO->>ELM: Parâmetros na BRAM

    App->>DRV: Aciona START
    DRV->>PIO: Pulso START
    PIO->>ELM: start = 1

    ELM->>ELM: Executa inferência ELM

    ELM->>PIO: done = 1
    
    loop Polling
        App->>DRV: Lê DONE
        DRV->>PIO: Verifica sinal
    end

    PIO->>DRV: DONE detectado
    DRV->>App: Retorna resultado

    App->>User: Exibe dígito previsto no terminal
```

</details>


<details>
<summary><h2> 5. Manual do Sistema</h2></summary>

O co-processador ELM utilizado neste projeto foi desenvolvido e disponibilizado pelo monitor, e o driver Linux em Assembly foi desenvolvido no Marco 2. Os links para ambos os repositórios estão disponíveis na seção de Referências.

### 5.1 Aplicação 

A aplicação foi desenvolvida em linguagem C e representa a camada de software que conecta o usuário ao sistema de classificação. Ela oferece uma interface via menu interativo no terminal com 13 opções, e o hardware (co-processador e controlador VGA) é inicializado automaticamente na abertura do programa.

O modo de inferência por arquivo, acionado pela opção 1, executa o pipeline completo de forma automática: carrega a imagem PNG usando a biblioteca *stb_image.h*, exibe a imagem ampliada em 8x no monitor via driver VGA e envia os dados ao co-processador junto com os pesos, bias e beta. Após o envio do sinal de *start*, a aplicação aguarda o retorno via *polling* e exibe o dígito predito no terminal.

O modo de desenho, acionado pela opção 7, abre um canvas interativo no monitor onde o usuário pode desenhar o dígito com o mouse. O botão esquerdo pinta pixels com um pincel 2×2 na matriz interna 28×28, o botão direito limpa o canvas, e qualquer tecla encerra o modo. Ao sair, um filtro de suavização (blur) é aplicado à imagem para aproximar o traço binário do mouse ao padrão de tons de cinza do MNIST, e a inferência é executada automaticamente.

O modo benchmark, acionado pela opção 8, processa um dataset inteiro de imagens organizadas por classe (pastas de 0 a 9) e computa métricas de desempenho como acurácia global e por dígito, latência média, desvio padrão e throughput. Os resultados são exibidos no terminal e salvos em dois arquivos: um log tabular em CSV com o resultado de cada imagem e um sumário estatístico em TXT. As demais opções permitem enviar componentes individuais ao co-processador, alterar os caminhos dos arquivos de imagem, pesos, bias, beta e da pasta raiz do benchmark, além de ler o registrador de resultado bruto.

### 5.2 Driver VGA

O driver VGA foi implementado em C (*vga_driver.c*) e é responsável por toda a comunicação entre a aplicação e o controlador VGA implementado na FPGA. A escolha pela linguagem C em vez de Assembly se deu pela complexidade das operações envolvidas, como loops de renderização, leitura de dispositivos de entrada e cálculos de mapeamento de coordenadas.

A comunicação com o hardware é feita via MMIO, onde a função *vga_iniciar*() abre o /dev/mem e mapeia a região dos registradores do controlador VGA no espaço de memória virtual do processo usando mmap. A partir daí, três ponteiros dão acesso direto aos registradores: um para os dados do pixel, um para os sinais de controle e um para o status de retorno.

Cada pixel é enviado ao controlador como uma palavra de 32 bits que empacota as coordenadas X e Y junto com os componentes de cor no formato RGB 3-3-2. O layout da palavra é:

![Layout do Pixel VGA](imagens/Layout%20do%20Pixel%20VGA.png)

Por isso as cores têm resolução limitada: R e G vão de 0 a 7, enquanto B vai de 0 a 3. Após a escrita no registrador de dados, o driver aciona o sinal de write e aguarda o done do controlador via *polling* antes de prosseguir, garantindo o handshake correto entre o processador e a FPGA.

O módulo expõe seis funções para a aplicação. As funções *vga_iniciar*() e *vga_fechar()* gerenciam o ciclo de vida do mapeamento de memória. A função *vga_reset()* reinicia a máquina de estados do controlador enviando um pulso no registrador de sinais. A função *vga_limpar_tela()* preenche todos os pixels da tela com uma cor sólida. A função *vga_desenhar_imagem_mnist()* renderiza um buffer 28×28 ampliado em 8x (224×224 pixels) no centro da tela, convertendo cada tom de cinza para o formato RGB reduzido do IP-Core. Por fim, a função *vga_modo_desenho()* ativa o canvas interativo, onde a leitura do mouse em modo não-bloqueante e a atualização seletiva de pixels permitem que o usuário desenhe em tempo real sem flicker na tela.

</details>

<details>
<summary><h2> 6. Manual do Usuário</h2></summary>

Tudo o que é necessário para configurar, compilar e utilizar o sistema na placa DE1-SoC, desde os requisitos de hardware e software até o funcionamento de cada modo de operação.

### 6.1 Requisitos de Hardware e Software

Para executar o sistema, são necessários os seguintes componentes de hardware: placa DE1-SoC com o projeto Quartus gravado na FPGA, monitor com entrada VGA, mouse USB conectado à placa e cabo serial ou SSH para acesso ao terminal Linux.

Do lado do software, o sistema operacional Linux deve estar rodando no HPS da placa, com o compilador GCC com suporte à arquitetura ARM instalado e acesso root para mapeamento de memória via /dev/mem.

### 6.2 Compilação e Execução

Com os arquivos do projeto transferidos para a placa, basta executar os seguintes comandos no terminal:
*make build* 
*make run*

O comando make build compila os três módulos do projeto (*main.c*, *funcoes.s* e *vga_driver.c*) e gera o executável. O comando *make run* executa o programa com permissões de superusuário, necessárias para o acesso ao /dev/mem. Para limpar os arquivos compilados, basta usar make clean.

### 6.3 Como Usar Cada Modo

Ao iniciar, o programa inicializa automaticamente o hardware e exibe o menu com 13 opções. Os três modos principais de operação são:

Para classificar uma imagem PNG, selecione a opção 1. O sistema carrega a imagem do caminho configurado, exibe no monitor via VGA e executa a inferência completa, retornando o dígito predito no terminal. O caminho da imagem pode ser alterado pela opção 9.

Para desenhar um dígito com o mouse, selecione a opção 7. O canvas interativo abre no monitor e o cursor aparece como uma cruz vermelha. Arraste com o botão esquerdo para pintar, clique com o botão direito para limpar e pressione qualquer tecla para encerrar. Ao sair, o sistema aplica um filtro de suavização e executa a inferência automaticamente.

Para executar o benchmark, selecione a opção 8. O sistema processa todas as imagens PNG organizadas em subpastas numeradas de 0 a 9 dentro do diretório configurado e exibe as métricas de desempenho no terminal. Os resultados também são salvos em benchmark_log.csv e sumario.txt. O caminho raiz do benchmark pode ser alterado pela opção 13.

</details>


<details>
<summary><h2> 7. Testes e Validação</h2></summary>

Para garantir a confiabilidade do sistema, uma série de testes foi realizada ao longo do desenvolvimento, cobrindo tanto cenários de falha quanto a acurácia do classificador.

O co-processador ELM depende de três conjuntos de parâmetros para funcionar corretamente: os pesos da camada oculta, os vetores de bias e os coeficientes beta. Se qualquer um desses parâmetros estiver ausente na BRAM no momento da inferência, o cálculo será feito sobre valores indefinidos, produzindo um resultado que parece válido mas não tem significado algum. Esse tipo de falha é especialmente perigoso porque não gera nenhum erro visível: o co-processador simplesmente retorna um número entre 0 e 9, e o usuário não tem como saber que aquele resultado é lixo. Para verificar essa situação, tentamos acionar a inferência pela função *inferencia_completa()* sem que os arquivos de pesos estivessem disponíveis no caminho configurado. A função *carregar_arquivo()* detectou que o arquivo não pôde ser aberto, retornou um código de erro e o pipeline abortou antes de enviar o sinal de start ao co-processador, confirmando que a cadeia de verificações impede que a inferência rode com dados incompletos.

Outro risco identificado foi o envio de imagens com dimensões diferentes de 28×28, já que o co-processador espera receber exatamente 784 bytes como entrada. Se uma imagem fora do padrão fosse aceita, os dados seriam escritos na BRAM de forma desalinhada, potencialmente sobrescrevendo regiões de pesos ou bias e corrompendo não apenas a inferência atual mas também as seguintes. Para testar, tentamos carregar uma imagem PNG com resolução diferente. A biblioteca *stb_image.h* decodificou a imagem normalmente, mas antes de copiar os dados para o buffer, a função *carregar_png()* comparou a largura e a altura retornadas com os valores esperados. Como as dimensões não coincidiram, o carregamento foi rejeitado e o terminal exibiu as dimensões recebidas, permitindo que o usuário identifique e corrija o arquivo sem que nenhum dado inválido chegue ao co-processador.

Também testamos o comportamento do sistema ao receber um caminho de arquivo inexistente, algo comum durante o uso quando o usuário digita um caminho errado ou esquece de transferir um arquivo para a placa. Se essa situação não fosse tratada, a aplicação poderia tentar acessar memória inválida, travar ou deixar o hardware em estado inconsistente. Ao informar um caminho que não existia, a chamada de *stbi_load()* retornou erro e a aplicação exibiu uma mensagem indicando qual arquivo não pôde ser encontrado. O programa retornou ao menu mantendo o hardware e todos os buffers internos intactos, permitindo que o usuário corrija o caminho e tente novamente sem reiniciar o sistema.

No modo de desenho, o mouse controla a posição do cursor sobre um canvas de 224×224 pixels posicionado no centro da tela. Como o mouse reporta deslocamentos relativos sem limite físico, nada impede que os valores acumulados de coordenada ultrapassem a área do canvas. Se isso acontecesse sem tratamento, o driver VGA escreveria pixels em posições arbitrárias da tela, corrompendo a imagem exibida. Para testar, movimentamos o mouse deliberadamente para além dos limites do canvas em todas as quatro direções, com movimentos rápidos e lentos. Em todos os casos, o clipping aplicado nas coordenadas impediu que o cursor saísse da área válida, e nenhum pixel foi escrito fora da região de desenho.

Ainda no modo de desenho, verificamos se a limpeza do canvas pelo botão direito realmente eliminava todos os resíduos do desenho anterior. Ao desenhar múltiplos dígitos em sequência, é essencial que cada novo desenho parta de um estado completamente limpo, pois se o buffer interno de 28×28 mantivesse traços do desenho anterior, a próxima inferência seria feita sobre uma imagem contaminada. Após desenhar um dígito e pressionar o botão direito, o canvas no monitor foi imediatamente preenchido com preto e a matriz interna foi zerada com *memset()*. Em seguida, acionamos a inferência sobre o buffer limpo e o resultado retornado correspondeu ao de uma imagem totalmente preta, confirmando a limpeza completa.

Por fim, para medir a acurácia do classificador de forma objetiva e identificar em quais dígitos o modelo tem mais dificuldade, executamos o modo benchmark com o dataset completo de teste do MNIST, contendo 10.000 imagens organizadas em subpastas de 0 a 9. O benchmark processou cada imagem individualmente, executando o pipeline completo de carregamento, envio e inferência, e comparou o resultado previsto com o gabarito definido pelo nome da subpasta. As métricas calculadas incluem acurácia global, acurácia por dígito, latência média, desvio padrão e throughput. Todos os resultados foram salvos em um log CSV e em um arquivo TXT com o sumário estatístico. Os resultados detalhados são apresentados na seção seguinte.

</details>

<details>
<summary><h2> 8. Resultados</h2></summary>

O benchmark foi executado sobre o dataset completo de teste do MNIST, totalizando 10.000 imagens processadas pelo co-processador ELM. A acurácia global alcançada foi de 82,46%, com um throughput médio de 55,42 imagens por segundo. A latência média de inferência ficou em 16.740,77 µs por imagem, com um desvio padrão de apenas 80,66 µs, o que indica um tempo de execução bastante estável entre as inferências.

O dígito com melhor desempenho foi o 1, com 97,44% de acurácia, o que é esperado por se tratar de um dígito com formato simples e pouca variação entre amostras. O pior desempenho ficou com o dígito 5, que alcançou 64,13%, possivelmente devido à semelhança visual com os dígitos 3 e 8 em diversas escritas. O dígito 8 também apresentou acurácia mais baixa (72,38%), reforçando a hipótese de confusão entre dígitos com curvas semelhantes.

O baixo desvio padrão da latência confirma que o tempo de inferência é determinado predominantemente pelo clock da FPGA e pela lógica do co-processador, com influência mínima do software ou do barramento de comunicação.

</details>

<details>
<summary><h2> 9. Uso de IA no Projeto</h2></summary>

Durante o desenvolvimento do projeto, ferramentas de inteligência artificial generativa foram utilizadas como apoio em pontos específicos do processo.

A função de suavização (blur) aplicada no modo de desenho foi desenvolvida com auxílio de IA. A necessidade surgiu quando os primeiros testes mostraram que o traço binário do mouse, composto apenas por pixels com valor 0 ou 255, não se aproximava do padrão do dataset MNIST, onde os dígitos apresentam bordas suaves em tons de cinza. A IA ajudou a formular o filtro de média 3×3 que resolve esse problema.

Além disso, a IA foi utilizada como ferramenta de consulta ao longo do desenvolvimento, auxiliando na resolução de dúvidas sobre mapeamento de memória via mmap, manipulação de dispositivos de entrada no Linux, empacotamento de dados em registradores e lógica de renderização no VGA.

</details>

<details>
<summary><h2> 10. Registro de Desenvolvimento</h2></summary>

Esta seção apresenta alguns registros do processo de desenvolvimento, organizados a partir das metas definidas nas sessões tutoriais da disciplina. A cada sessão, objetivos específicos eram estabelecidos para guiar o progresso incremental do projeto.

Uma das primeiras metas foi estabelecer a comunicação com o IP-Core VGA e conseguir exibir um dígito na tela do monitor. Após configurar o mapeamento dos registradores e implementar o empacotamento dos pixels, o primeiro dígito do dataset MNIST apareceu na tela, confirmando que o pipeline de dados entre a aplicação e o controlador VGA estava funcional:

![Primeira exibição VGA](imagens/imagem1.jpg)

A meta seguinte foi implementar a captura do mouse e o modo de desenho interativo. O objetivo era permitir que o usuário traçasse dígitos diretamente no canvas e os visualizasse em tempo real. A imagem abaixo mostra um dos primeiros testes desse modo, onde um dígito foi desenhado com o mouse sobre o canvas de 224×224 pixels:

![Primeiro teste do modo desenho](imagens/imagem2.jpg)

Essa abordagem incremental, guiada pelas metas das sessões tutoriais, permitiu identificar e corrigir problemas isoladamente antes que eles se propagassem para o sistema completo.

</details>

<details>
<summary><h2> 11. Conclusão</h2></summary>

O projeto atingiu seu objetivo de construir um sistema embarcado completo para classificação de dígitos numéricos, integrando hardware dedicado, driver de comunicação e aplicação de usuário em uma única plataforma SoC. Ao longo dos três marcos, o sistema evoluiu de um co-processador isolado em simulação até uma aplicação 
funcional com três modos de operação, saída visual via VGA e métricas de desempenho automatizadas.

O benchmark realizado com 10.000 imagens do dataset MNIST resultou em uma acurácia global de 82,46%, com destaque para o dígito 1 (97,44%) e desempenho mais baixo no dígito 5 (64,13%). A latência média de 16.740 µs por inferência com desvio padrão de apenas 80 µs demonstra a estabilidade proporcionada pela execução em hardware dedicado na FPGA.

O modo de desenho interativo validou a integração entre mouse, driver VGA e co-processador em tempo real, enquanto o filtro de blur mostrou que um pós-processamento simples é capaz de aproximar entradas do mundo real ao padrão esperado pelo modelo. O modo benchmark, por sua vez, permitiu avaliar o desempenho do classificador de forma objetiva e reprodutível.

O principal aprendizado do projeto foi compreender na prática como as diferentes camadas de um sistema computacional se conectam, desde o hardware descrito em Verilog até a aplicação em C rodando sobre Linux, passando pela comunicação via MMIO e pelo controle de periféricos como VGA e mouse.

Entre as dificuldades enfrentadas durante o desenvolvimento, a mais impactante na acurácia do modo de desenho foi a diferença entre o traço produzido pelo mouse e o padrão das imagens do dataset MNIST. O mouse gera um traço puramente binário, onde cada pixel vale 0 ou 255, sem tons intermediários, enquanto as imagens do MNIST possuem bordas suaves com gradientes de cinza. Nos primeiros testes, a acurácia do modo de desenho era significativamente inferior à obtida com imagens do dataset, justamente porque o co-processador recebia uma entrada com distribuição de valores completamente diferente da que o modelo foi treinado para reconhecer. A solução foi implementar a função *aplicar_blur()*, um filtro de média 3×3 que suaviza as bordas do traço antes da inferência, aproximando a imagem desenhada ao padrão esperado. 

Outra dificuldade foi o flicker no modo de desenho: inicialmente, toda a tela era redesenhada a cada movimento do mouse, causando tremulação visível e prejudicando a experiência do usuário. A transição para atualização seletiva, onde apenas os pixels afetados pelo cursor e pelo pincel são redesenhados, exigiu repensar a lógica de renderização mas eliminou o problema por completo. Além disso, uma condição de corrida entre o processador ARM e o clock da FPGA fez com que o polling lesse o sinal de done antes que o co-processador tivesse tempo de processá-lo, retornando resultados inválidos. A inserção de uma pequena espera entre o envio do start e o início do polling resolveu o problema, mas identificar a causa raiz exigiu tempo considerável de depuração.

Como melhorias futuras, o sistema poderia ser expandido em diversas direções. A interface de usuário poderia migrar do menu textual para uma interface gráfica completa renderizada via VGA, com botões e feedback visual integrado. O modo de desenho poderia ser aprimorado com diferentes tamanhos de pincel, a possibilidade de desfazer traços e uma pré-visualização do resultado antes da confirmação. No lado do hardware, o aumento do número de neurônios na camada oculta da ELM poderia elevar a acurácia além dos 82,46% obtidos, ao custo de maior uso de recursos da FPGA. Por fim, o sistema poderia ser estendido para classificar outros tipos de imagens além de dígitos, desde que o modelo ELM fosse retreinado com o dataset apropriado.

</details>

<details>
<summary><h2> 12. Referências</h2></summary>

Co-processador ELM e Controladora VGA. Disponível em: https://github.com/DestinyWolf/Problema_SD_2026_1

Driver Linux em Assembly — Marco 2. Disponível em: https://github.com/helderneryy/FPGA-ELM-Linux-Driver

Biblioteca stb_image.h — Leitura de imagens PNG. Disponível em: https://github.com/nothings/stb

Dataset MNIST — Imagens de dígitos manuscritos usadas nos testes e benchmark. Disponível em: https://www.kaggle.com/datasets/hojjatk/mnist-dataset

DE1-SoC User Manual — Manual da placa, periféricos e VGA. Disponível em: https://people.ece.cornell.edu/land/courses/ece5760/DE1_SOC/DE1-SoC_User_manualv.1.2.2_revE.pdf

Cyclone V Hard Processor System Technical Reference Manual — Ponte Lightweight, MMIO e bridges HPS-FPGA. Disponível em: https://www.intel.com/content/www/us/en/docs/programmable/683126/21-2/hard-processor-system-technical-reference.html

ARM Cortex-A9 Technical Reference Manual — Processador usado no HPS da DE1-SoC. Disponível em: https://developer.arm.com/documentation/ddi0388/latest/

VGA Signal Timing — Especificação dos sinais de vídeo VGA. Disponível em: https://web.mit.edu/6.111/www/s2004/NEWKIT/vga.shtml

</details>