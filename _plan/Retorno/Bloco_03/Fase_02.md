# Retorno · Bloco 03 · Fase 02

Status: implementada

## O que foi feito
- `src/ui/ui.cppm`:
  - `Request` ganhou `Minimize` e `Maximize`; `Workspace` ganhou `about_open`.
  - `menu_bar`: menus novos `Project`, `Window` e `Help`; ordem final `File`, `Edit`, `Project`, `Simulate`, `Window`, `Help`, `View` (`View` sem mudança).
  - `Project`: `Add Circuit...` (cria `circuitN` e abre o diálogo `Rename circuit` existente), separador, `Move Circuit Up`, `Move Circuit Down`, `Set As Main Circuit`, `Remove Circuit`, com as condições de desativado do pedido.
  - `Window`: `Minimize` (`Ctrl+M`), `Maximize`, `Close` (`Ctrl+W`, envia `Request::Quit`), separador e a linha marcada com o nome do arquivo aberto ou `Untitled`.
  - `Help`: `About...` abre o diálogo modal `About VibeSim` (função nova `about_dialog`).
  - Funções novas: `bar_item` (item de menu + alvo `menu.<Menu>.<Item>`), `about_dialog`, `add_numbered_circuit` e `set_view_as_main`. As duas últimas tiram do painel `Circuits` o código dos botões `+ Add` e `Set as main`, para o menu e o painel usarem a mesma ação; o comportamento dos botões não mudou.
  - `shortcuts()`: `Ctrl+W` (pedido de saída) e `Ctrl+M` (minimizar).
- `src/platform/platform.cppm`: `minimize_window()` (`SDL_MinimizeWindow`) e `maximize_window()` (`SDL_MaximizeWindow`).
- `src/app/app.cppm`: trata `Request::Minimize` e `Request::Maximize` chamando as duas funções acima.
- `tests/ui/`: `menu_project.script`, `menu_project_down.script`, `menu_window.script`, `menu_help_about.script` (todos com `uiclick @nome`, sem coordenadas).

## Documentação de código (se `etapas.documentar_codigo`)
- `src/ui/ui.cppm` (`bar_item`, `about_dialog`, `add_numbered_circuit`, `set_view_as_main`, campo `about_open`, comentário da linha do projeto no menu `Window`), `src/platform/platform.cppm` (`minimize_window`, `maximize_window`), cabeçalho de cada script novo · exceções: nenhuma.

## Estruturas de dados (se criou ou alterou alguma)
- Estrutura: `enum class Request` (`src/ui/ui.cppm`) · Chaves: valores novos `Minimize`, `Maximize` · Valores controlados: o próprio enum · Origem única de: pedidos da interface ao app.
- Estrutura: `Workspace::targets` (alvos de clique por nome) · Chaves novas: `menu.Project`, `menu.Window`, `menu.Help`; `menu.Project.Add Circuit...`, `menu.Project.Move Circuit Up`, `menu.Project.Move Circuit Down`, `menu.Project.Set As Main Circuit`, `menu.Project.Remove Circuit`; `menu.Window.Minimize`, `menu.Window.Maximize`, `menu.Window.Close`, `menu.Window.project` (linha do nome do projeto: chave fixa, porque o texto muda com o arquivo); `menu.Help.About...`; `about.ok` (botão do diálogo) · Origem única de: `bar_menu` / `bar_item` montam a chave a partir do rótulo exibido.
- `Workspace::about_open` (bool): pedido de abrir o diálogo, consumido no mesmo quadro; mesmo padrão de `rename_open`.

## Bateria de testes (um item por linha do checklist)

BASE = `./vibesim --gallery --scale 1 --frames 40 --size 1500x900 --hidden`, com `GALLIUM_DRIVER=d3d12`. Todas as capturas foram abertas e lidas (1500x900).

| # | Item do checklist | Resultado | Comando → saída |
|---|---|---|---|
| 1 | Build e testes | passou | `make -j$(nproc) CXX=g++-15; echo $?` → `0`, 0 linhas com `warning`/`error` no log · `make test CXX=g++-15; echo $?` → `0`; `97`, `128` e `1418 checks passed, 0 failed`; 0 ocorrências de `FAIL` |
| 2 | Barra com os sete menus (escuro, claro, escala 2) | passou | BASE `--screenshot /tmp/b3f2_bar.png`, BASE `--light --screenshot /tmp/b3f2_light.png`, `--scale 2 ... --screenshot /tmp/b3f2_s2.png` → `wrote ...` nos três; barra mostra `File Edit Project Simulate Window Help View`, inteiros e legíveis nas três |
| 3 | Menu `Project` aberto | passou | BASE `--script tests/ui/menu_project.script --screenshot /tmp/b3f2_project.png` → `Add Circuit...`, separador, `Move Circuit Up` (cinza), `Move Circuit Down` (ativo), `Set As Main Circuit` (cinza), `Remove Circuit` (ativo) |
| 4 | `Move Circuit Down` | passou | BASE `--script tests/ui/menu_project_down.script --screenshot /tmp/b3f2_down.png` → painel `Circuits`: `half adder` na 1ª linha, `▶ gallery` na 2ª |
| 5 | Menu `Window` + caminho até o SDL | passou | BASE `--script tests/ui/menu_window.script --screenshot /tmp/b3f2_window.png` → `Minimize  Ctrl+M`, `Maximize`, `Close  Ctrl+W`, separador, `Untitled` com marca · código: `platform.cppm` `minimize_window()`/`maximize_window()`; `app.cppm` `case Request::Minimize` / `case Request::Maximize`. Minimizar/maximizar de fato: **não testado** (janela oculta; a fase manda conferir pelo código) |
| 6 | Diálogo `About VibeSim` + diff vazio | passou | BASE `--script tests/ui/menu_help_about.script --screenshot /tmp/b3f2_about.png` → título `About VibeSim`, `VibeSim`, `A Logisim-style digital logic simulator`, `https://github.com/cadu-unb/vibesim`, botão `OK` · `git diff --stat -- src/sim src/io src/model` → sem saída |

Fumaça: os quatro scripts rodam sem `script: unknown target`; todos os comandos saíram com código 0.

## Pendências / dúvidas
- Não testado aqui: os atalhos `Ctrl+M` e `Ctrl+W` pelo teclado, o fluxo `Add Circuit...` → diálogo `Rename circuit`, `Set As Main Circuit`, `Remove Circuit` e `Close` (não estão no checklist; exigem janela visível ou script próprio).
- O diálogo `Rename circuit` é desenhado dentro do painel `Circuits`. Se esse painel estiver fechado/oculto em uma aba, `Add Circuit...` cria o circuito, mas o diálogo só aparece quando o painel voltar a ser desenhado. Comportamento herdado do diálogo existente; não alterado.
- `git status` (no WSL) lista `third_party/imgui/backends/vulkan/generate_spv.sh` e `vibesim.jpg` como modificados só por modo de arquivo (`100644` → `100755`), sem mudança de conteúdo. Não foram tocados nesta fase; fora do escopo.
- O manual/README não cita os menus novos nem os atalhos `Ctrl+M`/`Ctrl+W` (`docs/` e `README.md` fora do escopo).
