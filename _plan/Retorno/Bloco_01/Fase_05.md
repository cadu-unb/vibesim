# Retorno · Bloco 01 · Fase 05

Status: implementada

## O que foi feito
- `src/ui/ui.cppm`:
  - novo `struct TargetRect { ImVec2 min, max; }` e campo `Workspace::targets` (`std::unordered_map<std::string, TargetRect>`), esvaziado no começo de `draw_ui`;
  - `mark_target(ws, name, min, max)` (retângulo dado) e `mark_target(ws, name)` (último item ImGui; só registra se o item está visível);
  - `tool_button` passou a receber `Workspace&` e o nome do alvo e registra o botão; as 12 chamadas da barra passam `tool.select` ... `tool.fit` (`tool.run` vale para o rótulo `Run` e `Pause`);
  - novo `bar_menu(ws, label)` no lugar de `ImGui::BeginMenu` para os 4 menus de topo: registra `menu.<label>`;
  - paleta: `palette.<TypeInfo.name>` depois de cada `Selectable` de tipo;
  - painel `Circuits`: `circuits.add`, `circuits.setmain` e `circuit.<nome>` (o resultado do botão/linha passou para uma variável local para o registro vir logo depois do item; comportamento igual);
  - controle de zoom: a lambda `button` recebe o nome e registra `zoom.out`, `zoom.label`, `zoom.in` com os retângulos que já calculava.
- `src/app/app.cppm` (`run_script`): `uiclick @nome` lê o nome até o fim da linha (espaço/CR final removido), procura em `ws.targets`, clica no centro pelo mesmo caminho do `uiclick PX PY`; nome ausente imprime `script: unknown target '<nome>'` em stderr e segue. Comentário da lista de comandos atualizado.
- `tests/ui/zoom_in.script`, `zoom_out2.script`, `zoom_reset.script`: convertidos para `@zoom.in` / `@zoom.out` / `@zoom.label`; comentário de "pixels válidos para..." trocado pelo ponto de partida (100%).
- `README.md`: `uiclick @name` na lista de comandos de script.

## Documentação de código (se `etapas.documentar_codigo`)
- `src/ui/ui.cppm`: comentário em `TargetRect`, `Workspace::targets`, nas duas `mark_target`, em `tool_button` e em `bar_menu`. `src/app/app.cppm`: linha nova no comentário de comandos de `run_script`. Estilo do repo (`//`, inglês). Exceções: nenhuma.

## Estruturas de dados (se criou ou alterou alguma)
- Estrutura: `Workspace::targets` (`src/ui/ui.cppm`), mapa em memória, reconstruído a cada quadro, não serializado.
  - Chave: nome do alvo, `<grupo>.<item>`. Grupos (conjunto fechado): `menu`, `tool`, `palette`, `circuit`, `circuits`, `zoom`.
  - Valores controlados: `menu.{File,Edit,Simulate,View}`; `tool.{select,wire,poke,run,tick,reset,undo,redo,rotate,tidy,arrange,fit}`; `circuits.{add,setmain}`; `zoom.{out,label,in}`. Abertos, derivados de dado existente: `palette.<TypeInfo.name>` (origem: `kTypes` em `src/model/registry.cppm`), `circuit.<Circuit.name>` (origem: `ed.proj.circuits`).
  - Valor: `TargetRect { min, max }`, pixels de janela.
  - Origem única de: posição na tela de cada alvo clicável por nome; escrita só por `mark_target`, lida só por `run_script`.

## Bateria de testes (um item por linha do checklist)

Rodado no WSL (`bash -l /tmp/b1f5_run.sh`), `GALLIUM_DRIVER=d3d12`. Todo comando de captura também imprime `Dropped Escape call with ulEscapeCode : 0x03007703` (mensagem do driver, já existia).

| # | Item do checklist | Resultado | Comando → saída |
|---|---|---|---|
| 1 | build e testes | passou | `make -j$(nproc) CXX=g++-15` → `build exit=0`; `make test CXX=g++-15; echo $?` → `0`, `grep -c FAIL` → `0` (`1418 checks passed, 0 failed`) |
| 2 | scripts sem pixels | passou | `grep -E 'uiclick +[0-9]' tests/ui/zoom_*.script` → nada (exit 1) |
| 3 | `zoom_in.script` em `--scale 1` e `--scale 2` | passou | comando do checklist → `wrote /tmp/b1f5_in.png (1500x900)`, PNG aberto: controle mostra `150%`; com `--scale 2` → `wrote /tmp/b1f5_in_s2.png`, PNG aberto: `150%` |
| 4 | `circuit.half adder`, `palette.AND`, `tool.wire` | passou | comando do checklist → só `wrote /tmp/b1f5_names.png (1500x900)`, nenhuma linha `script:`; PNG aberto: etiqueta do canvas `half adder`, botão `Wire` destacado |
| 5 | alvo inexistente | passou | mesmo comando com `/tmp/b1f5_bad.script` → `script: unknown target 'no.such.target'` e `wrote /tmp/b1f5_bad.png (1500x900)` |
| 6 | nada fora do escopo | passou | `git diff --stat -- src/sim src/io src/model src/editor` → vazio |

Fumaça extra:
- `zoom_out2.script` → `/tmp/b1f5_out2.png` mostra `50%`; `zoom_reset.script` → `/tmp/b1f5_reset.png` mostra `100%`.
- `uiclick 1195 629` (pixels, `/tmp/b1f5_px.script`) → `/tmp/b1f5_px.png` mostra `150%`: o formato antigo continua funcionando.
- `/tmp/b1f5_all.script` com os outros 21 nomes (4 menus, 9 ferramentas restantes, `palette.Input Pin`, `circuits.add`, `circuits.setmain`, 3 de zoom) em `--demo` → nenhuma linha `unknown target`. Confere só que os nomes estão registrados; o efeito de cada clique não foi conferido um a um.
- `uiclick @menu.Simulate` com `--scale 2` → `/tmp/b1f5_menu.png` mostra o menu `Simulate` aberto.

## Pendências / dúvidas
- Decisão tomada sem estar no pedido: item ImGui fora da área visível (ex.: item da paleta rolado para fora) **não** é registrado, então o script recebe `unknown target` em vez de clicar no que estiver por cima. Itens parcialmente visíveis são registrados e o clique vai no centro do retângulo inteiro.
- Os subcircuitos listados na paleta (seção `Subcircuits`) não ganharam nome: a tabela do pedido só cita `palette.<TypeInfo.name>`.
- Dois circuitos com o mesmo nome dariam o mesmo `circuit.<nome>` (vale o último desenhado). Não verifiquei se o editor impede nomes repetidos.
- `menu.<label>` usa um retângulo calculado antes de `BeginMenu` (posição do cursor + largura do texto), não o retângulo do item: com o menu aberto, o último item ImGui é a janela do popup. O centro cai sobre o título (conferido para `Simulate` em escala 2 e sem erro para os quatro em escala 1).
- `git status` no WSL mostra também `third_party/imgui/backends/vulkan/generate_spv.sh` (só modo 644 → 755) e `vibesim.jpg` (0 linhas, mesmo tamanho) como modificados. Não toquei em nenhum dos dois (datas de 2026-12-10); parece artefato de git Windows x WSL. Fora do escopo.
- O `docs/` (manual) não cita comandos de script; nada a atualizar ali nesta fase.
