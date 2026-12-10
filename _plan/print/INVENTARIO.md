# Inventário: Logisim (referência) × VibeSim (atual)

Base: 4 prints em [docs/print/](.) do Logisim em PT-BR, comparadas com capturas do VibeSim feitas por
`--screenshot` (ramo `ux-visual-improvements`, 2026-12-10).

## Sumário

- [Limites deste inventário](#limites-deste-inventário)
- [1. Layout geral](#1-layout-geral)
- [2. Barras de ferramentas](#2-barras-de-ferramentas)
- [3. Biblioteca de componentes](#3-biblioteca-de-componentes)
- [4. Lacunas de componente](#4-lacunas-de-componente)
- [5. Lacunas de interface](#5-lacunas-de-interface)
- [6. Como o VibeSim desenha ícones hoje](#6-como-o-vibesim-desenha-ícones-hoje)
- [7. Decisões que são do usuário](#7-decisões-que-são-do-usuário)
- [8. Como capturar o VibeSim para comparar](#8-como-capturar-o-vibesim-para-comparar)

## Limites deste inventário

- As prints mostram **só**: barra de menu (nomes), barra de ferramentas, árvore da biblioteca, painel
  de atributos (vazio), canvas pontilhado, zoom `100%`. **Não mostram** o conteúdo dos menus nem os
  atributos de cada componente. Nada disso foi inventado aqui: o que é palpite está marcado `(palpite)`.
- Os ícones foram descritos a olho, em 16×16 px. Servem de **inspiração de forma e de cor**, não de molde.

## 1. Layout geral

| Área | Logisim (prints) | VibeSim (atual) |
|---|---|---|
| Título da janela | `Logisim: main de Sem título` (circuito + projeto) | título já é definido em `app.cppm:601` |
| Menu | Arquivo · Editar · Projeto · Simular · Janela · Ajuda | File · Edit · Simulate · View. **Faltam** Projeto, Janela, Ajuda |
| Barra de ferramentas | só ícones, 3 linhas (ver seção 2) | só **texto** nos botões (`Select`, `Wire`, `Poke`, `Run`, `Tick`...) |
| Painel esquerdo | árvore: projeto → circuitos → pastas de componentes, tudo com ícone | lista plana por categoria, ícone = **abreviação em texto** (`IN`, `&`, `>=1`) |
| Abaixo da árvore | tabela de atributos do item selecionado (vazia nas prints) | painel `Properties` fica **à direita** |
| Canvas | fundo claro, grade de pontos | fundo escuro (e tema claro), grade de pontos |
| Zoom | caixa `100%` com setas, canto inferior esquerdo | só texto `51%` no canto do canvas, sem controle |
| Painéis extras | não aparecem | `Circuits`, `Timing`, barra de status (já existem) |

## 2. Barras de ferramentas

Linha 1, da esquerda para a direita:

| Ícone (descrição) | Função |
|---|---|
| mão, destacada | Ferramenta Testar (Poke) |
| seta | Ferramenta Selecionar |
| letra **A** serifada | Ferramenta Texto |
| quadrado verde | atalho: Pino de entrada |
| círculo verde | atalho: Pino de saída |
| triângulo com bolha | atalho: NOT |
| D | atalho: AND |
| D curvo | atalho: OR |

Linha 2: lupa/chave (`Ver ferramentas`), ícone de hierarquia (`Ver simulações`) e dois botões de alternar
entre **Layout** e **Aparência** do circuito (`Editar layout do circuito`, `Editar forma do circuito`).
Confirmado pelas prints de `_plan/print2/`: tooltip `Editar forma do subcircuito visto` e menu `Projeto`.
Qual dos dois primeiros botões é qual ainda é palpite.

Linha 3: `+` verde (adicionar circuito), seta para cima, seta para baixo (reordenar), `✕` vermelho (remover).
Os três últimos aparecem cinza (desativados).

## 3. Biblioteca de componentes

Pastas da árvore e cores: pasta amarela, nome em PT-BR. Coluna **VibeSim** usa o nome em inglês do app.

Legenda: **tem** = existe · **falta** = não existe · **difere** = existe de outro jeito.

### Conexão (Wiring)

| Item Logisim | Ícone (descrição) | VibeSim | Status |
|---|---|---|---|
| Distribuidor | "F" com ramos | Splitter | tem |
| Pino | quadrado verde | Input Pin / Output Pin | difere (aqui são dois itens) |
| Ponta de prova | círculo com seta | Probe | tem |
| Túnel | etiqueta/seta de lado | Tunnel | tem |
| Resistor para ajuste | zigue-zague | Pull Resistor | tem |
| Clock | onda quadrada em caixa | Clock | tem |
| Constante | `1` verde | Constant | tem |
| Fonte | seta para cima com haste | Power | tem |
| Terra | símbolo de terra | Ground | tem |
| Transistor | símbolo de transistor | — | **falta** |
| Porta de Transmissão | símbolo de chave | — | **falta** |
| Extensor de bits | alto-falante de lado | Bit Extender | tem |

### Portas (Gates)

| Item Logisim | Ícone | VibeSim | Status |
|---|---|---|---|
| Porta NOT | triângulo + bolha | NOT | tem |
| Buffer | triângulo | Buffer | tem |
| Porta AND / OR / NAND / NOR / XOR / XNOR | formas clássicas de porta | AND / OR / NAND / NOR / XOR / XNOR | tem |
| Paridade ímpar | caixa com `2k+1` | — | **falta** |
| Paridade par | caixa com `2k` | — | **falta** |
| Buffer controlado | triângulo com entrada lateral | Controlled Buffer | tem |
| Inversor controlado | triângulo + bolha + entrada | Controlled Inverter | tem |

### Plexers

| Item Logisim | VibeSim | Status |
|---|---|---|
| Multiplexador, Demultiplexador, Decodificador, Codificador de prioridade, Selector de bit | Multiplexer, Demultiplexer, Decoder, Priority Encoder, Bit Selector | tem (5 de 5) |

### Aritmética

| Item Logisim | Ícone | VibeSim | Status |
|---|---|---|---|
| Somador, Subtrator, Multiplicador, Divisor | `+` `−` `×` `÷` em caixa | Adder, Subtractor, Multiplier, Divider | tem |
| Negador | `-x` em caixa | Negator | tem |
| Comparador | `≷` em caixa | Comparator | tem |
| Deslocador | seta `→` em caixa | Shifter | tem |
| Contador de bits | grade `#` | Bit Counter | tem |
| Indexador de bits | `?` em caixa | — | **falta** |

### Memória

| Item Logisim | VibeSim | Status |
|---|---|---|
| Flip-Flop D, T, JK, SR | D, T, JK, SR Flip-Flop | tem |
| Registrador, Contador, Registrador de deslocamento | Register, Counter, Shift Register | tem |
| Gerador de valor aleatório | — | **falta** |
| RAM, ROM | RAM, ROM | tem |

### Entrada/Saída

| Item Logisim | Ícone | VibeSim | Status |
|---|---|---|---|
| Botão | caixa azul 3D | Button | tem |
| Joystick | joystick | — | **falta** |
| Teclado | teclado cinza | — | **falta** |
| LED | círculo **vermelho** cheio | LED | tem |
| Display de 7-segmentos | `8` vermelho em caixa | 7-Segment Display | tem |
| Display hexadecimal | dígito em caixa | Hex Digit Display | tem |
| Matriz de LED | grade verde | LED Matrix | tem |
| TTY | tela verde com `abc` | — | **falta** |

### Base (ferramentas, não componentes)

| Item Logisim | VibeSim | Status |
|---|---|---|
| Ferramenta Testar | Poke | tem |
| Ferramenta Selecionar | Select | tem |
| Editar ferramenta | Select (mesmo uso) | difere |
| Ferramenta Conectar | Wire | tem |
| Ferramenta Texto | componente Text (categoria Misc) | difere |
| Ferramenta Menu | menu de contexto (botão direito) | difere |
| Rótulo | componente Text (categoria Misc) | difere |

**Contagem:** 9 itens de componente **faltam** (ver seção 4). O restante existe.

## 4. Lacunas de componente

Trabalho de **motor de simulação**, não de aparência. Cada um precisa de tipo novo em `CompType`,
linha em `kTypes` (`registry.cppm`), layout de portas, avaliação no motor e formato `.vsim`.

| Componente | Peso estimado | Observação |
|---|---|---|
| Paridade ímpar / par | baixo | lógica combinacional, parecida com XOR |
| Indexador de bits (Bit Finder) | baixo | combinacional |
| Gerador de valor aleatório | médio | estado interno e semente |
| Transistor / Porta de Transmissão | alto | modelo analógico/tri-state; interage com resolução de barramento |
| Joystick | médio | entrada interativa na canvas |
| Teclado / TTY | alto | buffer de caracteres, janela própria |

## 5. Lacunas de interface

| # | Lacuna | Onde está hoje |
|---|---|---|
| U1 | Ícones **gráficos** na paleta (hoje é texto abreviado) | `palette_window`, `ui.cppm:762` |
| U2 | Botões da barra de ferramentas com **ícone** (hoje só texto) | `toolbar`, `ui.cppm:1307` |
| U3 | Ícone de pasta e hierarquia na paleta (hoje setas de árvore) | `palette_window` |
| U4 | Atalhos de pino/NOT/AND/OR na barra | sem equivalente |
| U5 | Botões `+` `↑` `↓` `✕` para circuitos, com ícone | `circuits_window` (só `+ Add` e `Set as main`) |
| U6 | Controle de zoom clicável (`100%` com setas) | só leitura no canto do canvas |
| U7 | Menus Projeto, Janela, Ajuda | só File, Edit, Simulate, View |
| U8 | Alternância Layout/Aparência do circuito | não existe; aparência do subcircuito é fixa |
| U9 | Tooltips e nomes dos itens em PT-BR | app inteiro em inglês |

## 6. Como o VibeSim desenha ícones hoje

- **Paleta:** texto de `TypeInfo.icon` (`registry.cppm`, campo "short glyph text") dentro de uma caixa
  arredondada de 34 px, em fonte mono (`ui.cppm:793-806`). Não há imagem.
- **Toolbar:** `tool_button(label, ...)` só com texto (`ui.cppm:1217`).
- **Canvas:** as formas dos componentes (portas, caixas) são geradas por SDF no renderizador
  (`render/canvas.cppm`, `render/scene.cppm`). Dão a forma real de AND/OR/XOR etc.
- **Sem assets de imagem:** só fontes embutidas (`#embed` de Inter e JetBrains Mono, `ui.cppm:18-24`).
  Qualquer ícone novo ou é desenhado em código (`ImDrawList`), ou é um ativo novo embutido.

## 7. Decisões que são do usuário

O planejador deve levar estas a `_plan/_duvidas/`:

1. **Estilo do ícone.** Opções: (a) desenhar ícones **próprios**, inspirados nas formas clássicas;
   (b) usar o canvas SDF para renderizar a mesma forma da paleta. **Não copiar** imagens do Logisim:
   o Logisim é GPL e este repositório não tem licença declarada no tree que vimos.
2. **Os 9 componentes que faltam** (seção 4): entram agora, depois, ou nunca? Mexem no motor.
3. **Idioma.** Traduzir a interface para PT-BR (U9), manter inglês, ou ter os dois?
4. **Menus Projeto, Janela e Ajuda** (U7): quais itens, e o que cada um faz? As prints não mostram o conteúdo.
5. **Aparência do subcircuito** (U8): entra no escopo?

## 8. Como capturar o VibeSim para comparar

```bash
cd ~/github/vibesim
make -j$(nproc) CXX=g++-15
export GALLIUM_DRIVER=d3d12
./vibesim --gallery --screenshot /tmp/gallery.png --frames 8 --size 1500x900 --hidden
./vibesim --demo    --screenshot /tmp/demo.png    --frames 8 --size 1500x900 --hidden
```

- Salve capturas **fora do repositório** (`/tmp`), exceto as de referência em `docs/print/`.
- `--gallery` mostra um de cada componente: serve para conferir todos os ícones de uma vez.
- Para zoom específico e para simular cliques, ver `--zoom`, `--center` e `--script` no README. Como
  forçar o tema claro numa captura **não foi verificado**: o planejador deve descobrir em `app.cppm`.
