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

</details>