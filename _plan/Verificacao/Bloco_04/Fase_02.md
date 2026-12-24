# Verificação · Bloco 04 · Fase 02

Veredito: APROVADO
Contagem: OK 22 · FALHA 0 · NÃO VERIFICÁVEL 0 · NÃO PEDIDO 0

Verificado em 2026-12-23, no WSL (Ubuntu), raiz do repositório, `GALLIUM_DRIVER=d3d12`. Capturas próprias em `/tmp/b4f2v_*.png` (nomes diferentes dos do implementador), todas com exit `0`, `PNG image data`, e abertas. Build limpo feito numa cópia da árvore em `/tmp/b4f2_verif_src` (sem `build/`, apagada ao final). Nenhum processo `vibesim` ficou aberto (`pgrep` vazio).

| # | Item (critério ou afirmação) | Marca | Evidência |
|---|---|---|---|
| C1a | `make -j$(nproc) CXX=g++-15` termina sem erro | OK | No repositório: `Nothing to be done for 'all'` (`vibesim` 23:31:46 mais novo que os fontes, 23:31:19). Build limpo da cópia: `build_exit=0`, `grep -ciE "warning\|error"` no log → `0`, `vibesim` ligado |
| C1b | `make test CXX=g++-15; echo $?` imprime `0`, sem `FAIL`, com `test_icons` | OK | No repositório e na cópia limpa: `test_exit=0`; `grep -c FAIL` → `0`; `186`, `128` e `1580 checks passed, 0 failed`; `ok icons: coverage + grid bounds`, `ok icons: unique per type` |
| C2 | Largura 8, entrada `0b00101000`: os 4 modos → `index` 3 / 5 / 0 / 7, `present = 1` | OK | `tests/test_engine.cpp:434-437` (`expect(m, 0b00101000, index, 1)` para `m = 0..3`; cada `expect` confere `index` e `present`, `:429-433`); largura 8 em `:414`. Saída: `ok   bit finder`, `ok   bit finder (after save/load)` |
| C3a | Sem bit: `0x00` em `Lowest-order one` e `0xFF` em `Lowest-order zero` → `present = 0`, `index = 0` | OK | `tests/test_engine.cpp:439` e `:441` (mais os modos 1 e 3 em `:440`, `:442`). Mesma saída `ok` |
| C3b | Saída `index` com 3 bits para largura 8 | OK | `tests/test_engine.cpp:424-425` (`L.ports[0].width == 3 && L.ports[1].width == 1`); pinos de saída de 3 bits em `:416` |
| C3c | Teste registrado na lista de testes do `main` | OK | `tests/test_engine.cpp:452` (`{"bit finder", test_bit_finder}`); roda direto e depois de salvar/carregar |
| C4a | Galeria: componente rotulado `Bit Finder`, em caixa com `?` | OK | `/tmp/b4f2v_gallery.png` (comando exato do critério): 4ª linha, depois de `Bit Counter`, caixa com `?`. De perto em `/tmp/b4f2v_file.png` (arquivo `.vsim` próprio): caixa retangular com `?` no centro |
| C4b | Barra de status `106 components` | OK | `/tmp/b4f2v_gallery.png`: `106 components, 0 wires`; lista `Circuits`: `gallery 106` |
| C5 | Folha de ícones: célula `Bit Finder` com caixa e `?`, diferente de `Probe` (pílula); nenhum `MISSING` | OK | `/tmp/b4f2v_sheet.png` (comando exato): 53 células; `Bit Finder` (depois de `Bit Counter`) = caixa com `?`; `Probe` = pílula com haste; nenhuma célula `MISSING`. `ok icons: unique per type` |
| C6a | `git diff --stat -- src/io src/editor src/app` não imprime nada | OK | Saída vazia (0 linhas) |
| C6b | `git status --short` sem arquivo de imagem novo | OK | Nenhuma linha `??` de imagem; únicos `??`: `_plan/Retorno/Bloco_04/`, `_plan/Verificacao/Bloco_04/`. `M vibesim.jpg` é só `mode change 100644 => 100755`, arquivo já versionado |
| P1 | `CompType::BitFinder` no fim de Arithmetic, depois de `BitCounter` | OK | `src/model/types.cppm:17` |
| P2 | `kFindModes` com os 4 modos na ordem do pedido | OK | `src/model/registry.cppm:37` |
| P3 | `kTypes`: `Bit Finder` na posição do enum, `Arithmetic`, `PF_WIDTH \| PF_MODE \| PF_FACING \| PF_LABEL`, `mode_label = "Type"`, `.icon = "?"` | OK | `src/model/registry.cppm:84` (logo depois de `Bit Counter`); `static_assert` de tamanho compila; modo padrão 0 = `Lowest-order one` |
| P4 | Largura padrão 8; `layout_of()` com `[index, present, in]`, `index` = `max(1, clog2(w))` bits, corpo do `Bit Counter` | OK | `src/model/registry.cppm:142`, `:283-286` (corpo `{-4,-2}..{0,2}`, igual a `:282`). Mesmo tamanho confirmado em `/tmp/b4f2v_file.png` |
| P5 | Motor: flutuante/erro → duas saídas em erro; bit ausente → `present = 0`, `index = 0`; complemento mascarado pela largura | OK | `src/sim/engine.cpp:395-404` (mesmo padrão `a.x` do `Bit Counter` em `:392`; `width_mask` trata 64 bits, `src/core/value.cppm:19`). Flutuante coberto em `tests/test_engine.cpp:444-445` |
| P6 | Ícone `kBitFinder` = `box()` + `?`, em `kIcons` na posição do enum | OK | `src/ui/icons.cppm:168`, `:202` |
| P7 | `README.md`: `bit finder` na linha Arithmetic | OK | `README.md:77` |
| P8 | `scene.cppm` não alterado nesta fase; `default` já desenha `SH_BOX` e o `default` de `ui.cppm` escreve `TypeInfo.icon` | OK | `src/render/scene.cppm:160`; `src/ui/ui.cppm:463-467`; `git diff HEAD -- src/ui/ui.cppm src/sim/netlist.cpp` vazio; `scene.cppm` com data 23:21:39 (anterior à fase; o diff dele é só a linha das paridades da Fase 01). Resultado visível nas capturas |
| P9 | Rótulo e orientação configuráveis; arquivo `.vsim` escrito à mão abre | OK | `/tmp/b4f2v.vsim` próprio (`label=find`, segunda instância `facing 1 mode=3`) → `/tmp/b4f2v_file.png`: `Opened b4f2v.vsim`, `3 components`, rótulo `find` acima da caixa, segunda instância rotacionada |
| P10 | Escopo: nada fora de "pode mexer" atribuível à fase | OK | `git status --short`: código tocado só em `types.cppm`, `registry.cppm`, `engine.cpp`, `icons.cppm`, `test_engine.cpp`, `README.md`. `CHANGELOG.md` (23:27:32, anterior à fase) traz só a entrada da `escriba` sobre a Fase 01 |
| P11 | Documentação de código: comentário `//` curto, em inglês, no que foi tocado; nenhum público novo sem comentário | OK | `registry.cppm:283`; `engine.cpp:395`, `:398`; `test_engine.cpp:408`, `:438`, `:443`. Nenhuma função/classe pública nova; sem lógica alterada fora do pedido |

## Falhas e lacunas
- Nenhuma FALHA.
- A árvore de trabalho mistura as fases 01 e 02 sem commit (`types.cppm`, `registry.cppm`, `engine.cpp`, `icons.cppm`, `test_engine.cpp`). O comando de commit pendente no `CHANGELOG.md` (Fase 01) lista esses mesmos arquivos e hoje levaria também o `Bit Finder`, mas não o `README.md`. Vale a `escriba` rever ao fechar o bloco.
- Pendência do relatório confirmada: em orientação vertical os nomes `present` e `index` se encostam na borda (`/tmp/b4f2v_file.png`, instância da direita). Não é critério; o desenho dos nomes de porta é genérico em `src/ui/ui.cppm`.
- Observação (não é critério): os testes só cobrem largura 8. Larguras 1 e 64 foram conferidas só por leitura (`registry.cppm:284`, `engine.cpp:399`, `value.cppm:19`).
- Observação: na galeria a 45% o `?` fica pequeno; a leitura foi confirmada na captura de perto.

## Não verificado
- Nada.
