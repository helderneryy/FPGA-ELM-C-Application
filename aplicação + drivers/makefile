build:
	@gcc -marm -std=c99 -D_DEFAULT_SOURCE -c main.c -o main.o
	@gcc -marm -c funcoes.s -o funcoes.o
	@gcc -marm -std=c99 -D_DEFAULT_SOURCE -c vga_driver.c -o vga_driver.o
	@gcc -marm main.o funcoes.o vga_driver.o -o exe -lm

run:
	sudo ./exe

test:
	bash teste_batch.sh

clean:
	@rm -f main.o funcoes.o vga_driver.o exe

help:
	@echo ""
	@echo "Comandos disponíveis:"
	@echo "make build - Compila o projeto (Coprocessador + VGA + PNG)"
	@echo "make run   - Executa o programa (com sudo)"
	@echo "make test  - Roda o teste batch nas 100 imagens (10 de cada)"
	@echo "make clean - Remove arquivos compilados"
	@echo "make help  - Mostra esta mensagem"
	@echo ""