# Retorno · Bloco 04 · Fase 03

Status: implementada

## O que foi feito
- `src/model/types.cppm`: `CompType::RandomGenerator` no fim do grupo Memory (depois de `ROM`); comentário de `Props.value` passa a citar a semente.
- `src/model/registry.cppm`: entrada `Random Generator` em `kTypes` (categoria `Memory`, `kSeqFlags | PF_VALUE`, `kTrigModes`, rótulo `Trigger`, `.icon = "RNG"`); padrão em `make_component` (largura 8, semente 1); `layout_of()` com portas na ordem `Q`, `clk`, `en`, `rst` e corpo 4x6.
- `src/sim/netlist.cpp`: estado de 3 palavras para o tipo.
- `src/sim/engine.cpp`: constantes do LCG de 48 bits, `rng_initial()` e `rng_next()`; estado inicial em `Engine::load` (semente 0 = relógio do sistema misturado com a chave do componente); avaliação em `Engine::eval` (disparo por `mode`, `en = 0` segura, `rst = 1` assíncrono volta ao estado inicial, `Q = estado >> 12` cortado na largura).
- `src/ui/ui.cppm`: rótulo `Seed (hex)` no painel Properties para o tipo.
- `src/ui/icons.cppm`: ícone `kRandomGenerator` (caixa arredondada com cinco pontos, face 5 de dado) e entrada em `kIcons`.
- `tests/test_engine.cpp`: `test_random_generator` (roda direto e depois de salvar/carregar), registrado em `main`.
- `README.md`: `random generator` na linha **Memory** da lista de componentes.
- `src/render/scene.cppm`: **não alterado nesta fase**. A caixa vem do `default: shape(SH_BOX)`, a marca de clock do laço que procura a porta `clk` na borda esquerda, e o texto `RNG` do ramo `default` de `ui.cppm` (`info(c.type).icon`). O `M` em `git status` desse arquivo é de fase anterior.
- `src/sim/sim.cppm`: não precisou mudar.

## Documentação de código (se `etapas.documentar_codigo`)
- `src/sim/engine.cpp` (comentário das constantes, de `rng_initial` e `rng_next`, e da ordem de portas/estado no `case`), `src/sim/netlist.cpp` (significado das 3 palavras de estado), `src/model/registry.cppm` (ordem das portas; motivo da semente padrão 1), `src/model/types.cppm` (`Props.value`), `src/ui/icons.cppm` (ícone), `tests/test_engine.cpp` (cabeçalho do teste) · exceções: nenhuma.

## Estruturas de dados (se criou ou alterou alguma)
- Estrutura: `CompType` / `kTypes` / `kIcons` (mesma posição nos três) · Chaves: `RandomGenerator` ↔ nome serializado `Random Generator` · Valores controlados: `mode` em `kTrigModes` (`Rising edge`, `Falling edge`) · Origem única de: tipo e nome do componente em `src/model/registry.cppm`.
- Estrutura: `Props.value` reaproveitado como semente (gravado no `.vsim` como `value=`; formato não muda) · Valores controlados: `0` = sortear a cada reinício; diferente de `0` = sequência fixa. Padrão de `make_component`: `1`.
- Estrutura: estado do motor do componente, 3 palavras `u64` · Chaves: `st[0]` estado atual (48 bits), `st[1]` último nível de clock (2 = desconhecido), `st[2]` estado inicial da simulação · Observação: `st[2]` é guardado porque, com semente 0, o estado inicial é sorteado e o reset assíncrono precisa voltar a ele; não dá para derivar de `param`.
- Portas (contrato com o motor): `0 = Q` (out, largura `w`), `1 = clk`, `2 = en`, `3 = rst`.

## Bateria de testes (um item por linha do checklist)

| # | Item do checklist | Resultado | Comando → saída |
|---|---|---|---|
| 1 | build, testes e debug | passou | `make -j$(nproc) CXX=g++-15; echo $?` → `0`, 0 `warning:`/`error` no log · `make test CXX=g++-15; echo $?` → `0`, `grep -c FAIL` = 0, `214 checks passed, 0 failed` (engine), `128 checks passed, 0 failed` (editor), `1640 checks passed, 0 failed` (icons) · `make debug CXX=g++-15; echo $?` → `0` |
| 2 | sequência semente 1, largura 32, três bordas; dois geradores iguais | passou | `make test` → `ok   random generator` e `ok   random generator (after save/load)`; o teste recalcula `(1 ^ 0x5DEECE66D)`, três passos, `>> 12`, corte em 32 bits, e compara `q2 == q1` a cada borda |
| 3 | `enable = 0` segura; `reset = 1` volta; `Engine::reset()` volta | passou | mesmo teste: checks `enable 0 holds`, `reset 1`, `restarts after reset`, `engine reset` (dois geradores) sem FAIL. `SimCommand::Reset` chama `eng_.reset()` em `src/sim/simthread.cpp:120`; o teste usa `t.eng.reset()` |
| 4 | galeria | passou | `./vibesim --gallery --scale 1 --screenshot /tmp/b4f3_gallery.png --frames 8 --size 1500x900 --hidden` → `wrote /tmp/b4f3_gallery.png (1500x900)`, exit 0, 5401378 bytes. Imagem aberta: componente `Random Generator` (entre `ROM` e `Button`) em caixa com `RNG` e triângulo de clock; barra de status `108 components, 0 wires` |
| 5 | folha de ícones | passou | `./vibesim --icon-sheet --scale 1 --screenshot /tmp/b4f3_sheet.png --frames 8 --size 1500x900 --hidden` → `wrote /tmp/b4f3_sheet.png (1500x900)`, exit 0. Imagem aberta: célula `Random Generator` com caixa e cinco pontos em face de dado; nenhuma célula `MISSING` |
| 6 | escopo | passou | `git diff --stat -- src/io src/editor src/app` → vazio · `git status --short` → nenhum arquivo `??` de imagem (ver pendência sobre `vibesim.jpg`) |

Não testado: semente `0` (sequência diferente a cada reinício) e o rótulo `Seed (hex)` na tela; não estão no checklist e o primeiro depende do relógio. O rótulo foi conferido só por leitura do código.

## Pendências / dúvidas
- `git status --short` rodado **dentro do WSL** lista também ` M third_party/imgui/backends/vulkan/generate_spv.sh` e ` M vibesim.jpg`. São mudanças só de modo de arquivo (`100644 → 100755`, 0 linhas), não de conteúdo, em arquivos que esta fase não tocou; pelo git do Windows não aparecem. Não mexi.
- Editar a semente com a simulação carregada não muda a sequência em curso (o estado é preservado entre recompilações, como no `Counter`); a nova semente vale a partir do próximo `Reset`. O pedido não fala desse caso.
- `Q` tem no máximo 36 bits úteis (`estado >> 12` de 48 bits): com largura acima de 36, os bits altos ficam em `0`. Segue a fórmula do pedido ao pé da letra.
- A fase muda algo que o usuário vê (componente novo na paleta); `documentar_manual` está desligado, então `docs/` não foi tocado.
