# Retorno · Bloco 02 · Fase 01

Status: implementada

Nota desta execução: o código da fase (`move_circuit` e o teste) **já estava na árvore de trabalho**, não comitado, de uma execução anterior desta mesma fase. Nesta execução ele foi lido e conferido contra o pedido atual, nenhuma linha de código foi alterada, e a bateria foi rodada de novo do zero. Este Retorno substitui o anterior, que avaliava uma redação antiga do item 5.

## O que foi feito
- `src/editor/editor.cppm`: `bool move_circuit(int ci, int delta)` em `Editor`, logo depois de `delete_circuit`. Recusa (`false`, sem `checkpoint_full()`) quando `delta` não é `-1`/`+1` ou quando origem ou destino estão fora de `proj.circuits`. Caso contrário: `checkpoint_full()`, `std::swap` dos dois circuitos, ajuste de `proj.main` e de `view` para seguirem o mesmo circuito, `touch()`. Não chama `set_view()`, então `view_path` e a seleção ficam como estavam. Nada é reescrito em `Props.sub`.
- `tests/test_editor.cpp`: helper `circuit_order()` (nomes na ordem da lista), teste `test_move_circuit()` e registro na lista `tests` do `main` como `"move circuit"`.

## Documentação de código (se `etapas.documentar_codigo`)
- `src/editor/editor.cppm` (comentário `//` acima de `move_circuit` dizendo o que faz e quando devolve `false`; comentário de porquê sobre não usar `set_view()` e sobre referências por nome), `tests/test_editor.cpp` (comentário de uma linha em `circuit_order`) · exceções: `test_move_circuit` sem comentário de cabeçalho, como as demais funções `test_*` do arquivo. Formato: comentários `//` em inglês, como o perfil do projeto pede (sem docstring Doxygen).

## Estruturas de dados (se criou ou alterou alguma)
- Nenhuma criada ou alterada. A ordem dos circuitos continua sendo só a ordem de `proj.circuits`; `proj.main` e `Editor::view` continuam índices nesse vetor. Formato `.vsim` intocado.

## Bateria de testes (um item por linha do checklist)

Comandos rodados no WSL (`wsl -d Ubuntu -- bash -lc 'cd ~/github/vibesim && ...'`).

| # | Item do checklist | Resultado | Comando → saída |
|---|---|---|---|
| 1 | Build sem erro; `make test` sai com 0; linha `ok   move circuit`; `N checks passed, 0 failed` | passou | `make -j$(nproc) CXX=g++-15; echo $?` → `make: Nothing to be done for 'all'.` / `0` (os binários já estavam em dia com as fontes: `build/release/test_editor` de 21:00:52, mais novo que `editor.cppm` 21:00:13 e `test_editor.cpp` 21:00:13; não houve recompilação nesta execução). `make test CXX=g++-15; echo $?` → `0`; `test_engine`: `97 checks passed, 0 failed`; `test_editor`: `ok   move circuit` e última linha `128 checks passed, 0 failed` |
| 2 | (a) ordem `b, a, c`; (b) `main` ainda é `a`; (c) circuito exibido ainda é `a`; (d) `undo()` devolve `a, b, c` e o `main` original | passou | mesma execução de `test_editor`. `CHECK`s próprios em `test_move_circuit` (`tests/test_editor.cpp:290-298`): "order is b,a,c", "main is still a", "viewed circuit is still a", "undo restores the order", "undo restores main". Extra: "navigation path kept" (`view_path` não é limpo) e um segundo cenário em que o vizinho de `main`/`view` é movido |
| 3 | `move_circuit(0, -1)`, `move_circuit(último, +1)`, `move_circuit(0, 2)` devolvem `false` e a ordem não muda | passou | mesma execução. `CHECK`s (`tests/test_editor.cpp:281-288`): "first circuit cannot go up", "last circuit cannot go down", "delta other than -1/+1 is refused", cada um seguido de um `CHECK` de ordem `a,b,c`. Extra: `delta` 0, origem `-1` e origem `3` recusados; "refused moves left no undo step" confere que as recusas não criaram passo de undo |
| 4 | Referência de subcircuito: `Props.sub` inalterado depois de `move_circuit` | passou | mesma execução. `CHECK`s (`tests/test_editor.cpp:321-326`): "instance still points at andgate" (`p.sub == "andgate"` depois de mover `top` para cima de `andgate`) e "instance still resolves its 3 ports" |
| 5 | `git diff --stat -- src/sim src/io src/model` não imprime nada; a fase não alterou `src/ui/` nem `src/app/` | passou | `git diff --stat -- src/sim src/io src/model` → (nada). `git diff -- src/app src/ui \| grep -c -i -E "move_circuit\|reorder\|move circuit"` → `0`. Os dois arquivos aparecem modificados (`src/app/app.cppm`, 6 trechos; `src/ui/ui.cppm`, 3 trechos em `fit_view`/`canvas_window`), mas esta fase não escreveu neles; a leitura do conteúdo desses trechos fica com o verificador, como o item pede |

Fumaça: `make` não teve o que reconstruir e `make test` rodou os dois binários de teste sem erro. A janela não foi aberta (a fase não toca interface).

## Pendências / dúvidas
- Como nada foi recompilado nesta execução, o item 1 prova que as fontes atuais já estavam compiladas e que os testes passam, não uma compilação a partir do zero. Se o verificador quiser a compilação completa: `make clean` antes (não feito aqui para não apagar saída de build sem pedido).
- `undo()` restaura `main` e `view` pelo snapshot, mas não `view_path` (comportamento já existente de `restore()`, igual para `add_circuit`/`delete_circuit`). Fora do pedido; só registrado.
- A fase muda algo que o usuário só vai tocar na fase seguinte (botões no painel `Circuits`); nada para o manual agora.
- Fora do escopo, só registrado: a árvore de trabalho tem alterações não comitadas que não são desta fase (`.gitignore`, `README.md`, `src/app/app.cppm`, `src/ui/ui.cppm`, `third_party/imgui/backends/vulkan/generate_spv.sh`, `vibesim.jpg`, `tests/ui/`).
