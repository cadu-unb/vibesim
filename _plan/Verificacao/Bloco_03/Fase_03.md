# Verificação · Bloco 03 · Fase 03

Veredito: APROVADO
Contagem: OK 22 · FALHA 0 · NÃO VERIFICÁVEL 0 · NÃO PEDIDO 0

Verificado em 2026-12-23, no WSL (Ubuntu), raiz do repositório, `GALLIUM_DRIVER=d3d12`. Capturas próprias, regeradas do zero (apagadas antes), em `/tmp/v33_*.png`; scripts e capturas auxiliares do verificador em `/tmp/v33x/`. Todas as capturas citadas: `wrote ... (1500x900)`, exit 0, `PNG image data, 1500 x 900`, e foram abertas. BASE = `./vibesim --gallery --scale 1 --frames 40 --size 1500x900 --hidden`.

| # | Item (critério ou afirmação) | Marca | Evidência |
|---|---|---|---|
| C1a | `make -j$(nproc) CXX=g++-15` termina sem erro | OK | No repositório: exit `0`, `Nothing to be done for 'all'`, `make -q` → `0`, `vibesim` (23:15:48) mais novo que `src/ui/ui.cppm` (23:15:28). Build limpo de uma cópia da árvore em `/tmp/v33_build` (sem `build/`): exit `0`, `grep -ci "warning\|error"` no log → `0`, `vibesim` gerado |
| C1b | `make test CXX=g++-15; echo $?` imprime `0`, sem `FAIL` | OK | `TEST=0`; `grep -c FAIL` → `0`; `97`, `128` e `1418 checks passed, 0 failed` |
| C2a | `Project`: 15 itens e 4 separadores da tabela, na mesma ordem | OK | `/tmp/v33_project.png`: `Add Circuit...`, `Load Library ▶`, `Unload Libraries...` / `Move Circuit Up`, `Move Circuit Down`, `Set As Main Circuit`, `Remove Circuit`, `Revert to Default Appearance` / `View Toolbox`, `View Simulation Tree`, `Edit Circuit Layout`, `Edit Circuit Appearance` / `Analyze Circuit`, `Get Circuit Statistics` / `Options...` (grupos 3·5·4·2·1). Código: `src/ui/ui.cppm:1502-1529`, separadores em `:1513`, `:1519`, `:1524`, `:1527` |
| C2b | Cinza: os 10 novos + `Move Circuit Up` + `Set As Main Circuit`; ativos: `Add Circuit...`, `Move Circuit Down`, `Remove Circuit` | OK | `/tmp/v33_project.png`: exatamente esses 12 em cinza e os 3 em branco. Condições em `ui.cppm:1514-1517` |
| C2c | Ordem bate com a print `_plan/print2/Captura de tela 2026-12-10 204114.png` | OK | Print aberta: 15 itens, separadores depois do 3º, 8º, 12º e 14º, mesma sequência (Acrescentar circuito... → Opções...), `Carregar biblioteca` com seta |
| C3a | `Window`: 6 itens, 2 separadores; `Combinational Analysis` e `Preferences` cinza, os outros ativos | OK | `/tmp/v33_window.png`: `Minimize  Ctrl+M`, `Maximize`, `Close  Ctrl+W`, separador, os dois novos em cinza, separador, `Untitled` com `✓`. Código: `ui.cppm:1544-1558` |
| C3b | `Help`: `Tutorial`, `User's Guide`, `Library Reference` cinza, separador, `About...` ativo | OK | `/tmp/v33_help.png`: os três em cinza, linha separadora, `About...` em branco. Código: `ui.cppm:1560-1566` |
| C4a | `menu_project_down.script`: `half adder` na primeira linha de `Circuits` | OK | `/tmp/v33_down.png`: `half adder 4` em cima, `▶ gallery 100` embaixo (na base a ordem é a inversa, ver `v33_project.png`); sem `unknown target` |
| C4b | `menu_help_about.script`: diálogo `About VibeSim` | OK | `/tmp/v33_about.png`: diálogo centralizado com título `About VibeSim`, `VibeSim`, descrição, endereço e `OK` |
| C5 | Tema claro: desativados visivelmente mais apagados; 15 nomes legíveis | OK | `/tmp/v33_light.png`: `Add Circuit...`, `Move Circuit Down`, `Remove Circuit` em preto; os outros 12 em cinza médio sobre fundo claro, todos legíveis |
| C6a | `git diff --stat -- src/sim src/io src/model` não imprime nada | OK | saída com 0 linhas |
| C6b | Nesta fase, a única função alterada em `src/ui/ui.cppm` é `menu_bar` | OK | Linhas das funções anteriores iguais às citadas na Verificação da Fase 02 (`bar_menu` `:1437`, `bar_item` `:1446`, `about_dialog` `:1455`, `File` `:1474`, `Edit` `:1485`, `Project` `:1502`); `shortcuts` passou de `:1670-1671` para `:1692-1693`, +22 = linhas novas dentro de `menu_bar` (15 em `Project`, 3 em `Window`, 4 em `Help`). No diff, tudo fora de `menu_bar` é o que o Retorno da Fase 02 (`_plan/Retorno/Bloco_03/Fase_02.md:6-13`) e o Bloco 01 · Fase 05 declaram |
| P1 | Item desativado: `ImGui::MenuItem(nome, nullptr, false, false)`; submenu: `ImGui::BeginMenu(nome, false)` | OK | 14 itens em `ui.cppm:1512`, `:1518`, `:1520-1523`, `:1525-1526`, `:1528`, `:1549-1550`, `:1561-1563`; `Load Library` em `:1511` |
| P2 | `Load Library` com seta de submenu, sem abrir | OK | `/tmp/v33x/loadlib.png` (clique próprio sobre o item + 4 quadros): seta `▶` visível, nenhum submenu aberto |
| P3 | Clicar nos itens desativados não faz nada | OK | Scripts próprios clicando em `Options...`, `View Simulation Tree`, `Revert to Default Appearance` (`/tmp/v33x/disabled.png`), `Tutorial`, `Library Reference` (`help_disabled.png`), `Combinational Analysis`, `Preferences` (`window_disabled.png`): menu segue aberto, nenhum diálogo, painel `Circuits` e canvas iguais à base. Nenhum deles tem ação ligada no código |
| P4 | `tests/ui/menu_help.script` é `uiclick @menu.Help` + `wait 2` | OK | Arquivo lido: 2 linhas `#` de cabeçalho + essas duas; não rastreado no `git status`; usado em C3b sem `unknown target` |
| P5 | Scripts da Fase 02 não precisaram de correção | OK | `menu_project*.script`, `menu_window.script`, `menu_help_about.script` com data 23:10:53 (anterior à Verificação da Fase 02, 23:14:40), só `uiclick @nome`; os quatro acertaram o alvo em C2..C4 |
| P6 | `View` continua depois de `Help`, sem mudança | OK | Barra em todas as capturas: `File Edit Project Simulate Window Help View`; `ui.cppm:1568`, sem linha alterada no bloco além da troca `bar_menu` da fase anterior |
| R1 | Itens desativados não registram alvo de clique | OK | Script próprio `uiclick @menu.Project.Options...` → `script: unknown target 'menu.Project.Options...'`; os itens novos não passam por `bar_item` |
| R2 | Documentação de código: comentário de "porquê" em `menu_bar`; cabeçalho no script novo; nenhuma função nova | OK | `ui.cppm:1509-1510` (em inglês, diz o motivo, vale para os três menus); `menu_help.script` linhas 1-2. Sem código comentado, sem comentário de histórico, sem `TODO`/`FIXME` em `:1471-1590` |
| R3 | Escopo: só `src/ui/ui.cppm` e `tests/ui/` | OK | `git diff --stat -- src/editor src/render docs CHANGELOG.md` vazio; `src/app/app.cppm` e `src/platform/platform.cppm` com data 23:10:53 (antes desta fase). `git status --short` igual antes e depois das execuções do verificador |
| R4 | Nenhuma estrutura de dados nem função nova | OK | Diff de `menu_bar` só acrescenta chamadas `ImGui::MenuItem` / `BeginMenu` / `Separator` e um comentário; `Request`, `Workspace` e `targets` sem mudança em relação à Fase 02 |

## Falhas e lacunas
- Nenhuma falha. Nenhum critério ficou sem cobertura no relatório.
- Observações sem peso de falha:
  - O relatório não capturou o código de saída do primeiro `make`; o build limpo do verificador (`/tmp/v33_build`) saiu com `0` e sem avisos.
  - A print do Logisim mostra alguns itens ativos (`Ver simulações`, `Editar forma do circuito`, `Analisar circuito`, `Obter estatísticas`, `Opções...`) que no VibeSim ficam cinza; é o que o pedido manda. O relatório registra.
  - Com `--scale 2` o menu `Project` continua inteiro na janela 1500x900 (`/tmp/v33x/s2.png`, termina em y≈760); em janelas mais baixas com escala 2 ele pode não caber. Fora do checklist.
  - O manual/README não cita os itens novos (`documentar_manual` desligado; o relatório declara).

## Não verificado
- Comparação de `Window` e `Help` com as outras prints de `_plan/print2/`: o checklist só pede a print `204114` (`Project`); os dois menus foram conferidos contra as tabelas da fase.
- Itens desativados sob teclado (navegação por setas / Enter): o script só envia cliques; conferido por clique e pelo código (nenhuma ação ligada).
