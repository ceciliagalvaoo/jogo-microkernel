# Microkernel – Jogo *Adivinha o Número*

## Introdução

Este projeto tem como objetivo a construção de um **microkernel simples**, a partir da implementação de um **bootloader em Assembly** e de um **kernel escrito em C**, capaz de interagir com o usuário em **modo protegido 32-bit**.

O desafio proposto foi **ir além de um “Hello World”**: o sistema deveria exibir caracteres na tela, responder a entradas de teclado via interrupções de hardware, e finalmente implementar um **jogo interativo** que roda inteiramente no kernel, sem dependências externas.

Para facilitar a execução, o kernel foi projetado para rodar dentro de uma máquina virtual por meio do **QEMU**, sem a necessidade de hardware físico dedicado.

## Objetivos Atendidos

De acordo com o enunciado da atevidade, o jogo garante:

1. **Bootloader em Assembly** → inicializa o sistema e carrega o kernel em memória.
2. **Kernel em C** → implementa o loop principal (`kernel_main`), com exibição em tela e interação com teclado.
3. **Exibir caracteres na tela** → implementado via escrita direta na memória VGA (0xB8000).
4. **Interação com interrupções** → teclado tratado via **IRQ1**, configurando IDT e PIC.
5. **Jogo interativo** → “Adivinha o Número”, com modos de dificuldade, vidas e histórico de palpites.

## Estrutura do Projeto

```
microkernel/
├── build/                # Arquivos gerados na compilação
│   ├── boot.bin          # Bootloader montado
│   ├── entry32.o         # Entrada em modo protegido (objeto)
│   ├── isr.o             # Rotina de interrupção (objeto)
│   ├── kernel.o          # Kernel compilado em C
│   ├── kernel.elf        # Kernel linkado em ELF
│   ├── kernel.bin        # Kernel convertido em binário puro
│   └── os-image.bin      # Imagem final (bootloader + kernel)
│
├── src/                  # Código-fonte
│   ├── boot.asm          # Bootloader (Assembly, modo real → protegido)
│   ├── entry32.asm       # Ponto de entrada no modo 32-bit, chama kernel_main()
│   ├── isr.asm           # ISR de teclado (IRQ1 → keyboard_isr)
│   ├── kernel.c          # Kernel em C (VGA, teclado e jogo)
│   └── linker.ld         # Script de linkagem
│
├── Makefile              # Automação de build/run
└── README.md             # Documentação
```

## Como Rodar o Projeto

### 1. Pré-requisitos

No WSL ou Linux, instale:

```bash
sudo apt update
sudo apt install build-essential nasm gcc-multilib qemu-system-x86 make
```

### 2. Compilar

Dentro da pasta do projeto:

```bash
make
```

Isso monta o bootloader, compila o kernel em C, linka com o código em Assembly e gera a imagem final `os-image.bin`.

### 3. Executar

```bash
make run
```

Abrirá uma janela do **QEMU** inicializando o microkernel.

---

## Explicação do Código

### Bootloader (`boot.asm`)

* Executado em modo real (16-bit).
* Configura registradores básicos e a GDT.
* Troca para **modo protegido 32-bit**.
* Carrega o kernel em memória (endereço `0x10000`) e pula para `entry32.asm`.

### Entrada em 32-bit (`entry32.asm`)

* Define o rótulo `_start`.
* Chama a função `kernel_main` (escrita em C).
* Mantém um loop de halt quando o kernel termina.

### Kernel em C (`kernel.c`)

Responsável pelas funcionalidades principais:

* **VGA driver mínimo**: funções `vga_putc`, `vga_print`, `vga_clear`, e `vga_scroll` escrevem direto na memória de vídeo (`0xB8000`).
* **IDT/PIC**: inicialização da tabela de interrupções e remapeamento do PIC para capturar o teclado.
* **Teclado**: interrupções IRQ1 capturadas por `keyboard_isr`, com buffer circular para armazenar teclas.
* **RNG (Random Number Generator)**: gerado a partir do registrador `rdtsc`, com um LCG (Linear Congruential Generator).
* **Leitura de números**: `read_int()` coleta dígitos digitados e converte em inteiro.
* **Jogo “Adivinha o Número”**: principal aplicação, implementada em `adivinha_numero()`.

## Lógica do Jogo – *Adivinha o Número*

O jogo segue as seguintes regras:

1. **Seleção de modo** no menu:

   * `[1] Fácil`: número de 1 a 100, com 10 vidas.
   * `[2] Difícil`: número de 1 a 1000, com 15 vidas.

2. **Sorteio do número**:

   * O kernel usa `rdtsc()` como semente e gera um número aleatório no intervalo escolhido.

3. **Loop de jogo**:

   * O jogador digita um palpite.
   * O kernel responde:

     * *“Maior!”* se o número secreto for maior.
     * *“Menor!”* se o número secreto for menor.
     * *“Acertou!”* em caso de vitória.

4. **Feedback adicional**:

   * Mostra **histórico de palpites**.
   * Mostra **vidas restantes**.

5. **Fim de jogo**:

   * Vitória → exibe número correto e tentativas.
   * Derrota → exibe “Game Over” e revela o número.
   * ESC → retorna ao menu.

## Demonstração 

[**➡️ Link para o vídeo explicativo**](https://drive.google.com/file/d/1bhaoZx_JnPxpETc58w0LoCdYBe1n7B1H/view?usp=sharing)

<p align="center">
  <img src="demonstracao-modo-facil.png" width="500"/>
  <br>
  <em>Figura 1 - Execução do jogo no QEMU (Modo Fácil - Vitória)</em>
</p>

<p align="center">
  <img src="demonstracao-modo-dificil.png" width="500"/>
  <br>
  <em>Figura 2 - Execução do jogo no QEMU (Modo Difícil - Game Over)</em>
</p>

## Conclusão

Este projeto demonstrou como criar, do zero, um **microkernel minimalista** com:

* Bootloader em Assembly.
* Kernel em C, rodando em modo protegido.
* Manipulação de hardware via interrupções.
* Saída em tela por escrita direta em VGA.
* Um jogo interativo que mostra, de forma prática, como sistemas operacionais podem gerenciar I/O e lógica de aplicação mesmo em baixo nível.

A experiência reforçou conceitos fundamentais de arquitetura de computadores, sistemas operacionais e programação em baixo nível, mostrando como **Assembly e C se complementam** na construção de sistemas de propósito geral.


