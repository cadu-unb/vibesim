# Verificação · Bloco 03 · Fase 02

Veredito: APROVADO
Contagem: OK 27 · FALHA 0 · NÃO VERIFICÁVEL 0 · NÃO PEDIDO 0

Verificado em 2026-12-23, no WSL (Ubuntu), raiz do repositório, `GALLIUM_DRIVER=d3d12`. Capturas próprias, regeradas do zero (apagadas antes), em `/tmp/b3f2_*.png`; scripts e capturas auxiliares do verificador em `/tmp/verif_b3f2/`. Todas as capturas citadas: `wrote ... (1500x900)`, exit 0, `PNG image data, 1500 x 900`, e foram abertas. BASE = `./vibesim --gallery --scale 1 --frames 40 --size 1500x900 --hidden`.

| # | Item (critério ou afirmação) | Marca | Evidência |
|---|---|---|---|
| C1a | `make -j$(nproc) CXX=g++-15` termina sem erro | OK | No repositório: `make: Nothing to be done for 'all'`, `make -q` → `0`, `vibesim` (23:11:15) mais novo que os três fontes (23:10:53). Build limpo de uma cópia da árvore em `/tmp/v32_build` (sem `build/`): exit `0`, `grep -ci "warning\|error"` no log → `0` |
| C1b | `make test CXX=g++-15; echo $?` imprime `0`, sem `FAIL` | OK | `TEST_EXIT=0`; `grep -c FAIL` → `0`; `97`, `128` e `1418 checks passed, 0 failed` |
| C2a | Barra: `File`, `Edit`, `Project`, `Simulate`, `Window`, `Help`, `View`, nessa ordem | OK | `/tmp/b3f2_bar.png`: os sete nomes nessa ordem (x 12..350). Código: `src/ui/ui.cppm:1474`, `:1485`, `:1502`, `:1516`, `:1529`, `:1542`, `:1546` |
| C2b | O mesmo com `--light` | OK | `/tmp/b3f2_light.png`: sete nomes em texto escuro sobre fundo claro, inteiros |
| C2c | O mesmo com `--scale 2` | OK | `/tmp/b3f2_s2.png`: sete nomes inteiros e legíveis (x 24..695 de 1500) |
| C3 | `Project` aberto: `Add Circuit...`, separador, `Move Circuit Up` (cinza), `Move Circuit Down` (ativo), `Set As Main Circuit` (cinza), `Remove Circuit` (ativo) | OK | `/tmp/b3f2_project.png`: itens nessa ordem, linha separadora depois de `Add Circuit...`, `Up` e `Set As Main` em cinza, `Down` e `Remove` em branco. Condições em `src/ui/ui.cppm:1510-1513` |
| C4 | `Move Circuit Down`: `half adder` na 1ª linha, `gallery` na 2ª, `▶` ainda em `gallery` | OK | `/tmp/b3f2_down.png`: painel `Circuits` com `half adder 4` em cima e `▶ gallery 100` embaixo (selecionado); canvas segue em `gallery`. Na base (`b3f2_bar.png`) a ordem é a inversa |
| C5a | `Window` aberto: `Minimize` com `Ctrl+M`, `Maximize`, `Close` com `Ctrl+W`, separador, linha marcada com o nome do projeto | OK | `/tmp/b3f2_window.png`: `Minimize  Ctrl+M`, `Maximize`, `Close  Ctrl+W`, separador, `Untitled` com `✓` |
| C5b | `platform.cppm` tem função com `SDL_MinimizeWindow` e outra com `SDL_MaximizeWindow` | OK | `src/platform/platform.cppm:171` e `:174`, dentro de `export namespace vs::platform` (`:59`..`:203`) |
| C5c | `Minimize` e `Maximize` chegam a elas por `Request` tratados em `app.cppm` | OK | `src/ui/ui.cppm:1530-1531` empilham `Request::Minimize` / `Request::Maximize` (enum em `:31`); `src/app/app.cppm:524-525` chamam `platform::minimize_window()` / `maximize_window()`. Execução: script próprio clicando em `Window > Minimize` → captura seguinte sai toda vazia (janela minimizada) e o menu `Window` não reabre |
| C6a | `About...`: diálogo com título `About VibeSim`, texto `VibeSim`, endereço `https://github.com/cadu-unb/vibesim` e botão `OK` | OK | `/tmp/b3f2_about.png`: diálogo centralizado com o título, `VibeSim` em negrito, `A Logisim-style digital logic simulator`, o endereço e `OK`. Código: `src/ui/ui.cppm:1455-1469` |
| C6b | `git diff --stat -- src/sim src/io src/model` não imprime nada | OK | saída com 0 linhas |
| P1 | Alvos `menu.Project`, `menu.Window`, `menu.Help` e `menu.<Menu>.<Item>`; scripts sem coordenadas | OK | `bar_menu` (`ui.cppm:1437`) e `bar_item` (`:1446`); os quatro scripts de `tests/ui/menu_*.script` só têm `uiclick @nome` + `wait 2` e rodaram sem `unknown target` |
| P2 | Quatro scripts guardados em `tests/ui/` | OK | `menu_project.script`, `menu_project_down.script`, `menu_window.script`, `menu_help_about.script`, não rastreados no `git status`; usados sem ajuste em C3..C6 |
| P3 | `View` depois de `Help`, sem mudança | OK | `/tmp/verif_b3f2/view.png`: `View` aberto com os mesmos 9 itens; no diff a única linha do bloco é `BeginMenu("View")` → `bar_menu(ws, "View")` (troca do Bloco 01 · Fase 05) |
| P4 | `Add Circuit...` cria `circuitN` e abre `Rename circuit` | OK | Script próprio → `/tmp/verif_b3f2/add.png`: `circuit1` criado e exibido, diálogo `Rename circuit` aberto com `circuit1` selecionado. `ui.cppm:1504-1508` |
| P5 | `Move Circuit Up` desativado no primeiro / `Down` no último | OK | `b3f2_project.png` (vendo `gallery`, 1º): `Up` cinza. `/tmp/verif_b3f2/view2.png` (vendo `half adder`, último): `Up` ativo, `Down` cinza. Clique em `Up` desativado não muda a ordem (`up_disabled.png`) |
| P6 | `Set As Main Circuit`: mesma ação do botão, desativado no principal | OK | `/tmp/verif_b3f2/setmain.png`: `▶` passa para `half adder`, estado `live`, botão `Set as main` cinza. Menu e botão chamam `set_view_as_main` (`ui.cppm:1512`, `:1029`) |
| P7 | `Remove Circuit` chama `ed.delete_circuit(ed.view)`, desativado com um circuito só | OK | `ui.cppm:1513` (`n > 1`). Executado sobre `half adder`: o editor recusa com `Circuit is in use` na barra de status (`/tmp/verif_b3f2/remove.png`), comportamento do `delete_circuit` existente |
| P8 | `Close` faz o mesmo pedido do `File > Quit` | OK | `ui.cppm:1532` empilha `Request::Quit` (tratado em `app.cppm:526`). Script próprio clicando em `Window > Close`: o processo sai com código 0 antes da captura (nenhum PNG escrito) |
| P9 | `Ctrl+W` e `Ctrl+M` registrados em `shortcuts()` | OK | `src/ui/ui.cppm:1670` (`Ctrl+W` → `Request::Quit`) e `:1671` (`Ctrl+M` → `Request::Minimize`); não havia outro uso dessas teclas em `src/` |
| P10 | Linha do projeto: nome do arquivo aberto ou `Untitled`, sem ação | OK | `ui.cppm:1536-1539`: último trecho de `ed.path` ou `Untitled`, item sempre marcado, retorno ignorado. `Untitled` visto em `b3f2_window.png` |
| R1 | Funções novas `bar_item`, `about_dialog`, `add_numbered_circuit`, `set_view_as_main`; botões do painel sem mudança de comportamento | OK | `ui.cppm:1446`, `:1455`, `:1005`, `:1012`. No diff, o corpo dos dois botões foi movido igual (mesmas chamadas, mesma ordem) para as funções; `+ Add` e `Set as main` em `:1022-1029` |
| R2 | `about.ok` e `menu.Window.project` como alvos; `about_open` consumido no mesmo quadro | OK | `ui.cppm:1466`, `:1539`, `:82`, `:1456`. Script próprio `@about.ok` fecha o diálogo (`/tmp/verif_b3f2/aboutok.png` igual à base) |
| R3 | Documentação de código do que foi tocado | OK | Comentário `//` em inglês acima de `bar_item` (`ui.cppm:1444-1445`), `about_dialog` (`:1452-1454`), `add_numbered_circuit` (`:1004`), `set_view_as_main` (`:1011`), em `about_open` (`:82`), na linha do projeto (`:1534-1535`), em `minimize_window` / `maximize_window` (`platform.cppm:170`, `:173`); os quatro scripts abrem com duas linhas `#`. Sem código comentado nem comentário de histórico |
| R4 | Pendência declarada: arquivos só com mudança de modo no `git status` do WSL | OK | `git diff --stat -- third_party vibesim.jpg` → 0 inserções/remoções, `old mode 100644` / `new mode 100755`; não aparecem no `git status` pelo Windows |
| R5 | Escopo: só `src/ui/ui.cppm`, `src/app/app.cppm`, `src/platform/platform.cppm`, `tests/ui/` | OK | `git diff --stat -- docs CHANGELOG.md src/editor src/render` vazio. `README.md`, os três `zoom_*.script`, `mark_target`/`bar_menu`/`tool_button` e o `uiclick @` de `app.cppm` são do Bloco 01 · Fase 05 (`_plan/Retorno/Bloco_01/Fase_05.md:8-16`, já verificado). `git status --short` igual antes e depois das execuções |

## Falhas e lacunas
- Nenhuma falha. Nenhum critério ficou sem cobertura no relatório.
- Observações sem peso de falha:
  - `Remove Circuit` fica ativo mesmo quando o circuito exibido está em uso por outro; o clique só mostra `Circuit is in use`. É o que o pedido manda (desativado só com um circuito).
  - O nome do projeto no menu `Window` corta o caminho só em `/` (`ui.cppm:1536`); um caminho com `\` apareceria inteiro. Não afeta o uso no WSL/Linux.
  - Como o relatório avisa, o diálogo `Rename circuit` depende do painel `Circuits` estar sendo desenhado; não conferido com o painel oculto.
  - O manual/README não cita os menus novos nem `Ctrl+M`/`Ctrl+W` (fora do escopo da fase; o relatório declara).

## Não verificado
- `Ctrl+M` e `Ctrl+W` pelo teclado: o comando `key` de script não envia modificadores. Conferido só no código (`ui.cppm:1670-1671`).
- `Maximize` em execução: janela oculta; o pedido manda conferir pelo código (`ui.cppm:1531` → `app.cppm:525` → `platform.cppm:174`).
- `Close` com alterações não salvas (pergunta de confirmação): só o caso sem alterações foi executado; o caminho é o `Request::Quit` já existente (`app.cppm:526`).
- Remoção efetiva de um circuito pelo menu: só o caso recusado (`Circuit is in use`) foi executado; a chamada é a mesma `ed.delete_circuit` do menu de contexto existente.
- Comportamento com janela visível e mouse real (hover dos menus, foco depois de restaurar a janela minimizada).
