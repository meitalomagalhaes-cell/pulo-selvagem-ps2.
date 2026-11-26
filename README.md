# Pulo Selvagem - versão PS2 (C)

Jogo de plataforma 3D (Chispa, Dog e Gat), 30 fases, feito em C com PS2SDK + gsKit.

## AVISO HONESTO
- A lógica do jogo, o desenho 3D e o gerador de fases foram **compilados e testados no PC** (as 30 fases geram, sem NaN, a física funciona, os túneis funcionam, ~3500 triângulos por quadro).
- O código específico do PS2 (`src/be_ps2.c`, `src/main_ps2.c`) **não foi compilado com o ps2dev nem rodado num PS2 de verdade** (não tenho o toolchain aqui). Só checei a sintaxe com cabeçalhos falsos. Pode precisar de pequenos ajustes de nomes da gsKit/libpad.
- Sem áudio e sem salvamento em Memory Card (o progresso fica na RAM).

## Controles
- Analógico esquerdo / direcional: mover
- X: pular (no menu: confirmar) | Quadrado: giro de ataque
- Círculo ou L2 (segurar): agachar (túneis baixos)
- Analógico direito ou L1/R1: girar a câmera
- Start: pausa

## Compilar
1. Instale o Docker e rode na pasta do projeto:
   `docker run --rm -v "$PWD":/src -w /src ps2dev/ps2dev make`
   Isso gera `PULO.ELF`.
2. Teste primeiro no emulador PCSX2 (File > Run ELF).
3. Para gerar imagem de disco: `./make_iso.sh` (precisa de mkisofs, genisoimage ou xorriso) -> `pulo_selvagem.iso`.

## Rodar no PS2 real
Um PS2 comum não executa discos caseiros. Opções:
- PS2 com **FreeMcBoot** (cartão de memória): copie `PULO.ELF` para um pendrive USB e abra pelo uLaunchELF.
- **OPL** (Open PS2 Loader): coloque a `.iso` no USB/rede/HD.
- Console com **modchip** / disc swap: grave a `.iso` num DVD-R (cuidado: muitos PS2 só leem DVD-R de boa qualidade em baixa velocidade).

## Se der erro ao compilar
Os pontos mais prováveis: tamanho dos pools em `gsKit_init_global_custom` (be_ps2.c), nomes dos módulos `rom0:SIO2MAN`/`PADMAN` (main_ps2.c) e as bibliotecas no `Makefile`. Me mande a mensagem de erro que eu corrijo.

## Teste no PC (opcional)
`gcc -O1 -Isrc src/game.c src/gfx.c src/font.c src/scene.c src/be_host.c src/test_host.c -lm -o test_host && ./test_host`
