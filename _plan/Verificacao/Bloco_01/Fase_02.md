# Verificação · Bloco 01 · Fase 02

Veredito: APROVADO COM RESSALVAS
Contagem: OK 19 · FALHA 0 · NÃO VERIFICÁVEL 1 · NÃO PEDIDO 3

Verificado em 2026-12-10, WSL (Ubuntu), `g++-15`, `GALLIUM_DRIVER=d3d12`. Contexto isolado (não é a conversa de quem implementou). Os 6 critérios de aceite estão OK; as ressalvas são de processo e de escopo, descritas no fim.

## Critérios de aceite

| # | Item (critério ou afirmação) | Marca | Evidência |
|---|---|---|---|
| 1 | Build sem erro; `make test` sai com `0`, roda `test_icons`, sem `FAIL` | OK | `make -j8 CXX=g++-15; echo $?` → `0` (binário `vibesim` 21:24:00, mais novo que todas as fontes). Build completo do zero numa cópia das fontes atuais em `/tmp`: saída `0`, `grep -ci warning` → `0`, `grep -ci error` → `0`. `make test CXX=g++-15; echo $?` → `0`; `grep -c FAIL` → `0`; log: `./build/release/test_icons`, `ok   icons: coverage + grid bounds`, `ok   icons: unique per type`, `282 checks passed, 0 failed` (mais `97` e `128` dos outros dois). `build/release/test_icons` existe (2224064 bytes) |
| 2 | Laço de `0` a `CompType::Count`, tipos escolhidos por categoria; prova prática esvaziando `XNOR` | OK | `tests/test_icons.cpp:23` (laço), `:18` e `:20` (filtro por `kTypes[t].category`, sem lista de tipos). Prova feita numa **cópia** das fontes em `/tmp` (ver ressalva R1): `icons.cppm:163` trocado por `return {};` → `make test; echo $?` → `2`, com `FAIL tests/test_icons.cpp:26: !icon.empty() XNOR has no icon`, `FAIL icons: coverage + grid bounds`, `276 checks passed, 1 failed`. Mesma cópia sem a troca → `0`, `282 checks passed`. Repositório intocado: `sha256sum src/ui/icons.cppm` e `git diff \| sha256sum` iguais antes e depois (`7c11bb84…`, `0e9a109f…`) |
| 3 | `--icon-sheet` gera PNG 1500x900 com 50 células; 21 desenhos batem com a tabela; 29 `MISSING` | OK | `wrote /tmp/b1f2_sheet.png (1500x900)`, saída `0`; `file` → `PNG image data, 1500 x 900`. Aberto (inteiro e em recortes ampliados): 5 linhas × 10 células nomeadas; conferência linha a linha na tabela abaixo; `Multiplexer` a `Text` (29 células) mostram `MISSING` em vermelho |
| 4 | Paleta nos temas escuro e claro: forma à esquerda do nome, não texto; contraste nos dois temas | OK | `/tmp/b1f2_dark.png` e `/tmp/b1f2_light.png` gerados (1500x900, saída `0`). Abertos: os 11 de `Wiring` e `AND` a `XNOR` (7 visíveis de `Gates`) têm ícone; `AND` é a forma em D, `Input Pin` é o quadrado com ponto verde; nenhum `&` ou `IN`. Traço claro no escuro, escuro no claro; `1` verde de `Constant` legível nos dois |
| 5 | `--scale 2`: ícones maiores, na proporção do texto, sem encostar no nome | OK | `/tmp/b1f2_s2.png` gerado (1500x900, saída `0`). Aberto: `Input Pin` a `Tunnel` visíveis, ícones com cerca do dobro do tamanho de `b1f2_dark.png`, texto também dobrado; folga visível entre ícone (termina perto de x=84) e nome (começa perto de x=118) |
| 6 | Sem imagem nova; `src/sim`, `src/io`, `src/model` sem mudança | OK | `git status --short -uall \| grep -iE '\.(png\|svg\|ico\|bmp\|jpg\|jpeg)$'` → vazio. `git diff --stat -- src/sim src/io src/model` → vazio (também vazio para `src/render` e `docs`) |

### Critério 3, forma por forma (`/tmp/b1f2_sheet.png`)

| Tipo | Visto | Marca |
|---|---|---|
| Input Pin | quadrado de contorno, ponto verde cheio no centro | OK |
| Output Pin | círculo de contorno, ponto verde cheio no centro | OK |
| Constant | dígito `1` verde | OK |
| Clock | caixa de contorno com onda quadrada dentro | OK |
| Splitter | haste vertical com três ramos para a direita | OK |
| Tunnel | etiqueta de cinco lados, ponta à esquerda | OK |
| Probe | pílula com traço curto à esquerda | OK |
| Pull Resistor | zigue-zague de 4 dentes (`icons.cppm:121`) | OK |
| Power | haste com triângulo para cima no topo | OK |
| Ground | haste com três traços, cada um menor | OK |
| Bit Extender | trapézio que alarga para a direita | OK |
| AND | forma de D | OK |
| OR | costas curvas para dentro, ponta à direita | OK |
| NOT | triângulo à direita com bolha | OK |
| XOR | OR com arco solto à esquerda | OK |
| NAND | D com bolha | OK |
| NOR | OR com bolha | OK |
| XNOR | XOR com bolha | OK |
| Buffer | triângulo sem bolha | OK |
| Controlled Buffer | triângulo sem bolha, traço de controle por baixo | OK |
| Controlled Inverter | triângulo com bolha, traço de controle por baixo | OK |

## Afirmações do relatório

| # | Item (critério ou afirmação) | Marca | Evidência |
|---|---|---|---|
| 7 | `src/ui/icons.cppm` novo, módulo `vs.icons`, sem ImGui | OK | `src/ui/icons.cppm:4-8` (só `std`, `vs.value`, `vs.util`, `vs.types`); nenhum `#include` no arquivo; `test_icons` liga sem objetos de GUI (`Makefile:127`) |
| 8 | `IconRole`, `IconShape`, `IconPrim`, `kIconGrid`, `icon_of`, `icon_extent` | OK | `icons.cppm:13`, `:16`, `:24`, `:34`, `:143`, `:174` |
| 9 | 21 ícones (11 `Wiring`, 10 `Gates`) como tabelas `constexpr` | OK | `icons.cppm:113-136`; 21 `case` em `:146-166`; teste de cobertura passa |
| 10 | `draw_icon`, `icon_color`, `kPaletteIconPx` em `ui.cppm`; papel resolvido pelo tema | OK | `src/ui/ui.cppm:841`, `:844`, `:856`; `import vs.icons` em `:15` |
| 11 | `palette_window` desenha ícone ou mantém texto; `34`, `42`, `17` × `ws.ui_scale` | OK | `ui.cppm:939-952` (`34 * s` em `:944`, `17 * s` em `:941` e `:949`, `42 * s` em `:952`) |
| 12 | `icon_sheet_window` exportada: 10 por linha, 48 px × escala, tamanho da paleta, nome, `MISSING` em `g_col.err` | OK | `ui.cppm:1659-1697` (dentro do `export namespace` de `:1616`; `:1674`, `:1690`); captura do critério 3 |
| 13 | `app.cppm`: `Args::icon_sheet`, `--icon-sheet`, chamada após `draw_ui`, `--help` | OK | `src/app/app.cppm:167`, `:234`, `:641`, `:648`; `./vibesim --help` → `usage: vibesim [file.vsim] [--demo] [--light] [--run] [--scale S] [--icon-sheet]` |
| 14 | `Makefile`: `MOD_vs.icons`, `GUI_MODS`, dependência de `vs.ui`, regras e execução de `test_icons` | OK | `Makefile:46`, `:47`, `:51`, `:125-128`, `:132`, `:135` |
| 15 | `README.md`: `[--icon-sheet]` na linha de opções | OK | `README.md:39` |
| 16 | Teste falha por ícone vazio, extensão fora de `[0, 16]` ou listas iguais | OK | `tests/test_icons.cpp:26`, `:29`, `:40` |
| 17 | Documentação de código do que foi tocado | OK | comentário em `icons.cppm:1-3`, `:12`, `:15`, `:26-33`, `:51`, `:142`, `:171-173`; `ui.cppm:840`, `:843`, `:854-855`, `:1655-1658`; `app.cppm:167`; `Makefile:125`; `tests/test_icons.cpp:1-2`, `:16-17`. Observação: `enum class IconShape` (`icons.cppm:24`) não tem comentário próprio; os valores estão descritos no comentário de `IconPrim` logo abaixo |
| 18 | `TypeInfo.icon` continua existindo; `registry.cppm` não alterado | OK | `git diff --stat -- src/model` vazio; `ui.cppm:946` ainda usa `ti.icon` |
| 19 | Textos novos em inglês; nada copiado do Logisim, nenhum arquivo de imagem | OK | `MISSING`, `--help`, comentários em inglês; item 6 |
| 20 | `30.f` da paleta também multiplicado pela escala | NÃO PEDIDO | `ui.cppm:947`. Declarado no relatório; derivado do `34` e só afeta os 29 tipos ainda com texto. Sem efeito visível ruim nas capturas |
| 21 | Papéis `Red`, `Amber`, `Fill` resolvem para cor do tema | NÃO VERIFICÁVEL | Código existe (`ui.cppm:846-848`), mas nenhum dos 21 ícones usa esses papéis; não há como ver na execução. O próprio relatório aponta isso |
| 22 | `CHANGELOG.md` alterado na árvore de trabalho | NÃO PEDIDO | `git status --short` lista ` M CHANGELOG.md` (modificado às 21:25:20, depois do relatório, gravado às 21:24:45). Está em "Não mexer" e o relatório não o cita. Autor não identificado (ver R2) |
| 23 | `src/app/app.cppm`: comando de script `uiclick`; `README.md`: `uiclick`; `ui.cppm`: controle de zoom; `src/editor/editor.cppm`, `tests/test_editor.cpp`, `tests/ui/*.script` | NÃO PEDIDO | Aparecem no `git diff`, fora do pedido desta fase. Pertencem a outras fases ainda sem commit: `_plan/Retorno/Bloco_03/Fase_01.md` (zoom, `uiclick`, `tests/ui/`) e `_plan/Retorno/Bloco_02/Fase_01.md` (`editor.cppm`). `editor.cppm` e `test_editor.cpp` têm data 21:00:13, anterior aos arquivos desta fase (21:21 em diante), o que confirma a afirmação do relatório de que não foram tocados |

## Falhas e lacunas
- Nenhuma FALHA em critério de aceite.
- R1 (processo): o critério 2 pede que o verificador edite `src/ui/icons.cppm` no repositório e desfaça. A edição temporária no repositório foi bloqueada pelo controle de permissões da sessão. A prova foi feita numa cópia byte a byte de `Makefile`, `src/`, `tests/` e `examples/` em `/tmp/verif_b1f2_copy` (apagada ao final). O resultado é o mesmo que o critério pede (saída `2` com `XNOR has no icon`), e o repositório ficou comprovadamente igual.
- R2 (escopo): `CHANGELOG.md` está modificado e é "Não mexer" nesta fase. A mudança é posterior ao relatório e parece uma reformatação do arquivo (cabeçalho e entradas antigas removidos do topo), não um registro desta fase. Não há prova de quem alterou; convém o usuário conferir antes de seguir.
- Lacuna menor de teste: `test_unique` só compara tipos de `Wiring` e `Gates` entre si (`tests/test_icons.cpp:37`, `:39`). Atende ao pedido desta fase; ícones de outras categorias (Fase 03) só entram se a categoria for incluída em `kIconCategories`.
- Lacuna menor de teste (declarada no relatório): "coordenada fora de `[0, 16]`" é medido pela extensão desenhada (`icon_extent`); centro de arco e espessura do traço não entram, e a largura de texto é estimada.
- `icons.cppm` importa `vs.value` e `vs.util` sem usar nada deles (`:6-7`); inofensivo.

## Não verificado
- Papéis de cor `Red`, `Amber`, `Fill` na tela: nenhum ícone os usa (item 21).
- Folha de ícones com `--scale 2`: fora dos critérios; o relatório diz que não testou e não foi testada aqui.
- Itens de `Gates` abaixo de `XNOR` na paleta (`Buffer`, `Controlled Buffer`, `Controlled Inverter`) não aparecem nas capturas da paleta por causa da rolagem; o critério 4 pede só os visíveis. Os três foram conferidos na folha de ícones.
- Aviso de ambiente: a árvore de trabalho recebeu mudança de outra origem durante a verificação (`CHANGELOG.md`); as fontes desta fase não mudaram no período (hash do `git diff` igual no início e no fim).
