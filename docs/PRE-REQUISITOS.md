# Pré-requisitos

## Sumário

- [Passo 0 — só Windows: instalar WSL2](#passo-0--só-windows-instalar-wsl2)
- [Passo 1 — abrir o terminal certo](#passo-1--abrir-o-terminal-certo)
- [Passo 2 — instalar tudo de uma vez](#passo-2--instalar-tudo-de-uma-vez)
- [Lista de pré-requisitos](#lista-de-pré-requisitos)
- [Passo 3 — conferir](#passo-3--conferir)
- [GPU no WSL](#gpu-no-wsl)
- [Ubuntu antigo](#ubuntu-antigo)

Outros docs: [índice](README.md) · [COMPILAR.md](COMPILAR.md) · [WSL.md](WSL.md)

---

VibeSim = programa **Linux**. Não roda direto no Windows.

- Tem Windows 11? Usa **WSL2** (Linux dentro do Windows). Passo 0 abaixo.
- Tem Ubuntu? Pula o passo 0.

Testado em: Windows 11 + WSL2 (WSLg) + **Ubuntu 26.04**. Outros: ver [Ubuntu antigo](#ubuntu-antigo).

Depois de instalar tudo: [COMPILAR.md](COMPILAR.md).
Por que este fork existe: [WSL.md](WSL.md) (em inglês).

---

## Passo 0 — só Windows: instalar WSL2

Abre **PowerShell como administrador**:

```powershell
wsl --list --online     # mostra distros disponíveis
wsl --install Ubuntu    # instala Ubuntu (se pedir nome exato, usa o da lista acima)
```

Reinicia o PC. Abre "Ubuntu" no menu Iniciar. Cria usuário e senha.

Confere:

```powershell
wsl --version           # tem que aparecer linha "WSLg"
```

> **Pra humano:** WSL2 = um Linux de verdade rodando dentro do Windows. WSLg = pedaço que deixa
> janelas Linux aparecerem na tela do Windows. Sem WSLg, VibeSim compila mas não abre janela.

Também: **atualiza o driver da placa de vídeo no Windows** (NVIDIA / AMD / Intel). Sem isso, a GPU
não aparece no WSL e o VibeSim fica lento (ver [GPU](#gpu-no-wsl)).

---

## Passo 1 — abrir o terminal certo

Daqui pra frente, **tudo** roda no **terminal Ubuntu** (o preto que abriu no passo 0).
Não no PowerShell. Não no CMD.

Por quê: git e make do Windows enxergam o Linux como "pasta de rede". Dá erro
`detected dubious ownership` e arquivos ficam fora de sincronia.

Trabalha na pasta Linux (`~`), **não** em `/mnt/c/...`:

```sh
cd ~          # home do Linux. Aqui é rápido e as permissões funcionam.
```

> `/mnt/c/` = disco C: do Windows visto de dentro do Linux. Compilar lá = lento e
> permissão quebrada. Evita.

---

## Passo 2 — instalar tudo de uma vez

```sh
sudo apt update
sudo apt install -y build-essential pkg-config libsdl3-dev libgl1-mesa-dev g++-15 git zenity curl unzip
```

Pronto. Se funcionou, vai pro [Passo 3](#passo-3--conferir). Se quer entender cada peça, lê abaixo.

---

## Lista de pré-requisitos

| # | Peça | Pacote apt | Versão | Pra que serve | Obrigatório? |
|---|---|---|---|---|---|
| 1 | Compilador GCC | `g++-15` | **15 ou maior** | Entende módulos C++20 e `import std`. GCC velho não compila. | Sim |
| 2 | GNU Make | `build-essential` (traz `make`) | **4.3 ou maior** | Roda o `Makefile`. Make velho não entende as regras dele. | Sim |
| 3 | pkg-config | `pkg-config` | qualquer | Makefile pergunta a ele onde o SDL3 está. | Sim |
| 4 | SDL3 | `libsdl3-dev` | 3.x | Abre janela, lê mouse e teclado. | Sim |
| 5 | OpenGL | `libgl1-mesa-dev` | 3.3+ | Desenha na tela (`-lGL`). | Sim |
| 6 | git | `git` | qualquer | Baixar o código. | Sim |
| 7 | zenity | `zenity` | qualquer | Janela de **Abrir / Salvar arquivo**. Sem ele, Save As e Open não mostram nada. | Sim, pra **usar** (compila sem) |
| 8 | curl + unzip | `curl`, `unzip` | qualquer | Só o `make deps` (baixa ImGui e fontes). | Não — já vêm no repo |

### 1. GCC 15

- Faz: transforma C++ em programa.
- Por que 15: código usa **módulos C++20** + `import std`. GCC 14 ou menor falha.
- Instalar: `sudo apt install -y g++-15`
- Conferir: `g++-15 --version` → tem que mostrar `15.x.x`.

> **Pra humano:** no Ubuntu 26.04, `g++` já é o 15. Em outros, `g++` pode ser mais velho.
> Aí compila com `make CXX=g++-15` (ver [COMPILAR.md](COMPILAR.md)).

### 2. GNU Make

- Faz: lê o `Makefile` e roda os comandos na ordem certa.
- Por que 4.3+: Makefile usa regra que gera 2 arquivos de uma vez (`&:`). Make velho não entende.
- Instalar: `sudo apt install -y build-essential` (traz `make`, `gcc`, `g++`, `libc-dev`).
- Conferir: `make --version` → `GNU Make 4.3` ou maior.

### 3. pkg-config

- Faz: responde "onde estão os headers e libs do SDL3?".
- Instalar: `sudo apt install -y pkg-config`
- Conferir: `pkg-config --version`

### 4. SDL3

- Faz: janela, mouse, teclado, contexto OpenGL.
- Instalar: `sudo apt install -y libsdl3-dev`
- Conferir: `pkg-config --modversion sdl3` → `3.x.x`.
- Erro `Package sdl3 was not found` = faltou esse. Instala e tenta de novo.

> **Pra humano:** pacote `-dev` = arquivos pra **compilar** contra a lib. Só `libsdl3` (sem `-dev`)
> não basta.

### 5. OpenGL (Mesa)

- Faz: desenha o canvas na GPU.
- Instalar: `sudo apt install -y libgl1-mesa-dev`
- Conferir: `ls /usr/include/GL/gl.h` → arquivo existe.
- Erro `cannot find -lGL` = faltou esse.

### 6. git

- Faz: baixa o código.
- Instalar: `sudo apt install -y git`
- Conferir: `git --version`

### 7. zenity

- Faz: desenha a janela de escolher arquivo (Abrir, Salvar, Salvar como, Exportar PNG).
- Por que: VibeSim pede essa janela ao SDL3. No Linux, o SDL3 usa `xdg-desktop-portal` **ou** `zenity`.
  WSL2 não vem com nenhum dos dois.
- Sem ele: compila e abre normal, mas **File → Save As, Open, Export PNG não mostram janela nenhuma**,
  e nem avisam erro. Parece que o botão não faz nada.
- Instalar: `sudo apt install -y zenity`
- Conferir: `zenity --version`
- Depois de instalar, reabre o `vibesim`. Não precisa recompilar.

> **Pra humano:** compilar não precisa dele, só usar. Por isso o erro aparece tarde e confunde.
> Ctrl+S num projeto que já tem nome salva direto, sem janela. A janela só aparece no
> primeiro save ou no Save As.

### 8. curl + unzip (opcional)

- Só o `make deps` usa. ImGui e fontes **já estão** em `third_party/`. Pode ignorar.
- Instalar mesmo assim: `sudo apt install -y curl unzip`

---

## Passo 3 — conferir

Cola tudo. Cada linha tem que responder sem erro:

```sh
g++-15 --version | head -1     # esperado: ... 15.x.x
make --version | head -1       # esperado: GNU Make 4.3 ou maior
pkg-config --modversion sdl3   # esperado: 3.x.x
ls /usr/include/GL/gl.h        # esperado: o caminho aparece
git --version
zenity --version               # esperado: um número (ex.: 4.2.1)
```

Falhou alguma? Volta na peça dela, na lista acima.

Só Windows/WSL — conferir janela:

```sh
echo $DISPLAY                  # esperado: :0
```

Vazio = WSLg não está ativo. Roda `wsl --update` no PowerShell e reinicia com `wsl --shutdown`.

---

## GPU no WSL

Sem ajuste, Linux usa OpenGL por **CPU** (llvmpipe). Resultado: janela trava, CPU a 650%.
Manda usar a GPU do Windows:

```sh
export GALLIUM_DRIVER=d3d12                          # vale só neste terminal
echo 'export GALLIUM_DRIVER=d3d12' >> ~/.bashrc      # vale pra sempre
```

Medido com `./vibesim --demo`: CPU cai de ~650% pra ~38%.

Duas GPUs e a errada foi escolhida? `export MESA_D3D12_DEFAULT_ADAPTER_NAME=NVIDIA` (ou `AMD`).

Detalhes e bugs conhecidos: [WSL.md](WSL.md).

---

## Ubuntu antigo

Só **Ubuntu 26.04** foi testado. Em versão mais velha, `g++-15` e `libsdl3-dev` podem nem existir no apt.

Testa se existem:

```sh
apt-cache policy g++-15 libsdl3-dev
```

Se `Candidate: (none)` → o apt dessa versão não tem. Opções:

1. Atualizar o Ubuntu (recomendado).
2. Instalar GCC 15 / SDL3 por outro meio (PPA, compilar do código-fonte). **Não testado aqui.**
