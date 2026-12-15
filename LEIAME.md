# ThePunisher-MD-X360

*[English](README.md) | Português*

O The Punisher (Capcom, 1994) do Mega Drive rodando **nativo** no Xbox 360 desbloqueado: 60 fps, 1280x720, dois jogadores, o Nick Fury sozinho, save state e menu de pausa.

Não é um emulador rodando o jogo instrução por instrução. Eu parti do [Streets-Of-Rage-Recomp](https://github.com/OriginalSwayze/Streets-Of-Rage-Recomp), do OriginalSwayze, que traduz o código 68000 do próprio jogo do Mega Drive para C, e portei para o Xbox 360 com este jogo. A tradução é feita no seu PC a partir da **sua** ROM e compilada dentro do `.xex`. Os chips de som e de vídeo continuam emulados em volta.

> **Aqui não tem jogo nenhum.** Nem ROM, nem o código traduzido, nem `.xex` pronto, nem o SDK da Microsoft. Você precisa da sua ROM e das ferramentas abaixo para compilar. Não me peça ROM.

---

## Capturas (Xbox 360 de verdade)

| | |
|---|---|
| ![Título](screenshots/01-title.jpg) | ![Escolha do personagem](screenshots/02-fighter-select.jpg) |
| ![Fase 1, Nick Fury](screenshots/03-bar-fight.jpg) | ![Fase 1, Nick Fury](screenshots/04-bar-fight-blam.jpg) |
| ![Menu de pausa](screenshots/05-pause-menu.jpg) | ![Save state](screenshots/06-save-state.jpg) |

## O que funciona

- 60 fps, um quadro do jogo por atualização da TV
- 1280x720, a imagem 4:3 original no meio da tela
- Dois jogadores: o segundo controle entra com Start (por enquanto testado no build de PC)
- O Nick Fury sozinho com um controle só: é só escolher no Options do próprio jogo ("P1-NICK FURY"). O cartucho esquece quando desliga; o port lembra
- Save state (9 slots) com a imagem do momento, conferido ao carregar e com cópia de segurança do anterior
- Menu de pausa: save state, avanço rápido, opções de imagem e som
- Qualquer botão em qualquer lugar: em Controls, escolha a ação, aperte A e depois o botão que quiser para ela (qualquer botão, gatilho ou clique de analógico, então controle arcade também serve). Sem apertar nada por 5 segundos, fica o antigo
- Som num núcleo próprio

Joguei num console de verdade a primeira fase inteira e o começo da segunda, a 60 fps, com save state.

## O que você precisa

### No console
- Um Xbox 360 desbloqueado (RGH/JTAG) com Aurora, FreeStyle Dash ou XeXMenu

### No PC (Windows 10/11)
1. **WSL** com Ubuntu. O build do Xbox roda lá.
2. **[OXDK](https://github.com/MrMilenko/OXDK)** no WSL, com o LLVM dele compilado com os patches do Xenon de `OXDK/xbox360/llvm`, mais o de `port/tools/patches/llvm-lld-thunk-r0.patch`.
3. Os arquivos do **SDK do Xbox 360 (XDK)** onde o OXDK procura (`~/xdk360/XDK`).
4. **Visual Studio 2022 Build Tools** com C++ e o clang dele, para o build de PC da base.
5. **Node.js**, para o tradutor da base.
6. **Git**.

### A ROM
**The Punisher (USA)**, SHA-1 `4ef2675e728903925a7b865daa75ed66bbe24829`.

O código é traduzido por endereço, então outro dump ou outra região não funciona.

## Como compilar

**1. Baixe este projeto e a base**, numa pasta sem espaços no caminho:

```bash
git clone https://github.com/EduDicaseGameplay/ThePunisher-MD-X360.git
cd ThePunisher-MD-X360
git clone --recursive https://github.com/OriginalSwayze/Streets-Of-Rage-Recomp.git referencias/Streets-Of-Rage-Recomp
git -C referencias/Streets-Of-Rage-Recomp checkout 006ff0f
```

Eu fiz o port nesse commit da base.

**2. Coloque sua ROM na base.** Ponha a ROM em `rom\` e, dentro de `referencias\Streets-Of-Rage-Recomp`:

```
node tools\new-game.mjs "C:\caminho\para\ThePunisher-MD-X360\rom\sua_rom.md" --name punisher
```

**3. Traduza o jogo e compile para PC.** Isso joga o jogo sem janela para achar o código, traduz e confere o resultado. Demora um pouco:

```
port\tools\pckit.bat
```

**4. Compile a base para PC com o runtime do port**, uma vez. O build do Xbox usa a configuração, as tabelas e as fontes que ele gera:

```
port\tools\pcbuild.bat
```

**5. Compile o `.xex`** no WSL:

```bash
bash port/tools/build.sh
```

O `make` não aceita espaços no caminho. Se o projeto estiver em `C:\Users\...\Desktop\Minha pasta`, crie um link antes: `ln -s "/mnt/c/.../ThePunisher-MD-X360" ~/punisher` e rode `bash ~/punisher/port/tools/build.sh`.

O resultado é `port/build/xex/default.xex`.

## No console

Crie uma pasta (por exemplo `Hdd1:\Games\ThePunisher`) com:

```
default.xex
punisher.bin   sua ROM (.bin, .md, .gen ou .smd), aqui ou numa pasta rom\ ao lado
```

Controles: direcional ou analógico esquerdo para andar, X ataca, A pula, X+A juntos para o golpe especial, B é o C do Mega Drive, Start pausa o jogo. **Back** abre o menu do port (LB/RB trocam de aba). Back + Start segurados por 3 segundos saem do jogo.

Se algo der errado, o `punisher_log.txt` ao lado do `.xex` mostra onde parou.

## Créditos

- [Streets-Of-Rage-Recomp](https://github.com/OriginalSwayze/Streets-Of-Rage-Recomp), do OriginalSwayze (MIT): o tradutor e o runtime que este port modifica
- [OXDK](https://github.com/MrMilenko/OXDK), do MrMilenko (domínio público): as ferramentas de compilação
- Musashi, z80 do superzazu e ymfm do Aaron Giles, pela base

Veja `THIRD_PARTY.txt` e `LICENSE`. O Punisher e o Nick Fury são da Marvel; o jogo é da Capcom.
