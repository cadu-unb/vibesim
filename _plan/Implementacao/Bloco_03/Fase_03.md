# Bloco 03 · Fase 03: Itens de menu sem função equivalente

Status: bloqueada

## Pedido

A Fase 02 deste bloco criou os menus `Project`, `Window` e `Help` só com os itens que já têm função no VibeSim. As prints do Logisim (`_plan/print2/`) mostram mais 15 itens sem função equivalente:

| Menu | Itens das prints (em PT-BR, na ordem) |
|---|---|
| `Project` | Carregar biblioteca (submenu), Descarregar bibliotecas..., Restaurar forma padrão, Ver ferramentas, Ver simulações, Editar layout do circuito, Editar forma do circuito, Analisar circuito, Obter estatísticas do circuito, Opções... |
| `Window` | Análise Combinacional, Preferências |
| `Help` | Tutorial, Guia do Usuário, Biblioteca de Referência |

O que fazer com eles depende de decisão do usuário ainda aberta. **Esta fase é reescrita depois da resposta.** O texto abaixo vale só para a opção recomendada (A): os 15 itens aparecem **desativados (cinza)**, com nome em inglês, na posição e com os separadores das prints, sem ação.

## Premissas

- **Decisão do usuário (2026-12-10):** espelhar os menus do Logisim item a item; interface em inglês.
- **Sem decisão ainda (dúvida 4.2):** itens sem função aparecem cinza, ficam de fora, ou são implementados. Enquanto não houver resposta, a fase fica `bloqueada` e não deve ser implementada.
- Os três itens de aparência (`Restaurar forma padrão`, `Editar layout do circuito`, `Editar forma do circuito`) só ganham função num bloco futuro de aparência do subcircuito, já decidido pelo usuário como "entra depois".

## Depende de

- Bloco 03 · Fase 02.
- Dúvida 4.2 em `_plan/_duvidas/01_interface_logisim.md`.

## Escopo

- Pode mexer: `src/ui/ui.cppm`, `tests/ui/`.
- Não mexer: `src/sim/`, `src/io/`, `src/model/`, `src/editor/`, `src/render/`, formato `.vsim`, `docs/`, `CHANGELOG.md`. Sem `git add`, commit, push ou stash.

## Checklist de verificação (critérios de aceite)

> Base para seguir em frente: a próxima fase só começa depois que todos estes itens forem confirmados em `Verificacao`. O planejador só escreve a lista; quem confere é o verificador.

Provisório, para a opção A; será reescrito com a decisão.

- [ ] 1. `make -j$(nproc) CXX=g++-15` termina sem erro; `make test CXX=g++-15; echo $?` imprime `0`, sem `FAIL`.
- [ ] 2. `./vibesim --gallery --scale 1 --script tests/ui/menu_project.script --screenshot /tmp/b3f3_project.png --frames 40 --size 1500x900 --hidden`: o menu `Project` mostra 15 itens e 4 separadores na ordem da print `_plan/print2/Captura de tela 2026-12-10 204114.png`, com os 10 itens sem função em cinza.
- [ ] 3. As capturas equivalentes de `Window` (`/tmp/b3f3_window.png`) e `Help` (`/tmp/b3f3_help.png`) mostram os itens na ordem das prints `...204121.png` e `...204123.png`, com os 5 itens sem função em cinza.
- [ ] 4. `git diff --stat -- src/sim src/io src/model` não imprime nada.
