# Verificação · Bloco 01 · Fase 05

Veredito: APROVADO
Contagem: OK 18 · FALHA 0 · NÃO VERIFICÁVEL 0 · NÃO PEDIDO 0

Verificado em 2026-12-23, WSL (Ubuntu), `g++-15`, `GALLIUM_DRIVER=d3d12`. Contexto isolado (não é a conversa de quem implementou). Os comandos rodaram por script dentro do WSL, com os códigos de saída reais. Todas as capturas foram geradas de novo por mim em `/tmp/v15_*.png` (1500x900, conferido com `file`), abertas uma a uma e apagadas ao final. Todo comando de captura imprime também `Dropped Escape call with ulEscapeCode : 0x03007703` (mensagem do driver).

## Critérios de aceite

| # | Item (critério ou afirmação) | Marca | Evidência |
|---|---|---|---|
| 1 | Build sem erro; `make test` sai `0`, sem `FAIL` | OK | `make -j$(nproc) CXX=g++-15` → `Nothing to be done for 'all'`, saída `0`; `vibesim` (23:06:47) mais novo que `src/ui/ui.cppm` e `src/app/app.cppm` (23:06:24). `make test CXX=g++-15; echo $?` → `0`; `grep -c FAIL` → `0`; `97`, `128` e `1418 checks passed, 0 failed` |
| 2 | Scripts `tests/ui/zoom_*.script` sem pixels | OK | `grep -E 'uiclick +[0-9]' tests/ui/zoom_*.script` → nada (saída `1`). Linhas não comentadas dos três arquivos: 2× `uiclick @zoom.in`, 2× `uiclick @zoom.out`, 1× `uiclick @zoom.label`, 5× `wait 2`; nada além disso |
| 3 | `zoom_in.script` mostra `150%` em `--scale 1` e em `--scale 2` | OK | Comando do checklist → `wrote /tmp/v15_in.png (1500x900)`, saída `0`; PNG aberto: controle mostra `150%`, dica `Zoom in` sob o `+`. Mesmo script com `--scale 2` → `wrote /tmp/v15_in_s2.png`; PNG aberto: controle (maior, em outra posição) mostra `150%` |
| 4 | `circuit.half adder`, `palette.AND`, `tool.wire` em `--gallery` | OK | Saída do comando: só a linha do driver e `wrote /tmp/v15_names.png (1500x900)`, nenhuma linha `script:`. PNG aberto: etiqueta do canvas `half adder`, linha `half adder` selecionada no painel `Circuits`, botão `Wire` destacado (e `Select` não) |
| 5 | Alvo inexistente imprime o aviso e ainda gera o PNG | OK | Saída: `script: unknown target 'no.such.target'` e `wrote /tmp/v15_bad.png (1500x900)`, saída `0`. PNG aberto: galeria normal, `Select` destacado |
| 6 | Nada em `src/sim`, `src/io`, `src/model`, `src/editor` | OK | `git diff --stat -- src/sim src/io src/model src/editor src/render docs CHANGELOG.md` → vazio. `git status --short` (Windows): só `README.md`, `src/app/app.cppm`, `src/ui/ui.cppm`, os três `tests/ui/zoom_*.script` e o `Retorno` |

## Afirmações do relatório

| # | Item (critério ou afirmação) | Marca | Evidência |
|---|---|---|---|
| 7 | `TargetRect`, `Workspace::targets`, mapa esvaziado no começo de `draw_ui` | OK | `src/ui/ui.cppm:40`, `:92`, `:1661` |
| 8 | Duas `mark_target` (retângulo dado; último item ImGui, só se visível) | OK | `ui.cppm:96`, `:103-104` |
| 9 | `tool_button` recebe `Workspace&` e o nome; 12 chamadas `tool.select` … `tool.fit` | OK | `ui.cppm:1395-1398`; 12 chamadas em `:1500-1533`, nomes iguais aos da tabela do pedido; `tool.run` cobre `Run`/`Pause` (`:1506`). Captura própria com `@tool.run` duas vezes: sem erro, `tick 1` na barra de estado |
| 10 | `bar_menu` registra `menu.<label>` para os 4 menus | OK | `ui.cppm:1425-1429`, chamadas em `:1435`, `:1446`, `:1463`, `:1476`. `@menu.File` em escala 1 → PNG com o menu `File` aberto; `@menu.Simulate` em escala 2 → PNG com o menu `Simulate` aberto |
| 11 | Paleta: `palette.<TypeInfo.name>` | OK | `ui.cppm:968`. `@palette.Input Pin` (nome com espaço) → PNG com `Input Pin` selecionado na paleta e `New Input Pin` em `Properties` |
| 12 | Painel `Circuits`: `circuits.add`, `circuits.setmain`, `circuit.<nome>`; comportamento igual | OK | `ui.cppm:1006-1008`, `:1015-1017`, `:1024-1026`: só o resultado do item foi para variável local, a ação é a mesma. Efeito de `circuit.half adder` visto no critério 4 |
| 13 | Zoom: `zoom.out`, `zoom.label`, `zoom.in` com os retângulos já calculados | OK | `ui.cppm:663-665`, `:683`, `:685`, `:689`. `zoom_out2.script` → PNG `50%`; `zoom_reset.script` → PNG `100%` |
| 14 | `run_script`: nome até o fim da linha, espaço/CR final removido, mesmo caminho do clique por pixel, aviso em stderr e segue | OK | `src/app/app.cppm:323-338`. Script gravado com CRLF (`uiclick @menu.Simulate\r\n`) funcionou sem `unknown target`. Mudança de `app.cppm` restrita a `run_script` (`git diff`: um bloco de comentário e um bloco no ramo `uiclick`) |
| 15 | `uiclick PX PY` continua funcionando | OK | `uiclick 1195 629` em `--demo --scale 1 --zoom 14 --center 0,0` → PNG mostra `150%` |
| 16 | Os 23 nomes fixos mais `palette.Input Pin` e `palette.AND` estão registrados | OK | Script próprio com os 4 `menu.*`, os 12 `tool.*`, `palette.Input Pin`, `palette.AND`, `circuits.add`, `circuits.setmain` e os 3 `zoom.*` em `--demo --scale 1`, 200 quadros: nenhuma linha `unknown target`, saída `0` |
| 17 | `README.md`: `uiclick @name` na lista de comandos de script | OK | `README.md:41-42` |
| 18 | Documentação de código do que foi tocado | OK | Comentário `//` em inglês em `TargetRect` (`ui.cppm:39`), `targets` (`:89-91`), as duas `mark_target` (`:95`, `:99-101`), `tool_button` (`:1393-1394`), `bar_menu` (`:1422-1424`) e na lista de comandos de `run_script` (`app.cppm:287-288`). Nenhum repete o código; sem código comentado |

## Falhas e lacunas
- Nenhuma FALHA.
- `menu.<label>` usa um retângulo estimado antes de `BeginMenu` (cursor + largura do texto), não o do item (declarado no relatório). Funcionou para `File` (escala 1) e `Simulate` (escala 2); os outros dois só foram conferidos por ausência de erro.
- Item de paleta rolado para fora da vista não é registrado e dá `unknown target` (decisão do implementador, declarada). O pedido não trata do caso; scripts futuros que cliquem em item do fim da paleta vão precisar rolar antes.
- Subcircuitos da seção `Subcircuits` da paleta não têm nome de alvo (declarado; a tabela do pedido não os cita).
- Dois circuitos com o mesmo nome dividiriam o mesmo `circuit.<nome>` (declarado; não investigado).
- `Status: pendente` em `_plan/Implementacao/Bloco_01/Fase_05.md` não foi atualizado (não é papel do verificador).

## Não verificado
- `git status` dentro do WSL lista também `third_party/imgui/backends/vulkan/generate_spv.sh` (só modo `100644 → 100755`) e `vibesim.jpg` (`Bin 8299016 -> 8299016 bytes`) como modificados; o git do Windows não lista nenhum dos dois. O relatório diz que não tocou neles. Não há como provar a origem daqui; tem cara de diferença de configuração entre os dois git, não de mudança da fase. Vale o usuário olhar antes de um `git add` feito pelo WSL.
- O efeito individual de `tool.tick`, `tool.reset`, `tool.undo`, `tool.redo`, `tool.rotate`, `tool.tidy`, `tool.arrange`, `tool.fit`, `menu.Edit`, `menu.View`, `circuits.add` e `circuits.setmain` não foi conferido um a um; só que o nome está registrado (item 16). Não é critério de aceite.
- Build do zero (`make clean`) não foi refeito: o binário existente é mais novo que as fontes e `make` não achou nada para recompilar.
