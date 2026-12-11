# Verificação · Bloco 03 · Fase 01

Veredito: APROVADO
Contagem: OK 23 · FALHA 0 · NÃO VERIFICÁVEL 0 · NÃO PEDIDO 0

Verificado em 2026-12-10, no WSL (Ubuntu), raiz do repositório, `GALLIUM_DRIVER=d3d12`. Capturas próprias (regeradas do zero) em `/tmp/b3f1_*.png`; scripts auxiliares do verificador em `/tmp/verif_b3f1/`. Todas as capturas: `wrote ... (1500x900)`, exit 0, `PNG image data, 1500 x 900`, e foram abertas. BASE = `./vibesim --demo --scale 1 --zoom 14 --center 0,0 --frames 40 --size 1500x900 --hidden`.

| # | Item (critério ou afirmação) | Marca | Evidência |
|---|---|---|---|
| C1a | `make -j$(nproc) CXX=g++-15` termina sem erro | OK | `BUILD_EXIT=0`, `make: Nothing to be done for 'all'.`, `make -q` → `0`; `vibesim` (21:04:34) mais novo que `src/ui/ui.cppm` (21:04:19) e o binário mostra o controle (C2) |
| C1b | `make test CXX=g++-15; echo $?` imprime `0`, sem `FAIL` | OK | `TEST_EXIT=0`; `grep -c FAIL` → `0`; `97 checks passed, 0 failed` e `128 checks passed, 0 failed` |
| C2 | Base: `−`, `100%`, `+` nessa ordem no canto inferior direito do canvas | OK | `/tmp/b3f1_base.png`: controle em x 1106..1207, y 616..640 (canvas termina em ~1215 x 648). Contagem anotada: `18 components, 26 wires` |
| C3a | `zoom_in.script` → `150%`, componentes maiores | OK | `/tmp/b3f1_in.png`: texto `150%`; rótulo `Half adder` e pino `A` visivelmente maiores que na base |
| C3b | `zoom_out2.script` → `50%`, componentes menores | OK | `/tmp/b3f1_out.png`: texto `50%`; os três circuitos do demo cabem no canvas, menores |
| C4 | `zoom_reset.script` → `100%` e canvas igual ao da base | OK | `/tmp/b3f1_reset.png`: texto `100%`, circuito nas mesmas posições. Comparação por pixel da área do canvas acima do controle (948x522): 19 pixels diferem, todos no antialias do rótulo `Half adder`, delta máximo 36/255, invisível a olho (recortes ampliados idênticos). Fora isso só diferem tooltip, hover do botão e fps |
| C5 | Clique não vaza para o canvas (`place AND` + `uiclick 1195 629` + `wait 2`) | OK | `/tmp/b3f1_place.png`: `150%`, barra de status `18 components, 26 wires` (igual a C2); `New AND` segue ativo em `Properties`, lista `main` continua com `18` |
| C6a | `--light`: controle legível | OK | `/tmp/b3f1_light.png`: fundo dos botões (226,228,234), `+` (41,43,48), texto `100%` escuro e nítido |
| C6b | `--scale 2`: cresce com o texto e fica inteiro dentro do canvas | OK | `/tmp/b3f1_s2.png`: botões ~50 px (25 px na escala 1), `100%` no tamanho do texto da interface, controle todo acima da borda do canvas (aba `Timing` começa abaixo) |
| C6c | `git diff --stat -- src/sim src/io src/model src/app` sem nada novo desta fase | OK | saída: só `src/app/app.cppm | 15` (+13/-2), que é o diff de `--scale`/`uiclick` já conferido em `Verificacao/Bloco_01/Fase_01.md`; arquivo de 20:54:10, anterior a esta fase |
| P1 | Degraus: de 51% o `+` vai a 75% e o `−` a 50% | OK | `--zoom 7.14`: `/tmp/b3f1_51.png` → `51%`; com `zoom_in.script` → `75%`; com um clique em `−` → `50%`. Tabela em `src/ui/ui.cppm:598`, busca em `:601` |
| P3 | No degrau mais alto o `+` fica cinza; no mais baixo, o `−` | OK | 5 cliques em `+` → `/tmp/b3f1_max.png`: `400%`, `+` em (133,138,150) contra (216,218,224) normal. 4 cliques em `−` → `/tmp/b3f1_min.png`: `25%`, `−` em (115,120,131) contra (182,184,190). `src/ui/ui.cppm:652` |
| P4 | Zoom dos botões em torno do centro do canvas | OK | Borda esquerda de `Half adder`: x = 782 (50%), 824 (100%), 866 (150%) → ponto fixo x = 740, centro do canvas (265..1215). Centro do pino `A`: y 508 → 578 → ponto fixo y = 368 (87..649). Código: `src/ui/ui.cppm:668-673` |
| P5 | Clique no controle não chega ao editor (esquerdo e direito) | OK | `on_zoom_ctl` em `src/ui/ui.cppm:785`, barra `ed.mouse_down` em `:787` e o menu de contexto/seleção por botão direito em `:790`. Botão esquerdo executado em C5; botão direito só por leitura (ver "Não verificado") |
| P6 | Tooltips `Zoom out`, `Zoom in`, `Reset zoom to 100%` | OK | Vistos em `/tmp/b3f1_out.png`, `/tmp/b3f1_in.png`, `/tmp/b3f1_reset.png`; `src/ui/ui.cppm:659`, `:661`, `:665` |
| P7 | Roda, pinça, `F`, `0` e menu `View` continuam funcionando | OK | Scripts próprios: `wheel 3` → `164%`; `pinch 1.3` → `130%`; `key F` → ajusta tudo, `103%`; `+` e depois `key 0` → `100%`; `+` e depois `View > Reset zoom` → `100%`. `git diff -- src/ui/ui.cppm` não toca nesses caminhos (`:1369`, `:1516` intactos) |
| P8 | Três scripts em `tests/ui/` com `uiclick` e `wait 2` | OK | `zoom_in.script` (`uiclick 1195 629`), `zoom_out2.script` (2x `uiclick 1118 629`), `zoom_reset.script` (`1195 629`, depois `1155 629`), `wait 2` após cada clique; usados sem ajuste em C3 e C4 |
| R1 | Novos `kZoomSteps`, `zoom_step`, `ZoomControlLayout`, `zoom_control_layout`, `zoom_control`; `// zoom badge` removido | OK | `src/ui/ui.cppm:598`, `:601`, `:611`, `:617`, `:632`, chamada em `:831`; bloco antigo aparece só como linhas removidas no diff |
| R2 | Decisões: hit-test manual, degrau pela porcentagem arredondada, largura fixa do texto, clique no pressionar | OK | `src/ui/ui.cppm:638-647` (`IsMouseHoveringRect` + `IsMouseClicked`), `:634` (`std::round`), `:621` (`"000%"`). Ida e volta `+ + − −` termina em `100%` (`/tmp/b3f1_trip.png`) |
| R3 | Documentação de código: comentário em cada símbolo novo e nos porquês; scripts com cabeçalho `#` | OK | Comentários `//` em inglês acima de `:598`, `:601`, `:611`, `:617`, `:632` e em `:620`, `:633`, `:638`, `:783`; os três scripts abrem com duas linhas `#`. Sem código comentado nem lógica além do pedido |
| R4 | Reset difere da base em bytes só por tooltip, hover e fps; circuito visualmente igual | OK | Ver C4. Há ainda 19 pixels de antialias no rótulo `Half adder` que o relatório não citou; não é perceptível |
| R5 | Pendências declaradas (fantasma segue o cursor sob o controle; `0`/`View > Reset zoom` não mantêm o centro; controle cobre o circuito no canto) | OK | `/tmp/b3f1_place.png`: fantasma do AND sob o controle, nada colocado. `/tmp/b3f1_key0.png`: `100%` com o circuito deslocado em relação à base (`:1369`, `:1516` fixam só `cam.zoom`, código anterior à fase). `/tmp/b3f1_base.png`: controle sobre a saída `Carry` |
| R6 | Escopo: a fase tocou só `src/ui/ui.cppm` e `tests/ui/` | OK | `git diff --stat -- src/ui` → `ui.cppm | 95` (+86/-9), todo o diff é do controle de zoom; `tests/ui/` não rastreado com os 3 scripts; `src/render`, `docs`, `CHANGELOG.md` sem diff. `git status --short` igual antes e depois das execuções |

## Falhas e lacunas
- Nenhuma falha. Nenhum critério ficou sem cobertura no relatório.
- `src/editor/editor.cppm` e `tests/test_editor.cpp` aparecem modificados em `git status` (`move_circuit`, 21:00:13), em pasta que esta fase não podia mexer. Não são desta fase: estão declarados em `_plan/Retorno/Bloco_02/Fase_01.md` e o relatório desta fase não os reivindica. O total `128 checks` de `test_editor` já inclui esse teste.
- `.gitignore`, `README.md` e `src/app/app.cppm` modificados vêm de antes (Bloco 01 · Fase 01).
- Observações sem peso de falha: os pixels dos scripts valem só para o layout atual e `--scale 1` (o relatório avisa); na escala 2 e no canto do demo o controle cobre parte do circuito (previsto nas Premissas).

## Não verificado
- Botão direito sobre o controle em execução: a linguagem de script não tem comando de botão direito. Conferido só no código (`src/ui/ui.cppm:785`, `:790`).
- Ausência de avisos do compilador em `ui.cppm`: o build já estava em dia (`Nothing to be done`); recompilar exigiria `make clean` ou tocar no fonte. O relatório não afirma "sem aviso".
- Comportamento com janela visível e mouse real (hover, tooltip, arrasto começando sobre o controle): o pedido só exige o caso `--hidden`.
