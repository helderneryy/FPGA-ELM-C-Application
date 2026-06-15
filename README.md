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


<details>
<summary><h2> 1. Sobre o Projeto</h2></summary>

Este projeto foi desenvolvido como parte do Problema 2026.1 da disciplina Sistemas Digitais (TEC499) da Universidade Estadual de Feira de Santana (UEFS). O objetivo central é construir um classificador de imagens de dígitos numéricos embarcado em um SoC heterogêneo (ARM + FPGA), conectando na prática os conceitos de arquitetura de computadores, aceleração por hardware e interface sistema operacional/hardware.

O projeto é construído de forma progressiva ao longo de três marcos, onde cada um expande o anterior: o primeiro estabelece o núcleo de inferência em hardware, o segundo integra esse núcleo ao sistema operacional Linux via driver em Assembly, e o terceiro entrega a aplicação final com interface completa para o usuário. Este repositório documenta o sistema completo, com foco especial no Marco 3.

O sistema recebe uma imagem 28×28 pixels em escala de cinza representando um dígito (0–9), processa a classificação através de uma rede neural ELM (Extreme Learning Machine) acelerada na FPGA, e retorna o dígito previsto.

 </details>

 
<details>
<summary><h2> 2. Declaração do Problema e Requisitos</h2></summary>

### 2.1 Contexto

O Marco 3 representa a etapa final do projeto, onde todo o trabalho desenvolvido nos marcos anteriores é integrado em uma aplicação completa e utilizável. O desafio aqui não é mais construir o hardware ou o driver, mas sim criar uma interface que conecte o usuário ao sistema de forma intuitiva e funcional.

A aplicação foi desenvolvida em linguagem C e oferece três modos de operação distintos. No primeiro, o usuário fornece o caminho de uma imagem PNG via linha de comando e o sistema retorna o dígito classificado. No segundo, o usuário desenha o próprio dígito diretamente na tela usando o mouse, e o sistema classifica o que foi desenhado em tempo real. No terceiro, a aplicação processa um dataset inteiro de imagens e computa métricas de desempenho como acurácia, latência média, desvio padrão e throughput.

Toda a parte visual, tanto a exibição das imagens quanto a interface de desenho, é gerenciada pelo IP-Core VGA, integrado ao projeto nessa etapa. Isso torna o sistema não apenas funcional, mas também capaz de apresentar os resultados de forma visual e interativa.

### 2.2 Requisitos Funcionais

A tabela a seguir lista todos os requisitos funcionais do sistema e seus respectivos status de implementação:

IMG

</details>


<details>
<summary><h2> 3. Arquitetura da Solução</h2></summary>

### 3.1 Visão Geral

O sistema é composto por três camadas que trabalham em conjunto para realizar a classificação de dígitos. A camada mais próxima do usuário é a aplicação em C, responsável por gerenciar os modos de operação, capturar entradas e exibir os resultados via VGA. Abaixo dela está o driver em Assembly ARM, que faz a ponte entre o software e o hardware, controlando o co-processador via MMIO. Na base do sistema está o co-processador ELM implementado na FPGA, onde a inferência da rede neural é de fato executada.

Essa divisão em camadas garante que cada parte do sistema tenha uma responsabilidade bem definida, tornando o projeto mais organizado, fácil de manter e de expandir. A figura abaixo ilustra essa organização:

IMG 

Ao longo do Marco 3, algumas decisões de projeto foram tomadas para que essa integração funcionasse de forma estável. O driver do IP-Core VGA foi implementado em C em vez de Assembly porque lida com lógica mais complexa, como loops de renderização, leitura de dispositivos de entrada e cálculos de mapeamento de coordenadas. Dessa forma, o Assembly ficou restrito à comunicação direta com o hardware via MMIO, que é onde ele se destaca.

Para leitura de imagens PNG, a escolha foi a biblioteca stb_image.h, um arquivo único que não exige instalação de pacotes externos na placa. Ela carrega a imagem, converte automaticamente para escala de cinza e entrega os 784 bytes prontos para o co-processador. A comunicação com o IP-Core VGA seguiu o mesmo padrão de projeto do co-processador, usando três PIOs independentes na ponte Lightweight HPS-FPGA: um para os dados do pixel empacotados em 32 bits, um para os sinais de controle e um para o sinal de retorno done.

No modo de inferência por arquivo, a escala de exibição foi fixada em 6x, ampliando a imagem de 28×28 para 168×168 pixels na tela. No modo de desenho, a escala foi aumentada para 8x, gerando uma área de 224×224 pixels, o que dá mais conforto ao usuário na hora de traçar os dígitos com o mouse. Em ambos os casos, o mapeamento matemático garante que o canvas exibido na tela e a matriz 28×28 enviada ao co-processador estejam sempre em sincronia, sem distorções.

A leitura do mouse foi feita via /dev/input/mouse0 em modo não-bloqueante, evitando que o loop de desenho travasse enquanto aguardava movimentos. O cursor foi implementado como uma cruz vermelha com clipping nos limites da área de desenho, impedindo que suas pontas deixassem rastros fora do canvas. Para garantir que o buffer do desenho nunca fosse sobrescrito pelo carregamento de um arquivo PNG, a inferência do modo desenho e a inferência por arquivo foram separadas em funções distintas. Por fim, uma pequena espera foi adicionada entre o envio do sinal de start e o início do polling, resolvendo uma condição de corrida causada pela diferença de velocidade entre o processador ARM e o clock da FPGA.


### 3.2 Fluxo de Dados e Controle

O fluxo de dados do sistema varia conforme o modo de operação escolhido pelo usuário, mas em todos os casos o destino final é o mesmo: a imagem 28×28 pixels chega ao co-processador ELM, que executa a inferência e devolve o dígito previsto.

No modo de inferência por arquivo, o usuário informa o caminho de uma imagem PNG pelo menu. A aplicação C carrega o arquivo usando a biblioteca stb_image.h, que já entrega os 784 bytes em escala de cinza prontos para uso. Esses bytes são enviados ao co-processador via driver Assembly, enquanto a imagem ampliada em 6x é renderizada simultaneamente no monitor pelo driver VGA.

No modo de desenho, o fluxo começa com o usuário traçando o dígito na tela com o mouse. Cada movimento capturado via /dev/input/mouse0 atualiza o canvas de 224×224 pixels exibido no monitor e, ao mesmo tempo, atualiza a matriz interna 28×28 através do mapeamento matemático inverso. Quando o usuário confirma o desenho, essa matriz é enviada ao co-processador para inferência.

Do ponto de vista do controle, a sequência de comandos entre as camadas segue sempre a mesma lógica independente do modo. A aplicação C inicia o fluxo chamando as funções do driver Assembly, que escrevem os dados diretamente nos registradores mapeados em memória via MMIO na ponte Lightweight HPS-FPGA. Em seguida, a aplicação aciona o sinal de start do co-processador e entra em polling, aguardando o sinal de done que confirma o fim da inferência. Para evitar uma condição de corrida causada pela diferença de velocidade entre o processador ARM e o clock da FPGA, uma pequena espera é inserida entre o envio do start e o início do polling. Quando o done é detectado, a aplicação lê o resultado e o exibe no terminal.

</details>


<details>
<summary><h2> 4. Manual do Sistema</h2></summary>

O co-processador ELM utilizado neste projeto foi desenvolvido e disponibilizado pelo monitor, e sua documentação completa pode ser consultada aqui. O driver Linux em Assembly, responsável pela comunicação entre o HPS e o co-processador via MMIO, foi desenvolvido no Marco 2 e está documentado em seu respectivo repositório.

### 4.1 Aplicação C

A aplicação foi desenvolvida em linguagem C e representa a camada de software que conecta o usuário ao sistema de classificação. Ela oferece uma interface via menu interativo no terminal com 15 opções, cobrindo desde a inicialização do hardware até os três modos de operação principais.

O modo de inferência por arquivo, acionado pela opção 1, executa o pipeline completo de forma automática: inicializa o hardware, carrega a imagem PNG usando a biblioteca stb_image.h, exibe a imagem no monitor via driver VGA e envia os dados ao co-processador junto com os pesos, bias e beta. Após o envio do sinal de start, a aplicação aguarda o retorno via polling e exibe o dígito predito no terminal.

O modo de desenho, acionado pela opção 15, abre um canvas interativo no monitor onde o usuário pode desenhar o dígito com o mouse. O botão esquerdo pinta pixels com um pincel 2×2 na matriz interna 28×28, o botão direito limpa o canvas, e qualquer tecla encerra o modo e envia o desenho ao co-processador para inferência. O cursor é exibido como uma cruz vermelha que permanece sempre dentro dos limites do canvas, graças ao clipping aplicado nos limites da área de desenho.
As opções de 2 a 14 oferecem controle granular sobre cada etapa do pipeline, permitindo inicializar, resetar e fechar o hardware individualmente, além de enviar cada componente do modelo separadamente e limpar a tela do monitor.

</details>