# Bloco 02 · Fase 02: Botões de circuito com ícone (`+` `↑` `↓` `✕`)

Status: pendente

## Pedido

O painel `Circuits` (`circuits_window`, `src/ui/ui.cppm`) tem hoje dois botões de texto: `+ Add` e `Set as main`. Trocar `+ Add` por uma linha de quatro botões só com ícone, como no Logisim:

| Botão | Ícone | Ação | Desativado quando |
|---|---|---|---|
| Adicionar | `+` verde | cria `circuitN` (mesma lógica do `+ Add` de hoje) | nunca |
| Subir | seta para cima | `ed.move_circuit(ed.view, -1)` | o circuito exibido é o primeiro da lista |
| Descer | seta para baixo | `ed.move_circuit(ed.view, +1)` | o circuito exibido é o último da lista |
| Remover | `✕` vermelho | `ed.delete_circuit(ed.view)` | só existe um circuito |

- Botão desativado aparece **cinza** (inclusive o ícone) e não responde ao clique.
- Tooltips em inglês: `Add circuit`, `Move circuit up`, `Move circuit down`, `Remove circuit`.
- O botão `Set as main` e o menu de contexto de cada circuito continuam como estão.
- Os quatro ícones entram no módulo de ícones já existente (criado no Bloco 01: primitivas em grade 16×16, sem ImGui, com ícones por `CompType` e ícones de interface como `Folder`), como ícones de interface. São desenhados pela mesma função de desenho com `ImDrawList` de `ui.cppm`.
- `tests/test_icons.cpp` passa a percorrer **todos** os ícones de interface (de `0` até o `Count` da enumeração deles) e falha se algum estiver vazio.
- A folha `--icon-sheet` mostra os ícones de interface em células extras, com nome, depois das de componentes.
- Guardar em `tests/ui/circuits_down.script` e `tests/ui/circuits_remove.script` os scripts de clique usados nos itens 3 e 4 do checklist (comando `uiclick PX PY`, pixels de janela, válidos para `--scale 1 --size 1500x900 --gallery`).

## Premissas

- **Cliques por nome, não por pixel.** O comando de script `uiclick @nome` já existe (Bloco 01 · Fase 05): a interface registra o retângulo de cada alvo sob um nome, pela mesma função auxiliar usada para `tool.select`, `circuit.<nome>` e `zoom.in`. Onde este arquivo fala em `uiclick PX PY`, usar `uiclick @nome`. Esta fase registra os quatro botões novos como `circuits.add`, `circuits.up`, `circuits.down`, `circuits.remove` (o `circuits.add` antigo passa a apontar para o botão `+`), e os scripts de `tests/ui/` não levam coordenadas.
- **Decisão do usuário (2026-12-10):** ícones vetoriais próprios, descritos como dados e desenhados com `ImDrawList`. Nada copiado do Logisim (GPL); nenhum arquivo de imagem.
- **Decisão do usuário (2026-12-10):** interface em inglês.
- `Editor::move_circuit(int ci, int delta)` já existe (Fase 01 deste bloco) e `delete_circuit` recusa apagar circuito em uso, deixando a mensagem `Circuit is in use` em `ed.status`. Esta fase não muda o editor.
- Os botões agem sobre o circuito **em exibição** (`ed.view`), que é o destacado na lista. Motivo: é a seleção que o painel já tem.
- Tamanho do botão: quadrado, lado igual à altura de linha do ImGui (`GetFrameHeight()`), que já acompanha a escala.
- O projeto `--gallery` tem dois circuitos, nesta ordem: `gallery` (principal, em exibição) e `half adder`.

## Depende de

- Bloco 02 · Fase 01 (`move_circuit`).
- Bloco 01 completo (módulo de ícones, `--icon-sheet`, `--scale`, `uiclick`).

## Escopo

- Pode mexer: `src/ui/` (módulo de ícones e `ui.cppm`), `src/app/app.cppm` (só as células extras da folha de ícones), `tests/test_icons.cpp`, `tests/ui/` (pasta nova, só scripts de clique).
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

- [ ] 1. `make -j$(nproc) CXX=g++-15` termina sem erro; `make test CXX=g++-15; echo $?` imprime `0`, sem `FAIL`. Em `tests/test_icons.cpp` o laço dos ícones de interface vai de `0` ao `Count` da enumeração, sem lista manual.
- [ ] 2. `./vibesim --gallery --scale 1 --screenshot /tmp/b2f2_base.png --frames 8 --size 1500x900 --hidden`: o painel `Circuits` mostra quatro botões só com ícone, nesta ordem: `+` verde, seta para cima **cinza** (desativada, `gallery` é o primeiro), seta para baixo ativa, `✕` vermelho ativo; o botão `Set as main` continua lá; não existe mais o texto `+ Add`.
- [ ] 3. `./vibesim --gallery --scale 1 --script tests/ui/circuits_down.script --screenshot /tmp/b2f2_down.png --frames 30 --size 1500x900 --hidden`: a lista passa a mostrar `half adder` na primeira linha e `gallery` na segunda; a marca `▶` de principal continua ao lado de `gallery`; a seta para baixo fica cinza e a seta para cima fica ativa.
- [ ] 4. `./vibesim --gallery --scale 1 --script tests/ui/circuits_remove.script --screenshot /tmp/b2f2_remove.png --frames 30 --size 1500x900 --hidden` (o script clica em `✕` com `gallery` em exibição): a lista mostra só `half adder`, e os botões seta para cima, seta para baixo e `✕` ficam cinza.
- [ ] 5. O comando do item 2 com `--light` em `/tmp/b2f2_light.png` e com `--scale 2` em `/tmp/b2f2_s2.png`: no tema claro os quatro ícones são visíveis e o desativado é mais apagado que os ativos; na escala 2 os botões crescem com o texto e não se sobrepõem.
- [ ] 6. `./vibesim --icon-sheet --scale 1 --screenshot /tmp/b2f2_sheet.png --frames 8 --size 1500x900 --hidden` mostra células nomeadas para os quatro ícones novos, além das já existentes, nenhuma com `MISSING`. `git status --short` não lista arquivo de imagem novo e `git diff --stat -- src/sim src/io src/model src/editor` não imprime nada além do que a Fase 01 deixou em `src/editor`.
