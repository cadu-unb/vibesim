# Bloco 03 · Fase 01: Controle de zoom clicável

Status: pendente

## Pedido

O canvas mostra o zoom só como texto (`51%`) no canto inferior direito (bloco `// zoom badge` em `canvas_window`, `src/ui/ui.cppm`). O Logisim tem uma caixa `100%` com setas. Trocar o texto por um controle clicável, no mesmo canto:

`[−] 100% [+]`

1. `+` leva o zoom ao **próximo degrau acima** do zoom atual; `−`, ao próximo degrau abaixo. Degraus, em porcentagem: `25, 50, 75, 100, 150, 200, 300, 400`. Exemplos: de 51% o `+` vai a 75% e o `−` a 50%; de 100% o `+` vai a 150%.
2. Clique no texto da porcentagem volta a `100%`.
3. No degrau mais alto o `+` fica desativado (cinza); no mais baixo, o `−`.
4. O zoom dos botões é feito em torno do **centro do canvas**: o ponto do mundo no centro continua no centro.
5. Clique no controle **não chega ao canvas**: não coloca componente, não começa fio, não muda seleção.
6. Tooltips em inglês: `Zoom out`, `Zoom in`, `Reset zoom to 100%`.
7. Roda do mouse, pinça, `F` (ajustar), `0` (100%) e o menu `View` continuam como hoje.
8. Guardar em `tests/ui/` os três scripts de clique do checklist: `zoom_in.script` (um clique em `+`), `zoom_out2.script` (dois cliques em `−`), `zoom_reset.script` (um clique em `+`, depois um clique no texto da porcentagem). Usam `uiclick PX PY` (pixels de janela) e `wait 2` entre cliques; válidos para `--demo --scale 1 --size 1500x900 --zoom 14 --center 0,0`.

## Premissas

- 100% corresponde a `ws.cam.zoom == 14` (o texto atual é `ws.cam.zoom / 14 * 100`).
- O controle fica no canto inferior direito do canvas, onde o texto está hoje. Motivo: não colide com nada; no Logisim ele fica sob o painel esquerdo, que aqui é ocupado pelo painel `Circuits`. Fácil de mudar depois.
- `−` e `+` são desenhados com texto ou com linhas do `ImDrawList`, direto em `ui.cppm`, sem depender do módulo de ícones. Motivo: esta fase não depende do bloco de ícones.
- Tamanhos em pixels multiplicados por `ws.ui_scale`.
- A opção `--zoom Z --center x,y` fixa a câmera no quadro 3 da captura; scripts começam no quadro 5, então os cliques agem sobre o zoom já fixado.
- O comando de script `uiclick PX PY` e a opção `--scale S` já existem (Bloco 01 · Fase 01).
- **Decisão do usuário (2026-12-10):** interface em inglês.

## Depende de

- Bloco 01 · Fase 01 (`--scale` e `uiclick`).

## Escopo

- Pode mexer: `src/ui/ui.cppm`, `tests/ui/` (scripts de clique).
- Não mexer: `src/sim/`, `src/io/`, `src/model/`, `src/editor/`, `src/render/`, `src/app/`, formato `.vsim`, `docs/`, `CHANGELOG.md`. Sem `git add`, commit, push ou stash.

## Como rodar (terminal Ubuntu/WSL, raiz do repositório)

```bash
cd ~/github/vibesim
make -j$(nproc) CXX=g++-15
make test CXX=g++-15
export GALLIUM_DRIVER=d3d12
```

Capturas vão para `/tmp` (do WSL), nunca para dentro do repositório. Pelo Windows, o mesmo arquivo é `\\wsl.localhost\Ubuntu\tmp\<nome>.png`. O verificador abre cada PNG com a ferramenta de leitura de imagem. Captura que não gera arquivo ou sai vazia = REPROVADO.

Comando-base das capturas desta fase (chamado de BASE abaixo):

```bash
./vibesim --demo --scale 1 --zoom 14 --center 0,0 --frames 40 --size 1500x900 --hidden
```

## Checklist de verificação (critérios de aceite)

> Base para seguir em frente: a próxima fase só começa depois que todos estes itens forem confirmados em `Verificacao`. O planejador só escreve a lista; quem confere é o verificador.

- [ ] 1. `make -j$(nproc) CXX=g++-15` termina sem erro; `make test CXX=g++-15; echo $?` imprime `0`, sem `FAIL`.
- [ ] 2. BASE com `--screenshot /tmp/b3f1_base.png`: no canto inferior direito do canvas aparecem um botão `−`, o texto `100%` e um botão `+`, nessa ordem. O verificador anota o texto de contagem de componentes da barra de status.
- [ ] 3. BASE com `--script tests/ui/zoom_in.script --screenshot /tmp/b3f1_in.png`: o texto passa a `150%` e os componentes do canvas aparecem maiores que em `/tmp/b3f1_base.png`. BASE com `--script tests/ui/zoom_out2.script --screenshot /tmp/b3f1_out.png`: o texto passa a `50%` e os componentes aparecem menores.
- [ ] 4. BASE com `--script tests/ui/zoom_reset.script --screenshot /tmp/b3f1_reset.png`: o texto volta a `100%` e o canvas fica igual ao de `/tmp/b3f1_base.png`.
- [ ] 5. Clique não vaza para o canvas: com um script criado pelo verificador em `/tmp/b3f1_place.script` (linha `place AND`, depois a mesma linha `uiclick` de `tests/ui/zoom_in.script`, depois `wait 2`), a captura `/tmp/b3f1_place.png` mostra `150%` e a contagem de componentes da barra de status é a mesma anotada no item 2.
- [ ] 6. BASE com `--light` em `/tmp/b3f1_light.png` e com `--scale 2` (no lugar de `--scale 1`) em `/tmp/b3f1_s2.png`: o controle é legível no tema claro; na escala 2 ele cresce com o texto e continua inteiro dentro do canvas. `git diff --stat -- src/sim src/io src/model src/app` não imprime nada novo nesta fase.
