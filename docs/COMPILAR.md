# Como compilar

## Sumário

- [Receita rápida](#receita-rápida)
- [Alvos do make](#alvos-do-make)
- [Rodar](#rodar)
- [Tempo e recompilação](#tempo-e-recompilação)
- [Deu erro?](#deu-erro)

Outros docs: [índice](README.md) · [PRE-REQUISITOS.md](PRE-REQUISITOS.md) · [WSL.md](WSL.md)

---

Antes: [instalar pré-requisitos](PRE-REQUISITOS.md). Tudo no **terminal Ubuntu**, na pasta do projeto.

> **Pra humano:** compilar = transformar código-fonte (`.cpp`, `.cppm`) em programa que roda (`vibesim`).
> `make` lê o `Makefile` e faz isso sozinho.

---

## Receita rápida

```sh
git clone https://github.com/cadu-unb/vibesim.git ~/vibesim
cd ~/vibesim
git checkout wsl2-fixes                # branch com correções pro WSL2

make -j$(nproc) CXX=g++-15             # compila → gera ./vibesim
export GALLIUM_DRIVER=d3d12            # só WSL: usa GPU do Windows
./vibesim --demo                       # abre o demo
```

Janela abriu? Acabou.

Passo a passo:

| Comando | O que faz |
|---|---|
| `git clone ...` | Baixa o código pra `~/vibesim`. |
| `git checkout wsl2-fixes` | Troca pra branch com as correções. Sem ela, GCC 15.2 pode dar erro interno. |
| `make -j$(nproc)` | Compila. `-j$(nproc)` = usa todos os núcleos da CPU. Mais rápido. |
| `CXX=g++-15` | Força GCC 15. Em Ubuntu 26.04 é opcional (`g++` já é 15). |
| `./vibesim --demo` | Roda. `./` = "programa aqui nesta pasta". |

Ver branch atual: `git branch` (a com `*` é a ativa).
Branch desatualizada? `git pull --ff-only`.

---

## Alvos do make

| Comando | Faz | Gera |
|---|---|---|
| `make` | Compila versão normal (otimizada). | `./vibesim` |
| `make debug` | Compila sem otimização, com símbolos. Pra depurar. | `./vibesim-debug` |
| `make asan` | Compila **e roda testes** com detector de bug de memória. Lento. | testes em `build/asan/` |
| `make test` | Roda testes sem janela (engine + editor). | — |
| `make bench` | Benchmark: 100k portas lógicas. | — |
| `make deps` | Baixa ImGui e fontes. **Já vêm no repo** — não precisa. | `third_party/` |
| `make clean` | Apaga tudo que foi compilado. | — |

Cada modo tem sua pasta em `build/` (`build/release`, `build/debug`, `build/asan`). Não se misturam.

---

## Rodar

```sh
./vibesim                       # projeto vazio
./vibesim examples/adder4.vsim  # somador de 4 bits
./vibesim --demo                # demo pronto
./vibesim --gallery             # um de cada componente
```

Atalhos e uso do editor: [README principal](../README.md#editing).

---

## Tempo e recompilação

- Primeira compilação: demora. Compila tudo, inclusive `std` e ImGui.
- Depois: `make` só refaz o que mudou.
- Mudou de compilador, ou aconteceu erro estranho depois de atualizar pacotes?
  Limpa e refaz:

```sh
make clean
make -j$(nproc) CXX=g++-15
```

---

## Deu erro?

| Erro (trecho) | Causa | Conserto |
|---|---|---|
| `Package sdl3 was not found` | Falta SDL3. | `sudo apt install -y libsdl3-dev` |
| `cannot find -lGL` | Falta OpenGL. | `sudo apt install -y libgl1-mesa-dev` |
| `internal compiler error: in nonnull_arg_p` | Bug do GCC 15.2 com código antigo. | Usa branch `wsl2-fixes`: `git checkout wsl2-fixes` |
| `bits/std.cc: No such file` | GCC velho (sem `import std`) ou falta `libstdc++-15-dev`. | `sudo apt install -y g++-15` e compila com `CXX=g++-15` |
| `g++-15: command not found` | GCC 15 não instalado. | `sudo apt install -y g++-15` |
| `make: command not found` | Falta make. | `sudo apt install -y build-essential` |
| `detected dubious ownership` | Git rodando no PowerShell sobre pasta do WSL. | Roda git no terminal Ubuntu. |
| Janela abre mas trava, CPU alta | OpenGL por software. | `export GALLIUM_DRIVER=d3d12` |
| Janela não abre / `echo $DISPLAY` vazio | WSLg desligado. | PowerShell: `wsl --update` e `wsl --shutdown`; abre Ubuntu de novo. |
| Save As / Open / Export PNG não abrem janela, sem erro | Falta `zenity` (e portal). SDL3 não tem como desenhar o diálogo. | `sudo apt install -y zenity` e abre o `vibesim` de novo |
| Janela maior que a tela | Tela pequena e código sem correção. | Usa branch `wsl2-fixes`. |
| Erro esquisito depois de trocar GCC | Cache de módulos velho. | `make clean` e compila de novo. |

Ainda não resolveu? Cola a **primeira** mensagem de erro (a de cima, não a última). As de baixo
costumam ser consequência da primeira.
