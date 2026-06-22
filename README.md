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
- [3. Arquitetura da Solução](#3-arquitetura-da-solução)
  - [3.1 Visão Geral](#31-visão-geral)
  - [3.2 Fluxo de Dados e Controle](#32-fluxo-de-dados-e-controle)
- [4. Manual do Sistema](#4-manual-do-sistema)
  - [4.1 Aplicação C](#41-aplicação-c)
  - [4.2 Driver VGA](#42-driver-vga)
- [5. Manual do Usuário](#5-manual-do-usuário)
  - [5.1 Requisitos de Hardware e Software](#51-requisitos-de-hardware-e-software)
  - [5.2 Compilação e Execução](#52-compilação-e-execução)
  - [5.3 Como Usar Cada Modo](#53-como-usar-cada-modo)
- [6. Testes e Validação](#6-testes-e-validação)
- [7. Resultados](#7-resultados)
- [8. Uso de IA no Projeto](#8-uso-de-ia-no-projeto)
- [9. Conclusão](#9-conclusão)
- [10. Referências](#10-referências) 
<details>
<summary><h2> 1. Sobre o Projeto</h2></summary>

Este projeto foi desenvolvido como parte do Problema 2026.1 da disciplina Sistemas Digitais (TEC499) da Universidade Estadual de Feira de Santana (UEFS). O objetivo central é construir um classificador de imagens de dígitos numéricos embarcado em um SoC heterogêneo (ARM + FPGA), conectando na prática os conceitos de arquitetura de computadores, aceleração por hardware e interface sistema operacional/hardware.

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

As imagens utilizadas pelo sistema seguem o formato do dataset MNIST (Modified National Institute of Standards and Technology), uma base de dados clássica na área de aprendizado de máquina composta por 70.000 imagens de dígitos manuscritos (0–9), cada uma com 28×28 pixels em escala de cinza. O MNIST é amplamente utilizado como benchmark para avaliar algoritmos de classificação, e por isso foi adotado como referência neste projeto tanto para a inferência individual quanto para a avaliação de desempenho no modo benchmark.

### 2.2 Requisitos Funcionais

A tabela a seguir lista todos os requisitos funcionais do sistema e seus respectivos status de implementação:

IMG

</details>


<details>
<summary><h2> 3. Arquitetura da Solução</h2></summary>

Aqui é descrito como o sistema está organizado internamente, desde as camadas que o compõem até o caminho que os dados e comandos percorrem durante a operação.

### 3.1 Visão Geral

O sistema é composto por três camadas que trabalham em conjunto para realizar a classificação de dígitos. A camada mais próxima do usuário é a aplicação em C, responsável por gerenciar os modos de operação, capturar entradas e exibir os resultados via VGA. Abaixo dela está o driver em Assembly ARM, que faz a ponte entre o software e o hardware, controlando o co-processador via MMIO. Na base do sistema está o co-processador ELM implementado na FPGA, onde a inferência da rede neural é de fato executada.

Essa divisão em camadas garante que cada parte do sistema tenha uma responsabilidade bem definida, tornando o projeto mais organizado, fácil de manter e de expandir. A figura abaixo ilustra essa organização:

IMG 

Ao longo do Marco 3, algumas decisões de projeto foram tomadas para que essa integração funcionasse de forma estável. O driver do IP-Core VGA foi implementado em C em vez de Assembly porque lida com lógica mais complexa, como loops de renderização, leitura de dispositivos de entrada e cálculos de mapeamento de coordenadas. Dessa forma, o Assembly ficou restrito à comunicação direta com o hardware via MMIO, que é onde ele se destaca.

Para leitura de imagens PNG, a escolha foi a biblioteca *stb_image.h*, um arquivo único que não exige instalação de pacotes externos na placa. Ela carrega a imagem, converte automaticamente para escala de cinza e entrega os 784 bytes prontos para o co-processador. A comunicação com o IP-Core VGA seguiu o mesmo padrão de projeto do co-processador, usando três PIOs independentes na ponte Lightweight HPS-FPGA: um para os dados do pixel empacotados em 32 bits, um para os sinais de controle e um para o sinal de retorno *done*.

Em ambos os modos de operação, a escala de exibição foi fixada em 8x, ampliando a imagem de 28×28 para 224×224 pixels na tela. Esse fator único simplifica o código e garante que a mesma resolução visual seja usada tanto na exibição de arquivos PNG quanto no canvas de desenho. O mapeamento matemático garante que o canvas exibido na tela e a matriz 28×28 enviada ao co-processador estejam sempre em sincronia, sem distorções.

A leitura do mouse foi feita via /dev/input/mouse0 em modo não-bloqueante, evitando que o loop de desenho travasse enquanto aguardava movimentos. O cursor foi implementado como uma cruz vermelha com clipping nos limites da área de desenho, impedindo que suas pontas deixassem rastros fora do canvas. Para eliminar o *flicker* causado pelo redesenho completo da tela a cada movimento, o modo de desenho utiliza atualização seletiva: apenas os pixels afetados pelo cursor e pelo pincel são redesenhados, enquanto o restante da tela permanece intacto. 

Para garantir que o buffer do desenho nunca fosse sobrescrito pelo carregamento de um arquivo PNG, a inferência do modo desenho e a inferência por arquivo foram separadas em funções distintas. No modo de desenho, um filtro de suavização (blur) é aplicado à imagem antes da inferência, aproximando o traço binário do mouse ao padrão de tons de cinza do dataset MNIST e melhorando a taxa de acerto.


### 3.2 Fluxo de Dados e Controle

O fluxo de dados do sistema varia conforme o modo de operação escolhido pelo usuário, mas em todos os casos o destino final é o mesmo: a imagem 28×28 pixels chega ao co-processador ELM, que executa a inferência e devolve o dígito previsto.

No modo de inferência por arquivo, o usuário informa o caminho de uma imagem PNG pelo menu. A aplicação C carrega o arquivo usando a biblioteca *stb_image.h*, que já entrega os 784 bytes em escala de cinza prontos para uso. Esses bytes são enviados ao co-processador via driver Assembly, enquanto a imagem ampliada em 8x é renderizada simultaneamente no monitor pelo driver VGA.

No modo de desenho, o fluxo começa com o usuário traçando o dígito na tela com o mouse. Cada movimento capturado via /dev/input/mouse0 atualiza o canvas de 224×224 pixels exibido no monitor e, ao mesmo tempo, atualiza a matriz interna 28×28 através do mapeamento matemático inverso. Quando o usuário confirma o desenho, um filtro de suavização é aplicado à matriz para aproximar o traço ao padrão do MNIST, e então os dados são enviados ao co-processador para inferência.

Do ponto de vista do controle, a sequência de comandos entre as camadas segue sempre a mesma lógica independente do modo. A aplicação C inicia o fluxo chamando as funções do driver Assembly, que escrevem os dados diretamente nos registradores mapeados em memória via MMIO na ponte Lightweight HPS-FPGA. Em seguida, a aplicação aciona o sinal de *start* do co-processador e entra em *polling*, aguardando o sinal de *done* que confirma o fim da inferência. Para evitar uma condição de corrida causada pela diferença de velocidade entre o processador ARM e o clock da FPGA, uma pequena espera é inserida entre o envio do *start* e o início do *polling*. Quando o *done* é detectado, a aplicação lê o resultado e o exibe no terminal.

</details>


<details>
<summary><h2> 4. Manual do Sistema</h2></summary>

O co-processador ELM utilizado neste projeto foi desenvolvido e disponibilizado pelo monitor, e sua documentação completa pode ser consultada aqui. O driver Linux em Assembly, responsável pela comunicação entre o HPS e o co-processador via MMIO, foi desenvolvido no Marco 2 e está documentado em seu respectivo repositório.

### 4.1 Aplicação 

A aplicação foi desenvolvida em linguagem C e representa a camada de software que conecta o usuário ao sistema de classificação. Ela oferece uma interface via menu interativo no terminal com 13 opções, e o hardware (co-processador e controlador VGA) é inicializado automaticamente na abertura do programa.

O modo de inferência por arquivo, acionado pela opção 1, executa o pipeline completo de forma automática: carrega a imagem PNG usando a biblioteca *stb_image.h*, exibe a imagem ampliada em 8x no monitor via driver VGA e envia os dados ao co-processador junto com os pesos, bias e beta. Após o envio do sinal de *start*, a aplicação aguarda o retorno via *polling* e exibe o dígito predito no terminal.

O modo de desenho, acionado pela opção 7, abre um canvas interativo no monitor onde o usuário pode desenhar o dígito com o mouse. O botão esquerdo pinta pixels com um pincel 2×2 na matriz interna 28×28, o botão direito limpa o canvas, e qualquer tecla encerra o modo. Ao sair, um filtro de suavização (blur) é aplicado à imagem para aproximar o traço binário do mouse ao padrão de tons de cinza do MNIST, e a inferência é executada automaticamente.

O modo benchmark, acionado pela opção 8, processa um dataset inteiro de imagens organizadas por classe (pastas de 0 a 9) e computa métricas de desempenho como acurácia global e por dígito, latência média, desvio padrão e throughput. Os resultados são exibidos no terminal e salvos em dois arquivos: um log tabular em CSV com o resultado de cada imagem e um sumário estatístico em TXT. As demais opções permitem enviar componentes individuais ao co-processador, alterar os caminhos dos arquivos de imagem, pesos, bias, beta e da pasta raiz do benchmark, além de ler o registrador de resultado bruto.

### 4.2 Driver VGA

O driver VGA foi implementado em C (*vga_driver.c*) e é responsável por toda a comunicação entre a aplicação e o controlador VGA implementado na FPGA. A escolha pela linguagem C em vez de Assembly se deu pela complexidade das operações envolvidas, como loops de renderização, leitura de dispositivos de entrada e cálculos de mapeamento de coordenadas.

A comunicação com o hardware é feita via MMIO, onde a função *vga_iniciar*() abre o /dev/mem e mapeia a região dos registradores do controlador VGA no espaço de memória virtual do processo usando mmap. A partir daí, três ponteiros dão acesso direto aos registradores: um para os dados do pixel, um para os sinais de controle e um para o status de retorno.

Cada pixel é enviado ao controlador como uma palavra de 32 bits que empacota as coordenadas X e Y junto com os componentes de cor no formato RGB 3-3-2. O layout da palavra é:

IMG

Por isso as cores têm resolução limitada: R e G vão de 0 a 7, enquanto B vai de 0 a 3. Após a escrita no registrador de dados, o driver aciona o sinal de write e aguarda o done do controlador via *polling* antes de prosseguir, garantindo o handshake correto entre o processador e a FPGA.

O módulo expõe seis funções para a aplicação. As funções *vga_iniciar*() e *vga_fechar()* gerenciam o ciclo de vida do mapeamento de memória. A função *vga_reset()* reinicia a máquina de estados do controlador enviando um pulso no registrador de sinais. A função *vga_limpar_tela()* preenche todos os pixels da tela com uma cor sólida. A função *vga_desenhar_imagem_mnist()* renderiza um buffer 28×28 ampliado em 8x (224×224 pixels) no centro da tela, convertendo cada tom de cinza para o formato RGB reduzido do IP-Core. Por fim, a função *vga_modo_desenho()* ativa o canvas interativo, onde a leitura do mouse em modo não-bloqueante e a atualização seletiva de pixels permitem que o usuário desenhe em tempo real sem flicker na tela.

</details>

<details>
<summary><h2> 5. Manual do Usuário</h2></summary>

Tudo o que é necessário para configurar, compilar e utilizar o sistema na placa DE1-SoC, desde os requisitos de hardware e software até o funcionamento de cada modo de operação.

### 5.1 Requisitos de Hardware e Software

Para executar o sistema, são necessários os seguintes componentes de hardware: placa DE1-SoC com o projeto Quartus gravado na FPGA, monitor com entrada VGA, mouse USB conectado à placa e cabo serial ou SSH para acesso ao terminal Linux.

Do lado do software, o sistema operacional Linux deve estar rodando no HPS da placa, com o compilador GCC com suporte à arquitetura ARM instalado e acesso root para mapeamento de memória via /dev/mem.

### 5.2 Compilação e Execução

Com os arquivos do projeto transferidos para a placa, basta executar os seguintes comandos no terminal:
make build
make run

O comando make build compila os três módulos do projeto (main.c, funcoes.s e vga_driver.c) e gera o executável. O comando make run executa o programa com permissões de superusuário, necessárias para o acesso ao /dev/mem. Para limpar os arquivos compilados, basta usar make clean.

### 5.3 Como Usar Cada Modo

Ao iniciar, o programa inicializa automaticamente o hardware e exibe o menu com 13 opções. Os três modos principais de operação são:

Para classificar uma imagem PNG, selecione a opção 1. O sistema carrega a imagem do caminho configurado, exibe no monitor via VGA e executa a inferência completa, retornando o dígito predito no terminal. O caminho da imagem pode ser alterado pela opção 9.

Para desenhar um dígito com o mouse, selecione a opção 7. O canvas interativo abre no monitor e o cursor aparece como uma cruz vermelha. Arraste com o botão esquerdo para pintar, clique com o botão direito para limpar e pressione qualquer tecla para encerrar. Ao sair, o sistema aplica um filtro de suavização e executa a inferência automaticamente.

Para executar o benchmark, selecione a opção 8. O sistema processa todas as imagens PNG organizadas em subpastas numeradas de 0 a 9 dentro do diretório configurado e exibe as métricas de desempenho no terminal. Os resultados também são salvos em benchmark_log.csv e sumario.txt. O caminho raiz do benchmark pode ser alterado pela opção 13.

</details>


<details>
<summary><h2> 6. Testes e Validação</h2></summary>

Para garantir a confiabilidade do sistema, uma série de testes foi realizada ao longo do desenvolvimento, cobrindo tanto cenários de falha quanto a acurácia do classificador.

O primeiro teste realizado foi tentar executar uma inferência sem enviar os pesos ao co-processador. O objetivo era verificar se o sistema produzia um resultado incorreto silenciosamente ou se havia alguma proteção. Confirmamos que, no modo automático, o pipeline carrega cada parâmetro em sequência e aborta se qualquer etapa falhar, impedindo que a inferência rode com dados incompletos na BRAM.

Em seguida, testamos o carregamento de uma imagem com dimensões diferentes de 28×28. Queríamos garantir que o sistema não tentasse enviar dados com tamanho incorreto ao co-processador, o que poderia corromper a BRAM. A validação na função de leitura rejeita a imagem e informa as dimensões recebidas.
Também testamos fornecer um caminho de arquivo inexistente para verificar se o programa travava ou se tratava o erro de forma adequada. O sistema detecta a falha na abertura do arquivo e exibe uma mensagem de erro sem prosseguir.

No modo de desenho, verificamos se o cursor conseguia ultrapassar os limites do canvas, o que poderia causar escrita em posições inválidas da memória. O clipping implementado nas quatro bordas impede que isso aconteça. Testamos também o botão direito para confirmar que ele realmente limpava tanto o buffer interno quanto o canvas no monitor, garantindo que o próximo desenho partisse de um estado limpo.

Para validar a acurácia do classificador, utilizamos o modo benchmark com um dataset de imagens organizadas por classe. O objetivo era medir não apenas a taxa de acerto global, mas também identificar quais dígitos o modelo tinha mais dificuldade em classificar. As métricas calculadas incluem acurácia global e por dígito, latência média, desvio padrão e throughput. Os resultados detalhados são apresentados na seção seguinte.

</details>

<details>
<summary><h2> 7. Resultados</h2></summary>

O benchmark foi executado sobre o dataset completo de teste do MNIST, totalizando 10.000 imagens processadas pelo co-processador ELM. A acurácia global alcançada foi de 82,46%, com um throughput médio de 55,42 imagens por segundo. A latência média de inferência ficou em 16.740,77 µs por imagem, com um desvio padrão de apenas 80,66 µs, o que indica um tempo de execução bastante estável entre as inferências.

A tabela a seguir detalha a acurácia obtida para cada dígito:

IMG

O dígito com melhor desempenho foi o 1, com 97,44% de acurácia, o que é esperado por se tratar de um dígito com formato simples e pouca variação entre amostras. O pior desempenho ficou com o dígito 5, que alcançou 64,13%, possivelmente devido à semelhança visual com os dígitos 3 e 8 em diversas escritas. O dígito 8 também apresentou acurácia mais baixa (72,38%), reforçando a hipótese de confusão entre dígitos com curvas semelhantes.

O baixo desvio padrão da latência confirma que o tempo de inferência é determinado predominantemente pelo clock da FPGA e pela lógica do co-processador, com influência mínima do software ou do barramento de comunicação.

</details>

<details>
<summary><h2> 8. Uso de IA no Projeto</h2></summary>

Durante o desenvolvimento do projeto, ferramentas de inteligência artificial generativa foram utilizadas como apoio em pontos específicos do processo.

A função de suavização (blur) aplicada no modo de desenho foi desenvolvida com auxílio de IA. A necessidade surgiu quando os primeiros testes mostraram que o traço binário do mouse, composto apenas por pixels com valor 0 ou 255, não se aproximava do padrão do dataset MNIST, onde os dígitos apresentam bordas suaves em tons de cinza. A IA ajudou a formular o filtro de média 3×3 que resolve esse problema.

Além disso, a IA foi utilizada como ferramenta de consulta ao longo do desenvolvimento, auxiliando na resolução de dúvidas sobre mapeamento de memória via mmap, manipulação de dispositivos de entrada no Linux, empacotamento de dados em registradores e lógica de renderização no VGA.

</details>

<details>
<summary><h2> 9. Conclusão</h2></summary>

O projeto atingiu seu objetivo de construir um sistema embarcado completo para classificação de dígitos numéricos, integrando hardware dedicado, driver de comunicação e aplicação de usuário em uma única plataforma SoC. Ao longo dos três marcos, o sistema evoluiu de um co-processador isolado em simulação até uma aplicação 
funcional com três modos de operação, saída visual via VGA e métricas de desempenho automatizadas.

O benchmark realizado com 10.000 imagens do dataset MNIST resultou em uma acurácia global de 82,46%, com destaque para o dígito 1 (97,44%) e desempenho mais baixo no dígito 5 (64,13%). A latência média de 16.740 µs por inferência com desvio padrão de apenas 80 µs demonstra a estabilidade proporcionada pela execução em hardware dedicado na FPGA.

O modo de desenho interativo validou a integração entre mouse, driver VGA e co-processador em tempo real, enquanto o filtro de blur mostrou que um pós-processamento simples é capaz de aproximar entradas do mundo real ao padrão esperado pelo modelo. O modo benchmark, por sua vez, permitiu avaliar o desempenho do classificador de forma objetiva e reprodutível.

O principal aprendizado do projeto foi compreender na prática como as diferentes camadas de um sistema computacional se conectam, desde o hardware descrito em Verilog até a aplicação em C rodando sobre Linux, passando pela comunicação via MMIO e pelo controle de periféricos como VGA e mouse.

</details>

<details>
<summary><h2> 10. Referências</h2></summary>

LINKS

</details>