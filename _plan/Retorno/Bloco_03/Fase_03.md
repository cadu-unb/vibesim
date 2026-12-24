# Retorno · Bloco 03 · Fase 03

Status: implementada

## O que foi feito
- `src/ui/ui.cppm` (só `menu_bar`): 15 itens desativados acrescentados, na posição e com os separadores das tabelas da fase.
  - `Project`: `Load Library` (`ImGui::BeginMenu("Load Library", false)`, mostra a seta e não abre), `Unload Libraries...`, separador; depois de `Remove Circuit`: `Revert to Default Appearance`, separador, `View Toolbox`, `View Simulation Tree`, `Edit Circuit Layout`, `Edit Circuit Appearance`, separador, `Analyze Circuit`, `Get Circuit Statistics`, separador, `Options...`.
  - `Window`: `Combinational Analysis`, `Preferences` e um separador, entre `Close` e o nome do projeto.
  - `Help`: `Tutorial`, `User's Guide`, `Library Reference` e um separador, antes de `About...`.
  - Itens desativados usam `ImGui::MenuItem(nome, nullptr, false, false)`, como manda a Premissa. Não registram alvo de clique (`menu.<Menu>.<Item>`): não há o que clicar.
- `tests/ui/menu_help.script`: novo; `uiclick @menu.Help` + `wait 2`.
- Scripts da Fase 02 (`menu_project*.script`, `menu_window.script`, `menu_help_about.script`): não alterados (clicam por nome).

## Documentação de código
- `src/ui/ui.cppm`: um comentário de "porquê" em `menu_bar`, no primeiro grupo de itens desativados (vale para os três menus). `tests/ui/menu_help.script`: cabeçalho de duas linhas no padrão dos outros scripts. Exceções: nenhuma (nenhuma função nova).

## Estruturas de dados
- Nenhuma criada ou alterada.

## Bateria de testes (um item por linha do checklist)

Rodado no WSL (Ubuntu), raiz do repo, por script em `/tmp/b3f3_run.sh`. BASE = `./vibesim --gallery --scale 1 --frames 40 --size 1500x900 --hidden`, com `GALLIUM_DRIVER=d3d12`. Cada PNG foi aberto e olhado.

| # | Item do checklist | Resultado | Comando → saída |
|---|---|---|---|
| 1 | build e testes | passou (ver nota) | `make -j$(nproc) CXX=g++-15` → recompilou `ui.cppm`, `app.cppm`, `main.cpp` e ligou `vibesim`, sem `error` no log (`grep -c -i error` = 0); o código de saída dessa primeira execução não foi capturado; a repetição → `Nothing to be done for 'all'`, `BUILD=0`. `make test CXX=g++-15; echo $?` → `1418 checks passed, 0 failed`, `0`, `grep -c FAIL` = 0 |
| 2 | menu `Project` | passou | BASE `--script tests/ui/menu_project.script --screenshot /tmp/b3f3_project.png` → saída 0; 15 itens, 4 separadores, na ordem da tabela e da print `204114`; cinza: os 10 novos + `Move Circuit Up` + `Set As Main Circuit`; ativos: `Add Circuit...`, `Move Circuit Down`, `Remove Circuit`; `Load Library` com seta |
| 3 | menus `Window` e `Help` | passou | `menu_window.script` → `/tmp/b3f3_window.png`: `Minimize`, `Maximize`, `Close`, separador, `Combinational Analysis` e `Preferences` cinza, separador, `Untitled` marcado. `menu_help.script` → `/tmp/b3f3_help.png`: `Tutorial`, `User's Guide`, `Library Reference` cinza, separador, `About...` ativo |
| 4 | itens antigos funcionam | passou | `menu_project_down.script` → `/tmp/b3f3_down.png`: `half adder` na primeira linha de `Circuits`, `gallery` na segunda. `menu_help_about.script` → `/tmp/b3f3_about.png`: diálogo `About VibeSim` aberto |
| 5 | tema claro | passou | BASE `--light --script tests/ui/menu_project.script --screenshot /tmp/b3f3_light.png` → desativados em cinza claro, ativos em preto; os 15 nomes legíveis |
| 6 | escopo | passou / parte não testada | `git diff --stat -- src/sim src/io src/model` → vazio. "Única função alterada é `menu_bar`": as 4 edições desta fase estão todas dentro de `menu_bar`, mas `git diff` de `src/ui/ui.cppm` mostra também as mudanças não commitadas de fases anteriores (não li o Retorno da Fase 02, por isolamento); a comparação fica com o verificador |

## Pendências / dúvidas
- A print `204114` do Logisim mostra `Ver simulações`, `Editar forma do circuito`, `Analisar circuito`, `Obter estatísticas` e `Opções...` ativos; no VibeSim ficam cinza, como a fase pede (sem função equivalente). Só registro.
- `git status` no WSL lista `third_party/imgui/backends/vulkan/generate_spv.sh` e `vibesim.jpg` como modificados com 0 linhas de diferença (modo de arquivo). Já vinha assim; não toquei.
- Os itens novos mudam o que o usuário vê nos menus; `documentar_manual` está desligado, então nada foi escrito em `docs/`.
