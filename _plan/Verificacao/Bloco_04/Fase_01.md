# Verificação · Bloco 04 · Fase 01

Veredito: APROVADO COM RESSALVAS
Contagem: OK 24 · FALHA 0 · NÃO VERIFICÁVEL 0 · NÃO PEDIDO 1

Verificado em 2026-12-23, no WSL (Ubuntu), raiz do repositório, `GALLIUM_DRIVER=d3d12`. Capturas próprias em `/tmp/b4f1v_*.png` (nomes diferentes dos do implementador), todas com exit `0`, `PNG image data, 1500 x 900`, e abertas. Build limpo feito numa cópia da árvore em `/tmp/b4f1_verif_src` (sem `build/`, apagada ao final). Nenhum processo `vibesim` ficou aberto.

| # | Item (critério ou afirmação) | Marca | Evidência |
|---|---|---|---|
| C1a | `make -j$(nproc) CXX=g++-15` termina sem erro | OK | No repositório: `Nothing to be done for 'all'` (`vibesim` 23:22:10 mais novo que os fontes, 23:21:39). Build limpo da cópia: `build_exit=0`, `grep -ciE "warning\|error"` no log → `0`, `vibesim` ligado |
| C1b | `make test CXX=g++-15; echo $?` imprime `0`, sem `FAIL`, com `test_icons` | OK | No repositório e na cópia limpa: `test_exit=0`; `grep -c FAIL` → `0`; `146`, `128` e `1525 checks passed, 0 failed`; `ok icons: coverage + grid bounds`, `ok icons: unique per type` |
| C2a | Tabela-verdade completa, 3 entradas de 1 bit, 8 combinações, os dois tipos | OK | `tests/test_engine.cpp:101-115`: laço `v = 0..7`, ímpar espera `ones == 1 \|\| ones == 3`, par espera `ones == 0 \|\| ones == 2`. Saída: `ok   parity gates` |
| C2b | Barramento de 4 bits, 2 entradas: `Odd Parity` de `0b1100` e `0b1010` dá `0b0110` | OK | `tests/test_engine.cpp:117-127` (confere também `Even Parity` = `0b1001`). Mesmo `ok   parity gates` |
| C2c | Teste registrado na lista de testes do `main` | OK | `tests/test_engine.cpp:411` (`{"parity gates", test_parity}`); roda direto e `(after save/load)` |
| C3a | Teste de ida e volta pelo `vs.io` com os dois tipos e propriedades | OK | `tests/test_engine.cpp:142-169` (`save_project` / `load_project`; compara tipo, posição, orientação, `Props` com `width=4`, `inputs=5`, `negate`, `label`; segundo save igual), chamado em `:421`. Saída: `ok   parity gates file round trip` |
| C3b | `examples/adder4.vsim` ainda abre, com o somador no canvas | OK | `/tmp/b4f1v_old.png`: aba `adder4`, título `4-bit ripple-carry adder`, `FA0`..`FA3` (`full adder`), barra de status `47 components, 5 wires · Opened adder4.vsim` |
| C4a | Galeria: canvas com `Odd Parity` e `Even Parity`, em caixa com `2k+1` e `2k` | OK | `/tmp/b4f1v_gallery.png` (comando exato do critério): 3ª linha, depois de `Controlled Inverter`. De perto em `/tmp/b4f1v_zoom.png` (`--zoom 40 --center 27,37`): caixas retangulares com `2k+1` e `2k`, 2 entradas à esquerda, 1 saída à direita |
| C4b | Barra de status `104 components` | OK | `/tmp/b4f1v_gallery.png`: `104 components, 0 wires`; lista `Circuits`: `gallery 104` |
| C4c | Paleta: os dois itens no fim de `Gates`, cada um com ícone | OK | `/tmp/b4f1v_palette.png` (comando do critério + `--frames 20 --script /tmp/b4f1_palette.script`, que só fecha a pasta `Wiring`): `Gates` termina em `Controlled Inverter`, `Odd Parity`, `Even Parity`, cada um com ícone de caixa; depois vem `Plexers`. Com o comando exato a paleta para em `XNOR` (ver Falhas e lacunas) |
| C5 | Folha de ícones: células `Odd Parity` (`2k+1`) e `Even Parity` (`2k`); nenhum `MISSING` | OK | `/tmp/b4f1v_sheet.png`: 52 células; as duas novas depois de `Controlled Inverter`, caixa larga com `2k+1` e caixa com `2k`; nenhuma célula `MISSING` |
| C6a | `git diff --stat -- src/io src/editor src/app` não imprime nada | OK | Saída vazia (WSL) |
| C6b | `git status --short` sem arquivo de imagem novo | OK | Nenhuma linha `??` de imagem; único `??` é `_plan/Retorno/Bloco_04/`. `M vibesim.jpg` é só modo `100644 → 100755` (`Bin 8299016 -> 8299016 bytes`), arquivo já versionado |
| P1 | `CompType`: dois valores novos no fim do grupo `Gates` | OK | `src/model/types.cppm:13` |
| P2 | `kTypes`: duas linhas na posição do enum, `Gates`, `kGateFlags`, `.icon` `2k+1` / `2k` | OK | `src/model/registry.cppm:66-67`; `static_assert` em `:103` compila |
| P3 | `is_parity()` novo; `is_gate()` inclui os dois (mínimo de 2 entradas, bolinhas de negação) | OK | `src/model/registry.cppm:114`, `:116`; usos em `src/ui/ui.cppm:1101` e `src/render/scene.cppm:164` |
| P4 | `layout_of()`: mesmo `case` de `AND`/`OR`/`XOR` (mesmas portas e corpo) | OK | `src/model/registry.cppm:217-219` |
| P5 | Motor: mesmo `case` do `XOR`, mesmo tratamento de flutuante/erro, `Even` invertido, modo "Exactly one" ignorado | OK | `src/sim/engine.cpp:254-272` (`px` compartilhado; `:268` `c.mode == 1 && !parity`; `:269`). Flutuante coberto em `tests/test_engine.cpp:128-139` |
| P6 | `scene.cppm`: `SH_BOX` para os dois tipos | OK | `src/render/scene.cppm:117` |
| P7 | `ui.cppm`: overlay escreve `info(c.type).icon` no centro | OK | `src/ui/ui.cppm:460-462`; visível em `/tmp/b4f1v_zoom.png` |
| P8 | `icons.cppm`: `kOddParity` e `kEvenParity` em `kIcons` na posição do enum | OK | `src/ui/icons.cppm:143-144`, `:199`; `static_assert` em `:206` |
| P9 | `README.md`: os dois tipos na linha `Gates` | OK | `README.md:73` |
| P10 | `src/sim/netlist.cpp` não foi tocado | OK | Fora de `git status`; `netlist.cpp:315-316` copia `inputs`/`negate` de forma genérica |
| P11 | Documentação de código: comentário curto `//`, em inglês, no que foi tocado | OK | `registry.cppm:113`, `:115`; `engine.cpp:255`; `scene.cppm:117`; `ui.cppm:460`; `icons.cppm:142`; `test_engine.cpp:100`, `:116`, `:128`, `:141`. Sem lógica alterada fora do pedido |
| N1 | Parte desta fase entrou no commit `af2c5d9` (23:24:27, 30 s depois do relatório) | NÃO PEDIDO | `git show --stat af2c5d9` → `README.md`, `src/ui/ui.cppm`; o diff traz o `case` das paridades do overlay e a linha `Gates` do README. Título do commit: "implementa o bloco 03". O escopo diz "sem `git add`, commit"; o relatório não cita o commit. Autor/committer: `Cadu-Tower`; não dá para saber daqui quem rodou |

## Falhas e lacunas
- Nenhuma FALHA.
- C4c: o comando exato do critério 4 não mostra o fim de `Gates` (a lista da paleta acaba em `XNOR` em 1500x900, com `Wiring` aberta). O fato pedido foi confirmado com captura auxiliar; o texto do critério merece ajuste pelo planejador para as próximas fases do bloco (mesma situação com `Bit Finder` / `Random Generator`).
- N1: o trabalho da fase ficou dividido: `README.md` e o `case` de `src/ui/ui.cppm` já estão no commit `af2c5d9` (rotulado como bloco 03); `types.cppm`, `registry.cppm`, `scene.cppm`, `engine.cpp`, `icons.cppm` e `tests/test_engine.cpp` seguem sem commit. O `HEAD` sozinho não compila o overlay (`CompType::OddParity` só existe na árvore de trabalho). Vale a `escriba` saber disso ao montar o comando de commit do bloco 04.
- Relatório, item 6: dizia que `git diff --stat` mostrava `src/app/app.cppm | 15 +`; hoje a saída é vazia (o arquivo foi commitado em `9eb8e89`). Não afeta o critério.
- Observação (não é critério): negação por entrada das paridades não tem teste de simulação próprio; o código é o mesmo laço do `XOR` (`engine.cpp:261`) e `negate` só é coberto na ida e volta do arquivo.

## Não verificado
- Nada.
