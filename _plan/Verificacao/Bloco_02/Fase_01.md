# Verificação · Bloco 02 · Fase 01

Veredito: APROVADO
Contagem: OK 16 · FALHA 0 · NÃO VERIFICÁVEL 0 · NÃO PEDIDO 0

Verificação isolada (2026-12-10), comandos rodados no WSL (`wsl -d Ubuntu -- bash -lc "cd ~/github/vibesim && ..."`).

| # | Item (critério ou afirmação) | Marca | Evidência |
|---|---|---|---|
| 1 | Critério 1: build sem erro, `make test` sai com 0, linha `ok   move circuit`, `N checks passed, 0 failed` | OK | `make -j$(nproc) CXX=g++-15; echo $?` → `Nothing to be done for 'all'.` / `0` (`make -q` = 0; `build/release/test_editor` 21:00:52 mais novo que `editor.cppm` 21:00:13 e `test_editor.cpp` 21:00:13). `make test CXX=g++-15; echo $?` → `0`; `test_engine`: `97 checks passed, 0 failed`; `test_editor`: `ok   move circuit`, `128 checks passed, 0 failed`. Compilação do zero feita por mim em outro modo: `make -j$(nproc) MODE=debug test CXX=g++-15` → saída 0, nenhum `warning`/`error` no log, `editor.cppm` e `test_editor.cpp` recompilados, mesmos `ok   move circuit` e `128 checks passed, 0 failed` (`build/debug` apagado ao terminar) |
| 2 | Critério 2 (a): `a,b,c` + `move_circuit(0, +1)` → `b,a,c` | OK | `tests/test_editor.cpp:290-291` |
| 3 | Critério 2 (b): `main` em `a`; depois `proj.circuits[proj.main].name == "a"` | OK | `tests/test_editor.cpp:275` (main = 0) e `:292` |
| 4 | Critério 2 (c): `view` em `a`; depois o circuito exibido ainda é `a` | OK | `tests/test_editor.cpp:276` (`set_view(0, {7})`) e `:293` (`ed.circ().name == "a"`) |
| 5 | Critério 2 (d): `undo()` devolve `a,b,c` e o `main` original | OK | `tests/test_editor.cpp:296-298` |
| 6 | Critério 3: `move_circuit(0, -1)`, `(último, +1)`, `(0, 2)` devolvem `false` e a ordem não muda | OK | `tests/test_editor.cpp:281-286`, um `CHECK` de recusa e um de ordem `a,b,c` para cada; extras em `:287-288` (delta 0, origem -1 e 3) |
| 7 | Critério 4: `Props.sub` inalterado depois de `move_circuit` num projeto com `SubCircuit` | OK | `tests/test_editor.cpp:314-326`: instância de `andgate` em `top`, `move_circuit(1, -1)`, `p.sub == "andgate"` (`:324`) e 3 portas resolvidas (`:326`) |
| 8 | Critério 5: `git diff --stat -- src/sim src/io src/model` vazio; nada de `move_circuit`/reordenação em `src/app` e `src/ui` | OK | `git diff --stat -- src/sim src/io src/model` → (nada). `git diff -- src/app src/ui` lido inteiro: `app.cppm` só traz `--scale` e `uiclick`; `ui.cppm` só traz `kZoomSteps`, `zoom_step`, `zoom_control_layout`, `zoom_control` e o desvio de clique em `canvas_window`. `grep -rn move_circuit src tests docs CHANGELOG.md README.md` fora do teste → só `src/editor/editor.cppm:1100` |
| 9 | Pedido: `bool move_circuit(int ci, int delta)` em `Editor`, junto das outras operações de circuito | OK | `src/editor/editor.cppm:1098-1113`, logo depois de `delete_circuit` (`:1084-1097`) |
| 10 | Regra 1: recusa devolve `false` sem mudar nada e sem passo de undo | OK | `editor.cppm:1102` retorna antes de `checkpoint_full()` (`:1103`); `tests/test_editor.cpp:300` confere que os únicos passos de undo restantes são os dois `add_circuit` |
| 11 | Regras 2 e 3: `proj.main` e `view` seguem o circuito; caminho de navegação não é limpo | OK | `editor.cppm:1108-1110` (lambda `follow`, sem `set_view()`); `tests/test_editor.cpp:294` (`view_path == {7}`) e segundo cenário `:303-311` (vizinho de `main`/`view` movido) |
| 12 | Regra 4: um passo de undo (`checkpoint_full()` antes, `touch()` depois) | OK | `editor.cppm:1103` e `:1111`; `undo()` desfaz em `tests/test_editor.cpp:296-298` |
| 13 | Regra 5: nada reescrito em `Props.sub` | OK | `editor.cppm:1104` só faz `std::swap` dos circuitos; nenhuma escrita em `p.sub` no trecho |
| 14 | Relatório: helper `circuit_order()`, `test_move_circuit()` e registro como `"move circuit"`; linhas citadas (290-298, 281-288, 321-326) | OK | `tests/test_editor.cpp:265`, `:271`, `:512`; as linhas citadas batem com o arquivo |
| 15 | Escopo e documentação de código: só `src/editor/editor.cppm` e `tests/test_editor.cpp` tocados pela fase; função pública nova comentada; sem lógica alterada além do pedido; comentários em inglês | OK | `git diff -- src/editor tests/test_editor.cpp`: +16 linhas em `editor.cppm` (só a função nova) e +66 em `test_editor.cpp` (helper, teste, registro). Comentário `//` em `editor.cppm:1098-1099` e de porquê em `:1105-1107`; `test_editor.cpp:264`. `git status --short -- docs CHANGELOG.md src/render src/sim src/io src/model` → (nada) |
| 16 | Relatório: nenhuma estrutura de dados alterada; `undo()` não restaura `view_path` (comportamento anterior); alterações não comitadas de fora da fase | OK | `src/model` e `src/io` sem diff; `restore()` em `editor.cppm:1220-1227` não toca `view_path`; `git diff -- README.md .gitignore` só trata de `--scale`/`uiclick` e de `.claude/` |

## Falhas e lacunas
- Nenhuma falha.
- Divergência menor no relatório, sem efeito no veredito: ele lista `third_party/imgui/backends/vulkan/generate_spv.sh` e `vibesim.jpg` como modificados; no `git status --short` rodado no WSL eles não aparecem (aparecem só no git do lado Windows, o que aponta para fim de linha ou modo de arquivo). Não são desta fase em nenhum dos dois casos.

## Não verificado
- Testes com sanitizers (fora do checklist, tentativa extra): `make asan CXX=g++-15` parou com erro interno do GCC 15 ao compilar `bits/std.cc` (`build/asan/obj/std.o`, `Makefile:91`), antes de qualquer fonte do projeto. Falha do ambiente, não da fase. `build/asan` apagado ao terminar.
- Uso pela interface: nenhum chamador de `move_circuit` existe ainda (os botões são da fase seguinte), então só o teste de unidade exercita a operação.
