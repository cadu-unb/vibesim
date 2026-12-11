# Verificação · Bloco 01 · Fase 03

Veredito: APROVADO
Contagem: OK 17 · FALHA 0 · NÃO VERIFICÁVEL 0 · NÃO PEDIDO 0

Verificado em 2026-12-10, WSL (Ubuntu), `g++-15`, `GALLIUM_DRIVER=d3d12`. Contexto isolado (não é a conversa de quem implementou). Os comandos rodaram por script dentro do WSL, com os códigos de saída reais. As quatro capturas foram geradas de novo por mim (arquivos de 21:49) e abertas, inteiras e em recortes ampliados.

## Critérios de aceite

| # | Item (critério ou afirmação) | Marca | Evidência |
|---|---|---|---|
| 1 | Build sem erro; `make test` sai `0`, sem `FAIL` | OK | Repositório: `make -j$(nproc) CXX=g++-15; echo $?` → `0` (`Nothing to be done for 'all'`; `vibesim` de 21:46:23, mais novo que `icons.cppm` 21:46:14, `ui.cppm` 21:34:22). Build do zero numa cópia das fontes em `/tmp`: saída `0`, `grep -ci warning` → `0`, `grep -ci error` → `0`. `make test CXX=g++-15; echo $?` → `0`; `grep -c FAIL` → `0`; `97`, `128` e `1418 checks passed, 0 failed` |
| 2 | Laço de `0` a `CompType::Count` sem filtro nem lista manual; prova prática esvaziando `ROM` | OK | `tests/test_icons.cpp:17` e `:29-30` (laços sem filtro); `kIconCategories` e `needs_icon` não existem mais (`grep` vazio). Prova feita numa **cópia** das fontes (ver observação O1): `kRom` trocado por `std::span<const IconPrim>{}` na tabela → `make test; echo $?` → `2`, `FAIL tests/test_icons.cpp:19: !icon.empty() ROM has no icon`, `1415 checks passed, 1 failed`, `make: *** [Makefile:135: test] Error 1`. Restaurado → `0`, `1418 checks passed`. Repositório intocado: `git diff \| sha256sum` = `06c9656f…` antes, durante e depois |
| 3 | Folha `--scale 1`: PNG 1500x900, 50 células nomeadas, nenhuma `MISSING`, 29 formas conforme a tabela, cores | OK | `wrote /tmp/b1f3_sheet.png (1500x900)`, saída `0`; `file` → `PNG image data, 1500 x 900`. Aberto: 5 linhas × 10 células com nome, nenhuma `MISSING`. Conferência forma por forma na tabela abaixo. `LED`, `7-Segment Display`, `Hex Digit Display` em vermelho; `LED Matrix` em verde |
| 4 | Galeria escura e clara 1500x2300: todo item da paleta com forma, sem texto abreviado em caixinha, visível nos dois temas | OK | `wrote /tmp/b1f3_dark.png (1500x2300)` e `wrote /tmp/b1f3_light.png (1500x2300)`, saída `0`; `file` → `1500 x 2300` nos dois. Abertos: os 50 itens de `Input Pin` a `Text` e o item `half adder` de `Subcircuits` têm ícone à esquerda do nome; nenhuma caixinha cinza com `MUX`/`CMP`/`REG`/`BTN`. Traço claro no tema escuro e escuro no claro; vermelhos e verdes legíveis nos dois |
| 5 | Folha `--scale 2`: ícones maiores, traço proporcional, texto dos ícones dentro das caixas | OK | `wrote /tmp/b1f3_sheet_s2.png (1500x900)`, saída `0`. Aberto: ícones com cerca do dobro do tamanho e traço mais grosso que em `b1f3_sheet.png`; `Pri`, `D`, `T`, `JK`, `SR`, `+1`, `RAM`, `ROM`, `F` centrados dentro das caixas (recortes das linhas 3 e 5). Ver observação O2 sobre o layout da folha |
| 6 | Nenhuma imagem nova; nada em `src/sim`, `src/io`, `src/model`, `src/app` | OK | `git status --short -uall` → `M .gitignore`, `M src/ui/icons.cppm`, `M src/ui/ui.cppm`, `M tests/test_icons.cpp`, `?? _plan/Retorno/Bloco_01/Fase_03.md`; filtro por extensão de imagem → vazio. `git diff --stat -- src/sim src/io src/model src/app src/render src/editor docs CHANGELOG.md` → vazio |

### Critério 3, forma por forma (`/tmp/b1f3_sheet.png`, recortes ampliados 2×)

| Tipo | Visto | Marca |
|---|---|---|
| Multiplexer | trapézio que estreita para a direita, dois traços à esquerda, um à direita | OK |
| Demultiplexer | trapézio que alarga para a direita, um traço à esquerda, dois à direita | OK |
| Decoder | trapézio que alarga para a direita, três traços à direita, nenhum à esquerda | OK |
| Priority Encoder | caixa com `Pri` | OK |
| Bit Selector | trapézio que estreita para a direita, traço vertical entrando por baixo | OK |
| Adder | caixa com `+` | OK |
| Subtractor | caixa com `−` | OK |
| Multiplier | caixa com `×` | OK |
| Divider | caixa com `÷` (traço e dois pontos) | OK |
| Negator | caixa com `−x` | OK |
| Comparator | caixa com `<` e `>` | OK |
| Shifter | caixa com seta para a direita | OK |
| Bit Counter | caixa com `#` | OK |
| D Flip-Flop | caixa com `D` | OK |
| T Flip-Flop | caixa com `T` | OK |
| JK Flip-Flop | caixa com `JK` | OK |
| SR Flip-Flop | caixa com `SR` | OK |
| Register | caixa com dois retângulos pequenos lado a lado | OK |
| Counter | caixa com `+1` | OK |
| Shift Register | caixa com `>>>` | OK |
| RAM | caixa (mais larga) com `RAM` | OK |
| ROM | caixa (mais larga) com `ROM` | OK |
| Button | quadrado de cantos redondos com quadrado menor dentro | OK |
| LED | círculo vermelho cheio | OK |
| 7-Segment Display | caixa com `8` de sete traços vermelhos | OK |
| Hex Digit Display | caixa com `F` vermelho | OK |
| LED Matrix | grade 3×3 de pontos verdes | OK |
| Subcircuit | caixa com dois traços curtos à esquerda e dois à direita | OK |
| Text | letra `A` grande | OK |

## Afirmações do relatório

| # | Item (critério ou afirmação) | Marca | Evidência |
|---|---|---|---|
| 7 | 29 ícones novos (`kMux` a `kText`) em primitivas na grade 16×16 | OK | `src/ui/icons.cppm:148-190`; teste de grade passa para os 50 tipos |
| 8 | Auxiliares `box()`, `wide_box()`, `chevron()` em `vs::detail` | OK | `icons.cppm:139`, `:140`, `:142` |
| 9 | Operadores desenhados com linhas, não com texto | OK | `icons.cppm:156-163`, `:172` (só `Line`, `Polyline`, `Circle`) |
| 10 | Tabela `kIcons[]` indexada por `CompType`, com `static_assert` de tamanho | OK | `icons.cppm:193-202`; `icon_of` em `:209-212`. Ordem conferida à mão contra o enum em `src/model/types.cppm:9-25`: igual, 50 entradas |
| 11 | `palette_window` sem o caminho de texto abreviado | OK | `git diff -- src/ui/ui.cppm`: ramo `else` com `AddRectFilled` + `ti.icon` removido; `grep "ti\.icon" src/ui/ui.cppm` → vazio; `ui.cppm:947` |
| 12 | `palette_item_label` nova, usada por tipos e por `Subcircuits` (ícone de `Subcircuit`) | OK | `ui.cppm:905-910`, `:947`, `:969`; `half adder` com ícone nas duas capturas da galeria |
| 13 | `draw_icon`: medida do texto por `g_font_bold->CalcTextSizeA` | OK | `ui.cppm:890-897` (diff); efeito visto na folha `--scale 2`: textos centrados nas caixas, inclusive o `1` de `Constant` |
| 14 | `tests/test_icons.cpp`: filtros removidos; grade `[0, 16]` e listas não idênticas mantidas | OK | `git diff -- tests/test_icons.cpp`; `tests/test_icons.cpp:19`, `:22`, `:31` |
| 15 | Documentação de código do que foi tocado | OK | `icons.cppm:138`, `:141`, `:147`, `:155`, `:192`, `:208`; `ui.cppm:892-893`, `:903-904`; `tests/test_icons.cpp:1-2`. Comentários em inglês, `//`, conforme o perfil |
| 16 | `TypeInfo.icon` continua existindo; canvas ainda o usa | OK | `ui.cppm:427`, `:432`, `:440` (`info(c.type).icon`); `git diff --stat -- src/model` vazio |
| 17 | Nenhum processo `vibesim` deixado rodando | OK | `pgrep -a vibesim` → vazio depois das quatro capturas |

## Falhas e lacunas
- Nenhuma FALHA.
- O1 (processo): o critério 2 pede a edição temporária em `src/ui/icons.cppm` no repositório. A regra do verificador é só leitura no projeto, então a prova foi feita numa cópia byte a byte de `Makefile`, `src/`, `tests/`, `examples/` e `third_party/` em `/tmp/verif_b1f3_copy` (apagada ao final). O resultado é o que o critério pede (saída `2`, `ROM has no icon`) e o `git diff` do repositório ficou comprovadamente igual.
- O2 (layout da folha, vindo da Fase 02): com `--scale 2` as células da folha não crescem com a escala. Além dos nomes sobrepostos que o relatório cita (`Controlled Inverter`, `7-Segment Display`, `Hex Digit Display`, e também `Controlled Buffer` cortado na borda), o ícone pequeno de uma célula encosta no ícone grande da célula seguinte (ex.: o `RAM` pequeno colado na caixa de `ROM`; o `Probe` pequeno colado em `Pull Resistor`). O relatório só menciona os nomes. Não fere o critério 5 (texto dos ícones dentro das caixas), mas a folha em escala 2 fica ruim de ler.
- A ordem de `kIcons` não é travada pelo compilador (declarado no relatório). Hoje está certa; uma troca futura só apareceria na conferência visual.
- Papéis de cor `Amber` e `Fill` continuam sem uso por nenhum ícone (herdado da Fase 02); `Red` agora é usado e foi visto na tela.
- `Status: pendente` em `_plan/Implementacao/Bloco_01/Fase_03.md` não foi atualizado (não é papel do verificador).

## Não verificado
- Nada relevante. Itens de `Subcircuits` foram vistos com um único circuito (`half adder`), o que a galeria oferece.
