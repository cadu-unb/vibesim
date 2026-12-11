# Bloco 02 · Fase 03: Barra de ferramentas com ícones

Status: pendente

## Pedido

A barra de ferramentas (`toolbar`, `src/ui/ui.cppm`) tem 12 botões só com texto: `Select`, `Wire`, `Poke`, `Run`/`Pause`, `Tick`, `Reset`, `Undo`, `Redo`, `Rotate`, `Tidy`, `Arrange`, `Fit`, mais a caixa de frequência. Trocar o texto de cada botão por **ícone**, como no Logisim:

1. Criar 13 ícones de interface (o botão de rodar tem dois: `Run` e `Pause`) no módulo de ícones já existente (criado no Bloco 01: primitivas em grade 16×16, sem ImGui, com enumeração de ícones de interface), conforme a tabela abaixo.
2. `tool_button` (ou uma variante) passa a desenhar o ícone com a função de desenho com `ImDrawList` já existente. Botão quadrado, lado igual a `ImGui::GetFrameHeight()` mais o respiro de hoje.
3. O **tooltip** de cada botão passa a começar pelo nome que antes era o rótulo, seguido do texto de hoje. Exemplo: `Select: select, move, draw wires from pins or wires, click inputs to toggle (1)`; `Undo (Ctrl+Z)`.
4. O botão ativo (ferramenta atual, relógio rodando) continua destacado como hoje.
5. A caixa de frequência, a ordem dos botões, os espaços entre grupos e as ações não mudam.
6. A folha `--icon-sheet` mostra os 13 ícones novos em células nomeadas.
7. Guardar em `tests/ui/toolbar_wire.script` o script de clique do item 4 do checklist (`uiclick PX PY` sobre o botão `Wire`, válido para `--scale 1 --size 1500x900`).

### Tabela de formas

Traço = cor de texto do tema. Desenhos próprios; servem de critério de aceite.

| Ícone | Forma |
|---|---|
| Select | seta de cursor inclinada, ponta para cima à esquerda |
| Wire | linha em L com um ponto cheio em cada ponta |
| Poke | mão em contorno com o dedo indicador estendido para cima |
| Run | triângulo "play" verde cheio |
| Pause | duas barras verticais |
| Tick | triângulo "play" pequeno seguido de uma barra vertical à direita |
| Reset | seta circular quase fechada |
| Undo | seta curva apontando para a esquerda |
| Redo | seta curva apontando para a direita |
| Rotate | quadrado pequeno com seta em arco de um quarto de volta por fora |
| Tidy | fio em degrau (três segmentos em ângulo reto) com estrela de quatro pontas num canto |
| Arrange | três caixas pequenas ligadas por linhas, da esquerda para a direita |
| Fit | quatro cantos em L formando uma moldura |

## Premissas

- **Cliques por nome, não por pixel.** O comando de script `uiclick @nome` já existe (Bloco 01 · Fase 05) e os botões da barra já estão registrados como `tool.select`, `tool.wire`, `tool.poke`, `tool.run`, `tool.tick`, `tool.reset`, `tool.undo`, `tool.redo`, `tool.rotate`, `tool.tidy`, `tool.arrange`, `tool.fit`. Os nomes continuam os mesmos depois da troca de texto por ícone. Onde este arquivo fala em `uiclick PX PY`, usar `uiclick @nome` (`tests/ui/toolbar_wire.script` = `uiclick @tool.wire`).
- **Decisão do usuário (2026-12-10):** ícones vetoriais próprios, descritos como dados e desenhados com `ImDrawList`. Nada copiado do Logisim (GPL); nenhum arquivo de imagem.
- **Decisão do usuário (2026-12-10):** interface em inglês; os tooltips ficam em inglês.
- Botões **só com ícone**, sem texto ao lado. Motivo: é o que as prints do Logisim mostram; o nome vai para o tooltip.
- `tests/test_icons.cpp` já percorre todos os ícones de interface de `0` ao `Count` (Fase 02 deste bloco); ícone novo sem desenho faz o teste falhar sem mudar o teste.
- A barra continua em uma linha. Motivo: a segunda e a terceira linha do Logisim tratam de aparência de circuito (fora do escopo) e de circuitos (já no painel `Circuits`).

## Depende de

- Bloco 02 · Fase 02 (ícones de interface no teste e na folha).
- Bloco 01 completo.

## Escopo

- Pode mexer: `src/ui/` (módulo de ícones e `ui.cppm`), `src/app/app.cppm` (só células da folha de ícones, se preciso), `tests/ui/`.
- Não mexer: `src/sim/`, `src/io/`, `src/model/`, `src/editor/`, `src/render/`, formato `.vsim`, `docs/`, `CHANGELOG.md`. Nenhum arquivo de imagem novo. Sem `git add`, commit, push ou stash.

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

- [ ] 1. `make -j$(nproc) CXX=g++-15` termina sem erro; `make test CXX=g++-15; echo $?` imprime `0`, sem `FAIL`. Prova prática da cobertura: numa **cópia das fontes fora do repositório** (ex.: `/tmp/b2f3_copia`, apagada ao fim), o verificador esvazia o ícone `Fit` (trocando a entrada dele na tabela por uma lista vazia), roda `make test CXX=g++-15` e vê código de saída diferente de `0`. O repositório não é editado.
- [ ] 2. `./vibesim --icon-sheet --scale 1 --screenshot /tmp/b2f3_sheet.png --frames 8 --size 1500x900 --hidden`: as 13 células de `Select` a `Fit` batem com a tabela de formas desta fase, linha por linha; nenhuma célula da folha mostra `MISSING`.
- [ ] 3. `./vibesim --demo --scale 1 --screenshot /tmp/b2f3_dark.png --frames 8 --size 1500x900 --hidden` e o mesmo com `--light` em `/tmp/b2f3_light.png`: a barra mostra 12 botões com ícone e **nenhum** com as palavras `Select`, `Wire`, `Poke`, `Run`, `Tick`, `Reset`, `Undo`, `Redo`, `Rotate`, `Tidy`, `Arrange`, `Fit`; a caixa de frequência (`4 Hz`) continua entre `Reset` e `Undo`; o botão `Select` está destacado; os ícones são visíveis nos dois temas.
- [ ] 4. `./vibesim --demo --scale 1 --script tests/ui/toolbar_wire.script --screenshot /tmp/b2f3_wire.png --frames 30 --size 1500x900 --hidden`: o destaque sai do botão da seta (`Select`) e vai para o botão do fio em L (`Wire`).
- [ ] 5. `./vibesim --demo --run --scale 1 --screenshot /tmp/b2f3_run.png --frames 8 --size 1500x900 --hidden`: o quarto botão mostra as duas barras de `Pause`, destacado, no lugar do triângulo de `Run`.
- [ ] 6. `./vibesim --demo --scale 2 --screenshot /tmp/b2f3_s2.png --frames 8 --size 1500x900 --hidden`: botões e ícones crescem na mesma proporção do texto do menu, sem sobreposição entre botões. `git status --short` não lista arquivo de imagem novo e `git diff --stat -- src/sim src/io src/model` não imprime nada.
