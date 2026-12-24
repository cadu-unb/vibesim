# Retorno · Bloco 04 · Fase 02

Status: implementada

## O que foi feito
- `src/model/types.cppm`: `CompType::BitFinder` no fim do grupo Arithmetic, depois de `BitCounter`.
- `src/model/registry.cppm`: `detail::kFindModes` (4 modos, na ordem do pedido); entrada `Bit Finder` em `kTypes` na mesma posição do enum (`PF_WIDTH | PF_MODE | PF_FACING | PF_LABEL`, `mode_label = "Type"`, `.icon = "?"`); largura padrão 8 em `make_component()`; `layout_of()` com portas `[index, present, in]` e corpo igual ao do `Bit Counter` (`{-4,-2}..{0,2}`). `index` tem `max(1, clog2(w))` bits.
- `src/sim/engine.cpp`: avaliação de `BitFinder`. Entrada com qualquer bit flutuante/erro → as duas saídas em erro (mesmo padrão do `Bit Counter`). Bit ausente → `present = 0`, `index = 0`.
- `src/ui/icons.cppm`: `kBitFinder` = caixa (`box()`) com texto `?`; incluído em `kIcons` na posição do enum.
- `tests/test_engine.cpp`: `test_bit_finder` (roda direto e depois de salvar/carregar), registrado em `main`.
- `README.md`: `bit finder (lowest/highest one or zero)` na linha Arithmetic da lista de componentes.
- `src/render/scene.cppm`: **não alterado nesta fase**. O `default` existente já desenha `SH_BOX`, e o `default` de `src/ui/ui.cppm` já escreve `TypeInfo.icon` (`?`) no centro das caixas. `src/sim/netlist.cpp` também não precisou de mudança.

## Documentação de código (se `etapas.documentar_codigo`)
- `src/model/registry.cppm` (comentário da ordem das portas), `src/sim/engine.cpp` (significado dos bits de `mode` e por que o complemento é mascarado), `tests/test_engine.cpp` (comentário do teste) · exceções: nenhuma função, classe ou módulo público novo; `kBitFinder` segue as constantes vizinhas, sem comentário próprio.

## Estruturas de dados (se criou ou alterou alguma)
- Estrutura: `CompType` (`src/model/types.cppm`) · Chaves: novo valor `BitFinder` · Origem única de: identidade do tipo; `kTypes` e `kIcons` são indexados por ele (mesma posição).
- Estrutura: `TypeInfo` de `Bit Finder` em `kTypes` (`src/model/registry.cppm`) · Chaves: `name = "Bit Finder"` (também a chave serializada no `.vsim`), `category = "Arithmetic"`, `flags`, `modes`, `mode_label = "Type"`, `icon = "?"` · Valores controlados: `Props.mode` ∈ {0 `Lowest-order one` (padrão), 1 `Highest-order one`, 2 `Lowest-order zero`, 3 `Highest-order zero`}, declarados em `detail::kFindModes`. Bit 0 do modo = maior posição; bit 1 = procura zero (o motor depende dessa ordem).
- Estrutura: portas de `layout_of()` · Ordem (contrato com o motor): `0 = index` (Out, `max(1, clog2(w))`), `1 = present` (Out, 1), `2 = entrada` (In, `w`).
- Formato `.vsim`: sem mudança (só um nome de tipo novo; `mode` já era propriedade existente).

## Bateria de testes (um item por linha do checklist)

Comandos rodados no Ubuntu/WSL, raiz do repositório.

| # | Item do checklist | Resultado | Comando → saída |
|---|---|---|---|
| 1 | Build sem erro; `make test` sai com 0, sem `FAIL`, incluindo `test_icons` | passou | `make -j$(nproc) CXX=g++-15` → ligou `vibesim` sem erro nem aviso novo · `make test CXX=g++-15 >/tmp/b4f2_test.log 2>&1; echo exit=$?` → `exit=0`; `grep -c FAIL` → `0`; `186 checks passed, 0 failed` (engine), `128 checks passed, 0 failed` (editor), `ok icons: coverage + grid bounds`, `ok icons: unique per type`, `1580 checks passed, 0 failed` |
| 2 | Largura 8, entrada `0b00101000`: os 4 modos → `index` 3 / 5 / 0 / 7, `present = 1` | passou | `make test` → `ok   bit finder` e `ok   bit finder (after save/load)` (os `expect(0..3, 0b00101000, …)` de `test_bit_finder`) |
| 3 | Sem bit: `0x00` em `Lowest-order one` e `0xFF` em `Lowest-order zero` → `present = 0`, `index = 0`; `index` com 3 bits para largura 8 | passou | mesmo teste: `expect(0, 0x00, 0, 0)`, `expect(2, 0xff, 0, 0)` (e os modos 1 e 3), mais `CHECK(L.ports[0].width == 3 …)`; saída `ok   bit finder` |
| 4 | Galeria: componente `Bit Finder` em caixa com `?`; barra de status `106 components` | passou | `./vibesim --gallery --scale 1 --screenshot /tmp/b4f2_gallery.png --frames 8 --size 1500x900 --hidden` → `wrote /tmp/b4f2_gallery.png (1500x900)`; imagem aberta: célula `Bit Finder` depois de `Bit Counter`, caixa com `?`; status `106 components, 0 wires` |
| 5 | Folha de ícones: célula `Bit Finder` com caixa e `?`, diferente de `Probe`; nenhum `MISSING` | passou | `./vibesim --icon-sheet --scale 1 --screenshot /tmp/b4f2_sheet.png --frames 8 --size 1500x900 --hidden` → `wrote /tmp/b4f2_sheet.png (1500x900)`; imagem aberta: `Bit Finder` = caixa com `?`, `Probe` = pílula, nenhuma célula `MISSING` |
| 6 | Nada novo em `src/io`, `src/editor`, `src/app`; nenhum arquivo de imagem novo | passou | `git diff --stat -- src/io src/editor src/app` → vazio · `git status --short` → nenhum `??` de imagem (só `_plan/Retorno/Bloco_04/` e `_plan/Verificacao/Bloco_04/`) |

Fumaça extra (fora do checklist):
- Entrada flutuante: `test_bit_finder` confere `index` e `present` em erro (passou).
- Arquivo `.vsim` escrito à mão em `/tmp/b4f2.vsim` com `c Bit%20Finder 10 10 0 label=find`, `c Bit%20Counter 10 18 0` e `c Bit%20Finder 20 10 1 mode=3` → `./vibesim /tmp/b4f2.vsim --scale 1 --screenshot /tmp/b4f2_file.png --frames 8 --size 900x600 --hidden` → abriu (`Opened b4f2.vsim`, `3 components`); caixa do mesmo tamanho do `Bit Counter`, rótulo `find` visível, segunda instância rotacionada.

## Pendências / dúvidas
- Com orientação vertical (facing 1 ou 3), os nomes de porta `present` e `index` ficam lado a lado na borda e se encostam (visto em `/tmp/b4f2_file.png`). Na orientação padrão ficam legíveis. Não mexi: o pedido não define nomes curtos e o desenho dos nomes de porta é genérico em `src/ui/ui.cppm`.
- No terminal WSL, `git status --short` lista ` M third_party/imgui/backends/vulkan/generate_spv.sh` e ` M vibesim.jpg`. São só mudança de modo de arquivo (`100644 → 100755`), com data de 2026-12-10, anteriores a esta fase; não toquei neles.
- `--zoom`/`--center` não tiveram efeito junto com `--gallery` (a galeria se ajusta sozinha à janela). Fora do escopo (`src/app/`).
- O manual em `docs/` não cita o componente novo (`documentar_manual` desligado).
