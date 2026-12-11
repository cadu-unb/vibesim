# Bloco 01 · Fase 05: Alvos de clique por nome nos scripts

Status: pendente

## Pedido

Os scripts de captura clicam na interface com `uiclick PX PY` (pixels de janela). Isso quebra a cada mudança de layout: um botão a mais na barra, um menu novo ou outra escala de interface desloca tudo, e os scripts guardados em `tests/ui/` passam a clicar no lugar errado. Criar cliques **por nome**:

1. **Registro de alvos.** A interface (`src/ui/ui.cppm`) guarda, a cada quadro, um mapa `nome → retângulo na tela` dentro de `Workspace`. Uma função auxiliar registra o retângulo do último item ImGui desenhado (`ImGui::GetItemRectMin/Max`) ou um retângulo dado, sob um nome. O mapa é esvaziado no começo de cada quadro.
2. **Comando de script.** Em `run_script` (`src/app/app.cppm`), `uiclick @nome` move o mouse para o centro do retângulo registrado com esse nome e clica, pelo mesmo caminho do `uiclick PX PY`. Nome não registrado no quadro: imprime `script: unknown target '<nome>'` na saída de erro e segue para a próxima linha. `uiclick PX PY` continua funcionando.
3. **Nomes iniciais** (o que já existe na tela hoje):

| Nome | Alvo |
|---|---|
| `menu.File`, `menu.Edit`, `menu.Simulate`, `menu.View` | títulos dos menus |
| `tool.select`, `tool.wire`, `tool.poke`, `tool.run`, `tool.tick`, `tool.reset`, `tool.undo`, `tool.redo`, `tool.rotate`, `tool.tidy`, `tool.arrange`, `tool.fit` | botões da barra de ferramentas |
| `palette.<TypeInfo.name>` (ex.: `palette.AND`, `palette.Input Pin`) | itens da paleta `Components` |
| `circuit.<nome do circuito>` (ex.: `circuit.half adder`) | linhas do painel `Circuits` |
| `circuits.add`, `circuits.setmain` | botões do painel `Circuits` |
| `zoom.out`, `zoom.label`, `zoom.in` | controle de zoom do canvas |

   O nome vai até o fim da linha do script, então pode ter espaços.
4. **Converter os scripts existentes** em `tests/ui/` (`zoom_in.script`, `zoom_out2.script`, `zoom_reset.script`) para `uiclick @zoom.in`, `uiclick @zoom.out`, `uiclick @zoom.label`, sem pixels.
5. Acrescentar `uiclick @name` à lista de comandos de script do `README.md`.

## Premissas

- Resolvido pelo planejador, sem consulta: é detalhe interno de teste. Motivo: os scripts de pixel já foram apontados como frágeis no retorno da fase do zoom, e as próximas fases mudam a barra, o painel `Circuits` e a barra de menu.
- Item de menu aberto, botão e linha de lista são itens ImGui comuns: basta registrar logo depois de desenhar. O controle de zoom não é item ImGui (é desenhado à mão); registra os três retângulos que ele já calcula.
- Só entra o que **já existe** na tela. Botões e menus criados por fases futuras registram os próprios nomes na fase em que nascem.
- O registro custa uma inserção em mapa por item, por quadro; a paleta tem cerca de 60 itens. Motivo para não esconder atrás de uma opção: é barato e mantém um caminho só.
- **Decisão do usuário (2026-12-10):** interface em inglês; os nomes dos alvos usam os rótulos em inglês.
- Idioma do código e dos comentários: inglês.

## Depende de

- Bloco 01 · Fase 01 (`uiclick`, `--scale`).
- Bloco 03 · Fase 01 (controle de zoom e os três scripts em `tests/ui/`), já aprovada.

## Escopo

- Pode mexer: `src/ui/ui.cppm`, `src/app/app.cppm` (só `run_script`), `tests/ui/`, `README.md` (lista de comandos de script).
- Não mexer: `src/sim/`, `src/io/`, `src/model/`, `src/editor/`, `src/render/`, formato `.vsim`, `docs/`, `CHANGELOG.md`. Sem `git add`, commit, push ou stash.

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
- [ ] 2. `grep -E 'uiclick +[0-9]' tests/ui/zoom_*.script` não imprime nada: os três scripts `tests/ui/zoom_*.script` usam só `uiclick @zoom.in`, `@zoom.out`, `@zoom.label` e `wait`.
- [ ] 3. `./vibesim --demo --scale 1 --zoom 14 --center 0,0 --script tests/ui/zoom_in.script --screenshot /tmp/b1f5_in.png --frames 40 --size 1500x900 --hidden` mostra `150%` no controle de zoom. O **mesmo script** com `--scale 2` em `/tmp/b1f5_in_s2.png` também mostra `150%` (com pixels fixos isso não funcionaria).
- [ ] 4. Com `/tmp/b1f5_names.script` contendo `uiclick @circuit.half adder`, `wait 2`, `uiclick @palette.AND`, `wait 2`, `uiclick @tool.wire`, `wait 2`, o comando `./vibesim --gallery --scale 1 --script /tmp/b1f5_names.script --screenshot /tmp/b1f5_names.png --frames 40 --size 1500x900 --hidden` gera um PNG em que a etiqueta do canvas diz `half adder` e o botão `Wire` da barra está destacado (o clique em `AND` foi desfeito pela troca de ferramenta; o que se confere é que nenhum dos três nomes gerou erro na saída do comando).
- [ ] 5. Com `/tmp/b1f5_bad.script` contendo só `uiclick @no.such.target`, o mesmo comando imprime `script: unknown target 'no.such.target'` e ainda gera o PNG.
- [ ] 6. `git diff --stat -- src/sim src/io src/model src/editor` não imprime nada novo nesta fase.
