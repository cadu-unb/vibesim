# Verificação · Bloco 04 · Fase 03

Veredito: APROVADO
Contagem: OK 24 · FALHA 0 · NÃO VERIFICÁVEL 0 · NÃO PEDIDO 0

Verificado em 2026-12-23, no WSL (Ubuntu), raiz do repositório, `GALLIUM_DRIVER=d3d12`. Capturas próprias em `/tmp/b4f3v_*.png` (nomes diferentes dos do implementador), todas com exit `0`, `PNG image data, 1500 x 900`, e abertas. Build limpo feito numa cópia da árvore em `/tmp/b4f3_verif_src` (sem `build/`, apagada ao final). Nenhum processo `vibesim` ficou aberto (`pgrep` vazio).

| # | Item (critério ou afirmação) | Marca | Evidência |
|---|---|---|---|
| C1a | `make -j$(nproc) CXX=g++-15` termina sem erro | OK | No repositório: exit `0`, `Nothing to be done for 'all'` (`vibesim` 23:38:29, mais novo que `engine.cpp` 23:37:39). Build limpo da cópia: `CBUILD=0`, `grep -ciE "warning\|error"` no log → `0` |
| C1b | `make test CXX=g++-15; echo $?` imprime `0`, sem `FAIL`, com `test_icons` | OK | No repositório e na cópia limpa: exit `0`; `grep -c FAIL` → `0`; `214`, `128` e `1640 checks passed, 0 failed`; `ok icons: coverage + grid bounds`, `ok icons: unique per type` |
| C1c | `make debug CXX=g++-15; echo $?` imprime `0` | OK | No repositório: exit `0`. Cópia limpa: `CDEBUG=0`, 0 `warning`/`error` no log, `vibesim-debug` gerado (21167104 bytes) |
| C2a | Semente 1, largura 32: três valores de `Q` após três bordas iguais aos calculados no teste pela fórmula | OK | `tests/test_engine.cpp:450-453` (fórmula recalculada: `(1 ^ mul) & mask48`, `s*mul+0xB`, `>> 12`, corte 32 bits), `:457` (largura 32, semente 1), `:469-472` (laço de três bordas). Saída: `ok   random generator`, `ok   random generator (after save/load)` |
| C2b | Dois geradores com a mesma semente dão a mesma sequência | OK | `tests/test_engine.cpp:460`, `:473` (`q2 == q1` a cada borda) |
| C3a | `enable = 0`: borda de clock não muda `Q` | OK | `tests/test_engine.cpp:478-480`; `:481` confere que o segundo gerador (enable flutuante) avança |
| C3b | `reset = 1`: `Q` volta ao valor inicial | OK | `tests/test_engine.cpp:485-486` (sem borda de clock); `:487-489` recomeça a sequência |
| C3c | Depois do reset da simulação, `Q` volta ao valor inicial | OK | `tests/test_engine.cpp:492-496` (`t.eng.reset()`, dois geradores); `SimCommand::Reset` chama `eng_.reset()` em `src/sim/simthread.cpp:119-120`; `Engine::reset` recarrega o estado, `src/sim/engine.cpp:98-107` |
| C3d | Teste registrado no `main` | OK | `tests/test_engine.cpp:504` (`{"random generator", test_random_generator}`); roda direto e depois de salvar/carregar |
| C4a | Galeria: componente rotulado `Random Generator`, em caixa com `RNG` | OK | `/tmp/b4f3v_gallery.png` (comando exato do critério): 5ª linha, entre `ROM` e `Button`, caixa com `RNG`. De perto em `/tmp/b4f3v_file.png` (`.vsim` próprio): caixa retangular, `RNG` no centro, triângulo de clock na borda esquerda, portas `Q`, `en`, `rst` |
| C4b | Barra de status `108 components` | OK | `/tmp/b4f3v_gallery.png`: `108 components, 0 wires`; lista `Circuits`: `gallery 108` |
| C5 | Folha de ícones: célula `Random Generator` com caixa e cinco pontos em face de dado; nenhum `MISSING` | OK | `/tmp/b4f3v_sheet.png` (comando exato): 54 células; `Random Generator` (depois de `ROM`) = caixa arredondada com cinco pontos (quatro cantos + centro); nenhuma célula `MISSING` |
| C6a | `git diff --stat -- src/io src/editor src/app` não imprime nada | OK | Saída vazia (0 linhas) |
| C6b | `git status --short` sem arquivo de imagem novo | OK | Nenhuma linha `??` de imagem; únicos `??`: `_plan/Retorno/Bloco_04/`, `_plan/Verificacao/Bloco_04/`. ` M vibesim.jpg` é arquivo já versionado, sem mudança de conteúdo (`8299016 -> 8299016 bytes`, só modo) |
| P1 | `CompType::RandomGenerator` no fim de Memory, depois de `ROM`; comentário de `Props.value` cita a semente | OK | `src/model/types.cppm:19`, `:34` |
| P2 | `kTypes`: `Random Generator`, `Memory`, `kSeqFlags \| PF_VALUE`, `kTrigModes`, `Trigger`, `.icon = "RNG"`, logo depois de `ROM` | OK | `src/model/registry.cppm:95` (`ROM` em `:94`); `kSeqFlags = PF_WIDTH \| PF_MODE \| PF_LABEL` em `:42` |
| P3 | Padrão largura 8, semente 1; `layout_of()` com portas `Q`, `clk`, `en`, `rst` e corpo 4x6 | OK | `src/model/registry.cppm:149`, `:323-326`. Confirmado em `/tmp/b4f3v_props.png`: `Data bits 8`, `Seed (hex) 1`, portas `Q`, `clk`, `en`, `rst` nessa ordem |
| P4 | Estado de 3 palavras em `netlist.cpp` | OK | `src/sim/netlist.cpp:329`; semente chega ao motor por `ex.param = k.p.value` (`:319`) |
| P5 | Motor: LCG de 48 bits, estado inicial `(semente ^ 0x5DEECE66D) & (2^48−1)`, `Q = estado >> 12` cortado; `en = 0` segura, flutuante/1 avança; `rst = 1` assíncrono; disparo por `mode` | OK | `src/sim/engine.cpp:19`, `:24-30`, `:70`, `:488-496`. Em execução: `/tmp/b4f3v_props.png` mostra `Q = ce` para semente 1, largura 8, antes de qualquer borda (`0x5DEECE66C >> 12 = 0x5DEECE`, byte baixo `ce`) |
| P6 | Semente `0`: estado inicial vem do relógio do sistema misturado com a chave do componente | OK | `src/sim/engine.cpp:25` (só leitura do código; ver "Não verificado") |
| P7 | Rótulo `Seed (hex)` no painel Properties | OK | `src/ui/ui.cppm:1118`. Na tela: `/tmp/b4f3v_props.png` (componente selecionado por script): `Label`, `Data bits`, `Trigger` (`Rising edge`), `Seed (hex)` |
| P8 | Ícone `kRandomGenerator` (caixa + cinco pontos) em `kIcons` na posição do enum | OK | `src/ui/icons.cppm:180-182`, `:206`; `ok icons: coverage + grid bounds` e `unique per type` |
| P9 | `README.md`: `random generator` na linha Memory; `scene.cppm` e `sim.cppm` não alterados nesta fase | OK | `README.md:78`. `git diff -- src/render/scene.cppm` = só a linha das paridades (Fase 01), arquivo com data 23:21:39, anterior ao retorno da Fase 02; `src/sim/sim.cppm` fora do `git status`. Caixa pelo `default: shape(SH_BOX)` (`src/render/scene.cppm:160`), marca de clock em `:170`, texto pelo `default` de `src/ui/ui.cppm:463-466` |
| P10 | Escopo e documentação de código: nada fora de "pode mexer" atribuível à fase; comentários `//` curtos em inglês no que foi tocado | OK | `git status --short`: código tocado só em arquivos permitidos; `CHANGELOG.md` com data 23:27:32 (anterior à fase, entrada da `escriba` sobre a Fase 01); `git diff -- src/ui/ui.cppm` = 1 linha (rótulo). Comentários: `engine.cpp:18`, `:21-23`, `:29`, `:488`; `netlist.cpp:329`; `registry.cppm:149`, `:323`; `icons.cppm:180`; `test_engine.cpp:447-448` |

## Falhas e lacunas
- Nenhuma FALHA.
- Observação visual (não é critério): no canvas o nome da porta `en` encosta no texto `RNG` e fica parcialmente sobreposto (`/tmp/b4f3v_file.png`, lê-se `enRNG`). O corpo tem 4 de largura; os nomes de porta são desenhados de forma genérica em `src/ui/ui.cppm`.
- Pendências do relatório confirmadas por leitura: com largura acima de 36 os bits altos de `Q` ficam em `0` (`estado >> 12` de 48 bits, `engine.cpp:494`), segue a fórmula do pedido; editar a semente com a simulação carregada só vale no próximo `Reset`.
- ` M third_party/imgui/backends/vulkan/generate_spv.sh` e ` M vibesim.jpg` no `git status` do WSL são só mudança de modo (0 linhas, mesmo tamanho); não atribuíveis a esta fase.
- A árvore de trabalho mistura as fases 01, 02 e 03 sem commit. O comando de commit pendente no `CHANGELOG.md` (Fase 01) lista arquivos que hoje levam também `Bit Finder` e `Random Generator`, e não lista `netlist.cpp`, `ui.cppm` nem `README.md`. Vale a `escriba` rever ao fechar o bloco.

## Não verificado
- Semente `0` em execução (sequência diferente a cada reinício): não é critério de aceite e depende do relógio; conferida só por leitura (`src/sim/engine.cpp:25`, `:70`).
- Disparo `Falling edge` (`mode = 1`) e larguras 1 e 64: sem teste; conferidos só por leitura (`src/sim/engine.cpp:490`, `:494`).
- `make asan`: dispensado pelo próprio critério 1.
