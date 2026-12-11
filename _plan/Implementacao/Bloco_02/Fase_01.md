# Bloco 02 · Fase 01: Reordenar circuitos no editor (`move_circuit`)

Status: pendente

## Pedido

O painel `Circuits` vai ganhar botões de subir e descer circuito (fase seguinte). O editor ainda não sabe reordenar. Criar em `Editor` (`src/editor/editor.cppm`, junto de `add_circuit`, `rename_circuit` e `delete_circuit`) a operação:

`bool move_circuit(int ci, int delta)`: troca o circuito de índice `ci` de lugar com o vizinho (`delta` = `-1` sobe, `+1` desce) em `proj.circuits`.

Regras:

1. Índice de origem ou de destino fora da lista, ou `delta` diferente de `-1`/`+1`: devolve `false` e não muda nada (nem cria passo de undo).
2. O circuito principal continua sendo **o mesmo circuito**: `proj.main` é ajustado se o principal mudou de posição.
3. O circuito em exibição continua sendo o mesmo: `view` é ajustado do mesmo jeito, sem limpar o caminho de navegação quando o circuito exibido não mudou.
4. É um passo de undo (`checkpoint_full()` antes, `touch()` depois), como `add_circuit` e `delete_circuit`.
5. Subcircuitos apontam para o circuito pelo **nome** (`Props.sub`), então a troca não quebra referências; nada a reescrever.

Testes em `tests/test_editor.cpp`, registrados na lista `tests` do `main` com um nome próprio (ex.: `"move circuit"`).

## Premissas

- A ordem dos circuitos é a ordem do vetor `proj.circuits`; o serializador grava nessa ordem. O formato `.vsim` não muda.
- Assinatura com `delta` em vez de índice de destino. Motivo: a interface só precisa de "subir" e "descer".
- Idioma do código e dos comentários: inglês.

## Depende de

- nada

## Escopo

- Pode mexer: `src/editor/editor.cppm`, `tests/test_editor.cpp`.
- Não mexer: `src/sim/`, `src/io/`, `src/model/`, `src/ui/`, `src/app/`, `src/render/`, formato `.vsim`, `docs/`, `CHANGELOG.md`. Sem `git add`, commit, push ou stash.

## Como rodar (terminal Ubuntu/WSL, raiz do repositório)

```bash
cd ~/github/vibesim
make -j$(nproc) CXX=g++-15
make test CXX=g++-15
```

## Checklist de verificação (critérios de aceite)

> Base para seguir em frente: a próxima fase só começa depois que todos estes itens forem confirmados em `Verificacao`. O planejador só escreve a lista; quem confere é o verificador.

- [ ] 1. `make -j$(nproc) CXX=g++-15` termina sem erro; `make test CXX=g++-15; echo $?` imprime `0`; a saída de `test_editor` tem a linha `ok   move circuit` (ou o nome dado ao teste, com `ok`) e termina em `N checks passed, 0 failed`.
- [ ] 2. O teste cobre, com `CHECK` próprio para cada caso: (a) com 3 circuitos `a, b, c`, `move_circuit(0, +1)` deixa a ordem `b, a, c`; (b) com `main` em `a`, depois da troca `proj.circuits[proj.main].name == "a"`; (c) com `view` em `a`, depois da troca o circuito exibido ainda é `a`; (d) `undo()` devolve a ordem `a, b, c` e o `main` original.
- [ ] 3. O teste cobre os casos de recusa: `move_circuit(0, -1)`, `move_circuit(último, +1)` e `move_circuit(0, 2)` devolvem `false` e a ordem não muda.
- [ ] 4. O teste cobre referência de subcircuito: num projeto em que um circuito usa outro como `SubCircuit`, depois de `move_circuit` o componente ainda aponta para o mesmo nome (`Props.sub` inalterado).
- [ ] 5. `git diff --stat -- src/sim src/io src/model` não imprime nada, e esta fase não alterou `src/ui/` nem `src/app/`. Esses dois podem aparecer modificados por fases já aprovadas e ainda não comitadas (`src/app/app.cppm`: opção `--scale` e comando `uiclick`, do Bloco 01 · Fase 01; `src/ui/ui.cppm`: controle de zoom, do Bloco 03 · Fase 01). O verificador confere, lendo `git diff -- src/app src/ui`, que nenhum trecho alterado ali trata de `move_circuit` ou de reordenar circuitos.
