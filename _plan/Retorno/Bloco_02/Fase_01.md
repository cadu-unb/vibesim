# Retorno · Bloco 02 · Fase 01

Status: parcial

Motivo do `parcial`: os itens 1 a 4 passaram; o item 5 falha ao pé da letra por uma alteração em `src/app/app.cppm` que **já existia na árvore de trabalho antes desta fase** (aparece no `git status` do início da sessão). Esta fase não tocou nesse arquivo, e ele está em "Não mexer", então não foi revertido.

## O que foi feito
- `src/editor/editor.cppm`: novo `bool move_circuit(int ci, int delta)` em `Editor`, logo depois de `delete_circuit`. Recusa (`false`, sem `checkpoint_full()`) quando `delta` não é `-1`/`+1` ou quando origem ou destino estão fora de `proj.circuits`. Caso contrário: `checkpoint_full()`, `std::swap` dos dois circuitos, ajuste de `proj.main` e de `view` para seguirem o mesmo circuito, `touch()`. Não chama `set_view()`, então `view_path` e a seleção ficam como estavam.
- `tests/test_editor.cpp`: helper `circuit_order()` (nomes na ordem da lista), teste `test_move_circuit()` e registro na lista `tests` do `main` como `"move circuit"`.

## Documentação de código (se `etapas.documentar_codigo`)
- `src/editor/editor.cppm` (comentário `//` acima de `move_circuit` e comentário de porquê sobre não usar `set_view()`), `tests/test_editor.cpp` (comentário de uma linha em `circuit_order`) · exceções: `test_move_circuit` sem comentário de cabeçalho, como as demais funções `test_*` do arquivo. Formato: comentários `//` em inglês, como o perfil do projeto pede (sem docstring Doxygen).

## Estruturas de dados (se criou ou alterou alguma)
- Nenhuma criada ou alterada. A ordem dos circuitos continua sendo só a ordem de `proj.circuits`; `proj.main` e `Editor::view` continuam índices nesse vetor. Formato `.vsim` intocado.

## Bateria de testes (um item por linha do checklist)

Comandos rodados no WSL (`wsl -d Ubuntu -- bash -lc "cd ~/github/vibesim && ..."`).

| # | Item do checklist | Resultado | Comando → saída |
|---|---|---|---|
| 1 | Build sem erro; `make test` sai com 0; linha `ok   move circuit`; `N checks passed, 0 failed` | passou | `make -j$(nproc) CXX=g++-15; echo $?` → `0`, nenhuma linha com `warning`/`error` no log da segunda execução (a primeira recompilou `editor.cppm`, `ui.cppm`, `app.cppm`, `main.cpp` e ligou `vibesim`). `make test CXX=g++-15; echo $?` → `0`; `test_engine`: `97 checks passed, 0 failed`; `test_editor`: `ok   move circuit` e `128 checks passed, 0 failed` |
| 2 | (a) ordem `b, a, c`; (b) `main` ainda é `a`; (c) circuito exibido ainda é `a`; (d) `undo()` devolve `a, b, c` e o `main` original | passou | mesma execução de `test_editor`. `CHECK`s próprios em `test_move_circuit`: "order is b,a,c", "main is still a", "viewed circuit is still a", "undo restores the order", "undo restores main". Extra: "navigation path kept" (`view_path` não é limpo) e um segundo cenário em que o vizinho de `main`/`view` é movido |
| 3 | `move_circuit(0, -1)`, `move_circuit(último, +1)`, `move_circuit(0, 2)` devolvem `false` e a ordem não muda | passou | mesma execução. `CHECK`s: "first circuit cannot go up", "last circuit cannot go down", "delta other than -1/+1 is refused", cada um seguido de um `CHECK` de ordem `a,b,c`. Extra: `delta` 0, origem `-1` e origem `3` recusados; "refused moves left no undo step" confere que as recusas não criaram passo de undo |
| 4 | Referência de subcircuito: `Props.sub` inalterado depois de `move_circuit` | passou | mesma execução. `CHECK`s: "instance still points at andgate" (`p.sub == "andgate"` depois de mover `top` para cima de `andgate`) e "instance still resolves its 3 ports" |
| 5 | `git diff --stat -- src/sim src/io src/model src/ui src/app` não imprime nada | falhou (causa anterior à fase) | `git diff --stat -- src/sim src/io src/model src/ui src/app` → `src/app/app.cppm \| 15 +++++++++++++--` / `1 file changed, 13 insertions(+), 2 deletions(-)`. `src/sim`, `src/io`, `src/model`, `src/ui`: nada. `git status --short` → ` M .gitignore`, ` M README.md`, ` M src/app/app.cppm`, ` M src/editor/editor.cppm`, ` M tests/test_editor.cpp`; só os dois últimos são desta fase |

Fumaça: o binário `./vibesim` foi religado sem erro. A janela não foi aberta (a fase não toca interface).

## Pendências / dúvidas
- Item 5: `src/app/app.cppm` já estava modificado (não commitado) antes da fase, junto com `.gitignore`, `README.md`, `third_party/imgui/backends/vulkan/generate_spv.sh` e `vibesim.jpg`. Enquanto essa alteração não for commitada ou descartada pelo usuário, o comando do item 5 sempre imprime essa linha. Sugestão ao planejador: trocar o critério por algo que isole a fase (por exemplo, comparar com o estado anterior à fase) ou pedir ao usuário que resolva a alteração pendente.
- `undo()` restaura `main` e `view` pelo snapshot, mas não `view_path` (comportamento já existente de `restore()`, igual para `add_circuit`/`delete_circuit`). Fora do pedido; só registrado.
- A fase muda algo que o usuário só vai tocar na fase seguinte (botões no painel `Circuits`); nada para o manual agora.
