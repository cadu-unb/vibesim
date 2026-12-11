# Retorno · Bloco 03 · Fase 01

Status: implementada

## O que foi feito
- `src/ui/ui.cppm`: o texto `// zoom badge` de `canvas_window` foi trocado pelo controle `[−] 100% [+]` no canto inferior direito do canvas. Novos, logo depois de `fit_view`: `kZoomSteps` (degraus), `zoom_step()` (próximo degrau acima/abaixo), `ZoomControlLayout` + `zoom_control_layout()` (retângulo do controle) e `zoom_control()` (desenho, tooltips, cliques e zoom em torno do centro do canvas).
- `src/ui/ui.cppm`, `canvas_window`: `ed.mouse_down` e a abertura do menu de contexto (botão direito) passam a ser ignorados quando o mouse está sobre o controle (`on_zoom_ctl`). Roda, pinça, pan, `F`, `0` e o menu `View` não foram tocados.
- `tests/ui/zoom_in.script`, `tests/ui/zoom_out2.script`, `tests/ui/zoom_reset.script`: scripts de clique novos (pasta `tests/ui/` criada).

Decisões de implementação (dentro das Premissas):
- O controle é desenhado com `ImDrawList` e testado à mão (`IsMouseHoveringRect` + `IsMouseClicked`), não com `ImGui::Button`: o `InvisibleButton` do canvas cobre a área e ficaria com o hover. `−` e `+` são linhas, sem depender de glifo da fonte nem do módulo de ícones.
- O degrau é escolhido a partir da porcentagem **arredondada** (a que o usuário lê). Ex.: zoom real 99,6% mostra `100%` e o `+` vai a 150%, não a 100%.
- Largura do texto fixa (`"000%"` + folga), para os botões não andarem quando muda o número de dígitos.
- Botão desativado: glifo em `ImGuiCol_TextDisabled`, sem realce de hover e sem efeito no clique; o tooltip continua aparecendo.
- O clique vale no pressionar do botão do mouse (`IsMouseClicked`).

## Documentação de código (se `etapas.documentar_codigo`)
- `src/ui/ui.cppm`: comentário de uma linha em `kZoomSteps`, `zoom_step`, `ZoomControlLayout`, `zoom_control_layout` e `zoom_control`; comentários de porquê (hit-test manual, comparação pela porcentagem arredondada, largura fixa). Scripts de `tests/ui/` com cabeçalho `#` dizendo o que fazem e para quais opções os pixels valem · exceções: nenhuma.

## Estruturas de dados (se criou ou alterou alguma)
- Estrutura: `kZoomSteps` (`src/ui/ui.cppm`) · Chaves: — (lista ordenada crescente) · Valores controlados: `25, 50, 75, 100, 150, 200, 300, 400` (porcentagem; 100% = `cam.zoom` 14) · Origem única de: degraus de zoom dos botões.
- Estrutura: `ZoomControlLayout` (`src/ui/ui.cppm`) · Chaves: `min`, `max` (retângulo em pixels de tela), `btn_w`, `text_w`, `gap` · Valores controlados: — · Origem única de: posição do controle; calculada por quadro, não gravada. Usada tanto para barrar o clique do editor quanto para desenhar.
- Nenhuma mudança em `.vsim` nem em estado persistido.

## Bateria de testes (um item por linha do checklist)

BASE = `./vibesim --demo --scale 1 --zoom 14 --center 0,0 --frames 40 --size 1500x900 --hidden`, com `GALLIUM_DRIVER=d3d12`, no WSL. Cada PNG foi aberto e olhado.

| # | Item do checklist | Resultado | Comando → saída |
|---|---|---|---|
| 1 | Build e testes | passou | `make -j8 CXX=g++-15; echo $?` → `0` · `make test CXX=g++-15; echo $?` → `0`, `128 checks passed, 0 failed`, `grep -c FAIL` → `0` |
| 2 | Controle `− 100% +` na captura base | passou | `BASE --screenshot /tmp/b3f1_base.png` → `wrote /tmp/b3f1_base.png (1500x900)`; canto inferior direito do canvas mostra `−`, `100%`, `+` nessa ordem; barra de status: `18 components, 26 wires` |
| 3 | `+` → 150%, dois `−` → 50% | passou | `BASE --script tests/ui/zoom_in.script --screenshot /tmp/b3f1_in.png` → texto `150%`, componentes maiores ("Half adder" foi de (861,418) para (921,442): escala 1,5 em torno do centro do canvas) · `BASE --script tests/ui/zoom_out2.script --screenshot /tmp/b3f1_out.png` → texto `50%`, componentes menores |
| 4 | Reset volta a 100% e ao mesmo canvas | passou (com observação) | `BASE --script tests/ui/zoom_reset.script --screenshot /tmp/b3f1_reset.png` → texto `100%`, circuito nas mesmas posições da base. `cmp` com a base **difere** em bytes: o mouse fica parado sobre o texto, então aparecem o tooltip `Reset zoom to 100%`, o realce de hover do botão e outro valor de fps. A área do circuito é visualmente igual |
| 5 | Clique não vaza para o canvas | passou | `/tmp/b3f1_place.script` = `place AND` / `uiclick 1195 629` / `wait 2` → `/tmp/b3f1_place.png` mostra `150%`, barra de status `18 components, 26 wires` (igual ao item 2); a ferramenta de colocar AND continua ativa (fantasma sob o cursor), nada foi colocado |
| 6 | Tema claro, escala 2, escopo | passou | `BASE --light --screenshot /tmp/b3f1_light.png` → controle legível (botões cinza-claro, texto escuro) · `--scale 2` → `/tmp/b3f1_s2.png`: controle maior, acompanhando o texto, inteiro dentro do canvas · `git diff --stat -- src/sim src/io src/model src/app` → só `src/app/app.cppm | 15`, que **já estava modificado antes desta fase** (aparece em `git status` no início); esta fase não tocou em `src/app` |

Extras (fora do checklist, itens 3 e 6 do Pedido):
- Degrau máximo: 5 cliques em `+` → `/tmp/b3f1_max.png` mostra `400%`, `+` em cinza, tooltip `Zoom in`; o quinto clique não muda nada.
- Degrau mínimo: 4 cliques em `−` → `/tmp/b3f1_min.png` mostra `25%`, `−` em cinza.
- Tooltips vistos nas capturas: `Zoom in`, `Zoom out`, `Reset zoom to 100%`.

Não testado:
- Item 7 do Pedido (roda, pinça, `F`, `0`, menu `View` como antes): não foi rodado nenhum teste; o código desses caminhos não foi alterado. Única diferença de comportamento conhecida está em Pendências.
- Clique com o botão direito sobre o controle (não abre o menu de contexto): só por leitura do código.

## Pendências / dúvidas
- Com a ferramenta de colocar ativa, o fantasma do componente continua seguindo o cursor por baixo do controle (`ed.mouse_move` não foi barrado, só o clique). Não coloca nada; é só visual.
- Os tooltips aparecem na hora, sem o atraso curto (`ImGuiHoveredFlags_DelayShort`) dos botões da toolbar, porque o controle não é um item ImGui.
- O controle fica por cima do circuito quando há componente naquele canto (visível na captura base, sobre a saída `Carry`). Previsto na Premissa de posição; fica registrado.
- `View > Reset zoom` e a tecla `0` continuam fixando só `cam.zoom = 14`, sem manter o centro (comportamento anterior, fora do pedido); o clique na porcentagem mantém o centro.
- Os pixels dos scripts (`1118`, `1155`, `1195`, `629`) dependem do layout atual dos painéis; mudança de layout em outra fase exige atualizá-los.
- Manual do usuário (`docs/`) não menciona o controle; `documentar_manual` está desligado.
