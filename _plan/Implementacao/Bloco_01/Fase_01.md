# Bloco 01 · Fase 01: Apoio de captura (`--scale` e `uiclick`)

Status: pendente

## Pedido

As fases seguintes são conferidas por capturas de tela. Faltam duas coisas para isso:

1. Opção de linha de comando `--scale S` (número, ex.: `1`, `1.5`, `2`): fixa a escala de interface (`ws.ui_scale`) em `S`, no lugar do valor lido do monitor. Sem a opção, tudo fica como hoje.
2. Comando de script `uiclick PX PY`: move o mouse para o pixel de janela `(PX, PY)` e faz um clique esquerdo. O comando `click X Y` que já existe usa coordenadas de mundo do canvas e não alcança painéis nem a toolbar.

Atualizar o texto de `--help` com `--scale S` e a linha de opções de captura do `README.md` com `--scale S` e `uiclick PX PY`.

## Premissas

- A escala hoje vem de `platform::content_scale()` em `src/app/app.cppm` (`ws.ui_scale = platform::content_scale();`, logo antes de `load_fonts`). `--scale` substitui esse valor ali. Motivo: é o único ponto onde a escala nasce.
- `uiclick` entra em `run_script`, em `src/app/app.cppm`, ao lado de `click`, reaproveitando a fila `script_queue_` (aperta num quadro, solta no seguinte). Motivo: mesmo padrão do `click`.
- Valor inválido em `--scale` (≤ 0 ou não numérico) é ignorado e vale a escala do monitor. Motivo: não quebrar a abertura do app.
- Idioma dos textos novos: inglês, como o resto do app.

## Depende de

- nada

## Escopo

- Pode mexer: `src/app/app.cppm`, `README.md` (só a linha das opções de captura e a lista de comandos de script).
- Não mexer: `src/sim/`, `src/io/`, `src/model/`, `src/ui/`, `src/render/`, `tests/`, formato `.vsim`, `docs/`, `CHANGELOG.md`. Sem `git add`, commit, push ou stash.

## Como rodar (terminal Ubuntu/WSL, raiz do repositório)

```bash
cd ~/github/vibesim
make -j$(nproc) CXX=g++-15
make test CXX=g++-15
export GALLIUM_DRIVER=d3d12
```

Capturas vão para `/tmp` (do WSL), nunca para dentro do repositório. Pelo Windows, o mesmo arquivo é `\\wsl.localhost\Ubuntu\tmp\<nome>.png`.

## Checklist de verificação (critérios de aceite)

> Base para seguir em frente: a próxima fase só começa depois que todos estes itens forem confirmados em `Verificacao`. O planejador só escreve a lista; quem confere é o verificador.

- [ ] 1. `make -j$(nproc) CXX=g++-15` termina sem erro e `make test CXX=g++-15; echo $?` imprime `0`, com a última linha de cada teste no formato `N checks passed, 0 failed`.
- [ ] 2. `./vibesim --help` imprime um texto de uso que contém `--scale`.
- [ ] 3. `./vibesim --gallery --scale 1 --screenshot /tmp/b1f1_s1.png --frames 8 --size 1500x900 --hidden` e o mesmo comando com `--scale 2` e `/tmp/b1f1_s2.png` geram dois PNG de 1500x900 não vazios. O verificador abre os dois: em `s1`, a paleta `Components` mostra o item `XOR`; em `s2`, o texto da interface é visivelmente maior e o item `XOR` **não** aparece na paleta (não cabe mais na altura).
- [ ] 4. Com o arquivo `/tmp/b1f1_click.script` contendo as duas linhas `uiclick 58 768` e `wait 3`, o comando `./vibesim --gallery --scale 1 --script /tmp/b1f1_click.script --screenshot /tmp/b1f1_click.png --frames 30 --size 1500x900 --hidden` gera um PNG em que a linha `half adder` do painel `Circuits` está destacada e a etiqueta no topo do canvas diz `half adder` (sem o script, diz `gallery`). Se o pixel (58, 768) não cair sobre a linha `half adder`, o verificador ajusta a coordenada olhando `/tmp/b1f1_s1.png` e registra a que usou.
- [ ] 5. `git status --short` lista como alterados por esta fase só `src/app/app.cppm` e `README.md`, e `git diff --stat -- src/sim src/io` não imprime nada. Não contam, porque já estavam assim antes do ciclo: `.gitignore`, `third_party/imgui/backends/vulkan/generate_spv.sh`, `vibesim.jpg`, `_plan/`.
