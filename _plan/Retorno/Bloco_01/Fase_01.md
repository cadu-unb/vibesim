# Retorno · Bloco 01 · Fase 01

Status: implementada

## O que foi feito
- `src/app/app.cppm`:
  - `Args`: novo campo `double scale = 0` (≤ 0 = usa a escala do monitor).
  - `App::run`: `ws.ui_scale = args_.scale > 0 ? float(args_.scale) : platform::content_scale();` (único ponto onde a escala nasce, antes de `load_fonts`).
  - `run_app`: nova opção `--scale S` (lida com `std::atof`; valor não numérico vira 0 e é ignorado, assim como ≤ 0).
  - `--help`: primeira linha do uso ganhou `[--scale S]`.
  - `run_script`: novo comando `uiclick PX PY` ao lado de `click`: posiciona o mouse no pixel de janela e enfileira aperta/solta em `script_queue_` (um por quadro, mesmo padrão do `click`).
- `README.md`: linha das opções de captura ganhou `[--scale S]`; lista de comandos de script ganhou `uiclick PX PY` (window pixels, reaches panels and the toolbar).

## Documentação de código
- `src/app/app.cppm`: comentário no campo `Args::scale`, comentário de porquê na atribuição de `ws.ui_scale`, comentário em `--scale` (não numérico = ignorado) e `uiclick` acrescentado ao bloco de comentário que lista os comandos de script acima de `run_script`. Estilo do arquivo (`//`, inglês).
- Exceções: nenhuma (não há função, classe ou componente público novo).

## Estruturas de dados
- Estrutura: `Args` (`src/app/app.cppm`) · Chave nova: `scale` (`double`) · Valores controlados: `> 0` = escala fixa; `≤ 0` = escala do monitor · Origem única de: escala pedida na linha de comando. `ws.ui_scale` continua sendo a única escala usada pela interface.

## Bateria de testes (um item por linha do checklist)

Rodado no WSL (Ubuntu), raiz do repositório, com `GALLIUM_DRIVER=d3d12`.

| # | Item do checklist | Resultado | Comando → saída |
|---|---|---|---|
| 1 | Build e testes | passou | `make -j$(nproc) CXX=g++-15; echo $?` → `0` (a compilação de `app.cppm` e o link rodaram sem aviso; na repetição, `Nothing to be done for 'all'`). `make test CXX=g++-15; echo $?` → `0`; linhas finais: `97 checks passed, 0 failed` e `103 checks passed, 0 failed` |
| 2 | `--help` contém `--scale` | passou | `./vibesim --help` → `usage: vibesim [file.vsim] [--demo] [--light] [--run] [--scale S]` + 2 linhas inalteradas |
| 3 | Capturas com `--scale 1` e `--scale 2` | passou | `./vibesim --gallery --scale 1 --screenshot /tmp/b1f1_s1.png --frames 8 --size 1500x900 --hidden` → `wrote /tmp/b1f1_s1.png (1500x900)`; idem `--scale 2` → `wrote /tmp/b1f1_s2.png (1500x900)`. `file` → ambos `PNG image data, 1500 x 900, 8-bit/color RGBA`, 5401378 bytes. Abertos: em `s1` a paleta `Components` mostra `XOR` (vai até `XNOR`); em `s2` o texto é bem maior e a paleta acaba em `Tunnel` / início de `Probe`, sem `XOR` |
| 4 | `uiclick 58 768` seleciona `half adder` | passou | script `/tmp/b1f1_click.script` (`uiclick 58 768`, `wait 3`); `./vibesim --gallery --scale 1 --script /tmp/b1f1_click.script --screenshot /tmp/b1f1_click.png --frames 30 --size 1500x900 --hidden` → `wrote /tmp/b1f1_click.png (1500x900)`. Aberto: linha `half adder` destacada no painel `Circuits`, etiqueta no topo do canvas `half adder` (em `s1`, sem script, é `gallery`). Coordenada (58, 768) usada sem ajuste |
| 5 | Só `src/app/app.cppm` e `README.md` alterados | passou | `git status --short` → ` M .gitignore`, ` M README.md`, ` M src/app/app.cppm` (`.gitignore` já estava alterado antes; `_plan/Retorno/` é deste relatório). `git diff --stat -- src/sim src/io` → vazio |

Fumaça extra (premissa do valor inválido): `--scale abc` e a execução sem `--scale` geram capturas que diferem em ~360 pixels de 1.350.000; duas execuções idênticas sem `--scale` diferem entre si em ~290 pixels (contador de fps na barra de status). Ou seja, valor inválido cai na escala do monitor (1 nesta máquina).

## Pendências / dúvidas
- `git status --short` rodado pelo WSL não listou `third_party/imgui/backends/vulkan/generate_spv.sh` nem `vibesim.jpg` como alterados (a fase diz que já estavam); provável diferença de fim de linha/modo entre git do Windows e do WSL. Não afeta a fase.
- Capturas não são idênticas byte a byte entre execuções por causa do contador de fps na barra de status; quem comparar imagens nas próximas fases deve ignorar essa região.
- `--help` continua sem listar `--gallery`, `--zoom`, `--center`, `--script`, `--stats` (já era assim; fora do pedido).
- `README.md` mudou comando que o usuário toca (`--scale`, `uiclick`); `documentar_manual` está desligado, então nada a fazer em `docs/`.
