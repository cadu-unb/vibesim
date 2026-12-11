# Bloco 02 · Fase 04: Atalhos de componente na barra (pinos, NOT, AND, OR)

Status: pendente

## Pedido

O Logisim tem, na barra de ferramentas, atalhos para os componentes mais usados. Acrescentar à barra do VibeSim (`toolbar`, `src/ui/ui.cppm`) cinco botões de atalho, nesta ordem: `Input Pin`, `Output Pin`, `NOT`, `AND`, `OR`.

1. Posição: logo depois do grupo de ferramentas (`Select`, `Wire`, `Poke`), separados dele e do grupo seguinte (`Run`...) pelo mesmo espaço que já separa os grupos.
2. Cada botão usa o **ícone do próprio tipo de componente** (os mesmos da paleta, já existentes no módulo de ícones por `CompType`), desenhado pela função de desenho com `ImDrawList` já existente. Mesmo tamanho dos outros botões da barra.
3. Clique: `ed.begin_place(tipo)`, igual a clicar no item da paleta.
4. O botão fica destacado enquanto a ferramenta atual for `Tool::Place` com `ed.proto.type` igual ao tipo dele.
5. Tooltips em inglês: `Place Input Pin`, `Place Output Pin`, `Place NOT`, `Place AND`, `Place OR`.
6. Guardar em `tests/ui/toolbar_and.script` o script do item 3 do checklist: `uiclick PX PY` sobre o atalho `AND`, `wait 2`, depois `click 0 0` (coordenadas de mundo do canvas) e `wait 2`. Válido para `--scale 1 --size 1500x900 --empty`.

## Premissas

- **Cliques por nome, não por pixel.** O comando de script `uiclick @nome` já existe (Bloco 01 · Fase 05). Esta fase registra os cinco atalhos como `shortcut.Input Pin`, `shortcut.Output Pin`, `shortcut.NOT`, `shortcut.AND`, `shortcut.OR`. Onde este arquivo fala em `uiclick PX PY`, usar `uiclick @nome` (`tests/ui/toolbar_and.script` começa com `uiclick @shortcut.AND`).
- **Decisão do usuário (2026-12-10):** ícones vetoriais próprios desenhados com `ImDrawList`; nada copiado do Logisim (GPL).
- **Decisão do usuário (2026-12-10):** interface em inglês.
- Só estes cinco atalhos. Motivo: são os que as prints do Logisim mostram (pino de entrada, pino de saída, NOT, AND, OR); a ferramenta de texto do Logisim já existe como componente `Text` na paleta.
- `--empty` abre um projeto vazio também em modo de captura (em `src/app/app.cppm`, `--empty` é testado antes do padrão `demo`).

## Depende de

- Bloco 02 · Fase 03 (barra com ícones).
- Bloco 01 completo.

## Escopo

- Pode mexer: `src/ui/ui.cppm`, `tests/ui/`.
- Não mexer: `src/sim/`, `src/io/`, `src/model/`, `src/editor/`, `src/render/`, `src/app/`, formato `.vsim`, `docs/`, `CHANGELOG.md`. Nenhum arquivo de imagem novo. Sem `git add`, commit, push ou stash.

## Como rodar (terminal Ubuntu/WSL, raiz do repositório)

```bash
cd ~/github/vibesim
make -j$(nproc) CXX=g++-15
make test CXX=g++-15
export GALLIUM_DRIVER=d3d12
```

Capturas vão para `/tmp` (do WSL), nunca para dentro do repositório. Pelo Windows, o mesmo arquivo é `\\wsl.localhost\Ubuntu\tmp\<nome>.png`. O verificador abre cada PNG com a ferramenta de leitura de imagem. Captura que não gera arquivo ou sai vazia = REPROVADO.

## Checklist de verificação (critérios de aceite)

> Base para seguir em frente: a próxima fase só começa depois que todos estes itens forem confirmados em `Verificacao`. O planejador só escreve a lista; quem confere é o verificador.

- [ ] 1. `make -j$(nproc) CXX=g++-15` termina sem erro; `make test CXX=g++-15; echo $?` imprime `0`, sem `FAIL`.
- [ ] 2. `./vibesim --empty --scale 1 --screenshot /tmp/b2f4_base.png --frames 8 --size 1500x900 --hidden`: depois dos três botões de ferramenta há cinco botões, nesta ordem, com: quadrado com ponto verde, círculo com ponto verde, triângulo com bolha, forma em D, forma de OR com ponta. Nenhum deles está destacado. A barra continua em uma linha e nenhum botão ficou cortado.
- [ ] 3. `./vibesim --empty --scale 1 --script tests/ui/toolbar_and.script --screenshot /tmp/b2f4_and.png --frames 40 --size 1500x900 --hidden`: o canvas mostra uma porta AND colocada e a barra de status diz `1 components` (em `/tmp/b2f4_base.png` dizia `0 components`).
- [ ] 4. Com um script igual ao do item 3 mas sem as linhas `click 0 0` e o `wait` final (o verificador cria em `/tmp/b2f4_sel.script`), a captura `/tmp/b2f4_sel.png` mostra o atalho `AND` destacado na barra e o item `AND` da paleta selecionado; `Select` não está destacado.
- [ ] 5. Os comandos do item 2 com `--light` em `/tmp/b2f4_light.png` e com `--scale 2` em `/tmp/b2f4_s2.png`: os cinco ícones são visíveis no tema claro; na escala 2 todos os botões da barra ainda cabem em 1500 px de largura, sem sobreposição.
- [ ] 6. `git diff --stat -- src/sim src/io src/model src/app` não imprime nada novo nesta fase e `git status --short` não lista arquivo de imagem novo.
