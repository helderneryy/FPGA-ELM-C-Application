Sobre o Projeto

Este projeto foi desenvolvido como parte do Problema 2026.1 da disciplina Sistemas Digitais (TEC499) da Universidade Estadual de Feira de Santana (UEFS). O objetivo central é construir um classificador de imagens de dígitos numéricos embarcado em um SoC heterogêneo (ARM + FPGA), conectando na prática os conceitos de arquitetura de computadores, aceleração por hardware e interface sistema operacional/hardware.

O projeto é construído de forma progressiva ao longo de três marcos, onde cada um expande o anterior: o primeiro estabelece o núcleo de inferência em hardware, o segundo integra esse núcleo ao sistema operacional Linux via driver em Assembly, e o terceiro entrega a aplicação final com interface completa para o usuário. Este repositório documenta o sistema completo, com foco especial no Marco 3.

O sistema recebe uma imagem 28×28 pixels em escala de cinza representando um dígito (0–9), processa a classificação através de uma rede neural ELM (Extreme Learning Machine) acelerada na FPGA, e retorna o dígito previsto.