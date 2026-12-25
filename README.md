# TEMPLO-64

Sistema operacional próprio, de 64 bits, que dá boot direto na máquina: sem Windows ou Linux por baixo e sem rede.
Segue o espírito do TempleOS (tudo em ring 0, memória única, um BASIC como terminal) com a cara do Commodore 64.

## Rodar

- **VirtualBox:** abra a máquina `TEMPLO-64` e clique em Iniciar. Se ela não existir, rode `criar-vm-virtualbox.ps1`.
- **QEMU:** `& "C:\Program Files\qemu\qemu-system-x86_64.exe" -drive file=templo64.img,format=raw -audiodev dsound,id=a -device sb16,audiodev=a`

A VM usa `templo64.vmdk`, que aponta para `templo64.img`. Mantenha os dois juntos na mesma pasta.
O mouse fica preso na VM ao clicar nela; Ctrl da direita solta.

## Usar

`F1` menu, `F2` ajuda, `F3` editor, `F4` paint, `F5` calculadora, `F6` voo, `F7` foguete, `F8` lista o disco, `ESC` sai.

| Comando | O que faz |
|---|---|
| `COBRA` `BLOCOS` `INVASORES` `PONG` `TIJOLOS` `LABIRINTO` | jogos |
| `VOO` `FOGUETE` | simuladores |
| `CALC` `PAINT` `EDITOR` `PIANO` | programas |
| `DIR` `APAGAR NOME` `HORA` `TECLADO US` / `TECLADO BR` | sistema |
| `ORACULO` `HINO` | palavras e música ao acaso, homenagem ao TempleOS |
| `REINICIAR` `DESLIGAR` | |

Exemplos em BASIC: `RUN"ESPIRAL"`, `RUN"CORES"`, `RUN"MUSICA"`, `RUN"ADIVINHA"`, `RUN"LABIRINTO10"`.

## Mudar e recompilar

Desligue a VM e rode `compilar.ps1` (usa o GCC do MSYS2 em `C:\msys64\ucrt64`). Os arquivos salvos dentro do OS são mantidos.

| Arquivo | Conteúdo |
|---|---|
| `src/boot.s` | boot pela BIOS, vídeo, entrada em 64 bits |
| `src/entry.s`, `src/kernel.c` | interrupções, relógio, teclado, mouse, som |
| `src/gfx.c`, `src/console.c` | vídeo, fonte, tela de texto |
| `src/disk.c` | disco e arquivos |
| `src/basic.c`, `src/shell.c` | BASIC, menu, comandos |
| `src/games.c`, `src/tools.c`, `src/sims.c` | jogos, programas, simuladores |
| `teste/piloto.c` | piloto automático que testa os simuladores no PC |

Para criar um programa novo: escreva `void app_nome(const char *arg)`, declare em `os.h` e adicione na lista `apps[]` de `shell.c`.

## Limites

- Precisa de BIOS (ou modo CSM/Legacy). Não dá boot em UEFI puro.
- Roda um programa por vez.
- Até 64 arquivos de 64 KB cada.
- Só grava em disco IDE com a assinatura do TEMPLO-64. Em outros casos, os arquivos ficam só na memória.
