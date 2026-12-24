# Retorno · Bloco 04 · Fase 01

Status: implementada

## O que foi feito
- `src/model/types.cppm`: `CompType::OddParity` e `CompType::EvenParity` no fim do grupo `Gates` (depois de `CtrlInverter`).
- `src/model/registry.cppm`: duas linhas em `kTypes` na mesma posição do enum (`"Odd Parity"` com `.icon = "2k+1"`, `"Even Parity"` com `.icon = "2k"`, ambas `kGateFlags`, categoria `Gates`); `is_parity()` novo; `is_gate()` passa a incluir os dois tipos (antes era só a faixa `And..Xnor`), o que dá a eles o mínimo de 2 entradas no painel de propriedades e as bolinhas de negação por entrada; `layout_of()` usa o mesmo `case` de `AND`/`OR`/`XOR` (mesmas portas e mesmo corpo). Valores padrão: os de `make_component()` (`width = 1`, `inputs = 2`), iguais aos das outras portas, sem `case` novo.
- `src/sim/engine.cpp`: os dois tipos entram no `case` de `Xor`/`Xnor`. `OddParity` = paridade bit a bit (`pv | px`); `EvenParity` = o inverso, como `Xnor`. Entrada flutuante ou em erro: mesmo `px` do `XOR`. O modo "Exactly one" do `XOR` (`mode == 1`) é ignorado nas paridades.
- `src/render/scene.cppm`: `case` explícito com `shape(SH_BOX)` para os dois tipos.
- `src/ui/ui.cppm` (`draw_component_overlay`): `case` novo que escreve `info(c.type).icon` (`2k+1` / `2k`) no centro da caixa. Necessário porque, sendo `is_gate`, os tipos não são `boxy` e o `default` não escreveria o texto.
- `src/ui/icons.cppm`: `kOddParity` (caixa larga + texto `2k+1`) e `kEvenParity` (caixa + texto `2k`), incluídos em `kIcons` na posição do enum.
- `tests/test_engine.cpp`: `test_parity` (tabela-verdade de 3 entradas de 1 bit, barramento de 4 bits, entrada flutuante), registrado na lista `tests` do `main` (roda direto e depois de salvar/carregar); `test_parity_file_roundtrip` (grava com `save_project`, lê com `load_project`, compara tipo, posição, orientação e `Props`), chamado no `main`.
- `README.md`: `odd parity, even parity` na linha `Gates` da lista de componentes.
- `src/sim/netlist.cpp`: não foi preciso mexer.

## Documentação de código (se `etapas.documentar_codigo`)
- `src/model/registry.cppm` (comentário de uma linha em `is_parity` e em `is_gate`), `src/sim/engine.cpp` (porquê de ignorar o modo), `src/render/scene.cppm` e `src/ui/ui.cppm` (porquê do `case`), `src/ui/icons.cppm` (o que os dois ícones representam), `tests/test_engine.cpp` (uma linha por bloco de teste). Estilo do repo: `//` curto, em inglês. Exceções: nenhuma.

## Estruturas de dados (se criou ou alterou alguma)
- Estrutura: `CompType` (`src/model/types.cppm`) · Chaves: `OddParity`, `EvenParity` · Valores controlados: enum fechado; `Count` continua o último · Origem única de: a identidade do tipo.
- Estrutura: `kTypes` (`src/model/registry.cppm`) · Chaves: `name` (`Odd Parity`, `Even Parity`: nome na paleta e chave gravada no `.vsim`), `category` (`Gates`), `flags` (`kGateFlags`), `icon` (`2k+1`, `2k`) · Valores controlados: `flags` do conjunto `PropFlag` · Origem única de: nome, categoria, propriedades editáveis e texto da caixa (o overlay do canvas lê `info(type).icon`, não repete a string).
- Estrutura: `kIcons` (`src/ui/icons.cppm`) · Chaves: índice = `CompType` · Origem única de: desenho do ícone de paleta. O texto `2k+1` / `2k` aparece aqui uma segunda vez, como em `RAM`/`ROM`/`Pri` (os ícones são dados `constexpr` sem dependência de `vs.registry`).
- Formato `.vsim`: sem mudança. Linha gravada: `c <nome do tipo> <x> <y> ...` com as mesmas chaves das outras portas.

## Bateria de testes (um item por linha do checklist)

Tudo rodado no WSL (`wsl -d Ubuntu`), raiz do repositório, com `GALLIUM_DRIVER=d3d12` nas capturas.

| # | Item do checklist | Resultado | Comando → saída |
|---|---|---|---|
| 1 | Build sem erro; `make test` sai com 0, sem `FAIL`, com `test_icons` | passou | `make -j8 CXX=g++-15; echo $?` → `0`, 0 linhas com `warning`/`error`. `make test CXX=g++-15; echo $?` → `0`; `grep -c FAIL` → `0`; `146 checks passed, 0 failed` (engine), `128 checks passed, 0 failed` (editor), `1525 checks passed, 0 failed` (icons: `ok icons: coverage + grid bounds`, `ok icons: unique per type`) |
| 2 | Tabela-verdade de 3 entradas (8 combinações cada) e barramento de 4 bits (`0b1100`, `0b1010` → `0b0110`) | passou | `./build/release/test_engine` → `ok   parity gates`, `ok   parity gates (after save/load)`. Teste: `test_parity` em `tests/test_engine.cpp` |
| 3 | Ida e volta pelo `vs.io` com os dois tipos; `examples/adder4.vsim` ainda abre | passou | `./build/release/test_engine` → `ok   parity gates file round trip` (`test_parity_file_roundtrip`: tipo, posição, orientação, `width=4`, `inputs=5`, `negate`, `label`). `./vibesim examples/adder4.vsim --scale 1 --screenshot /tmp/b4f1_old.png --frames 8 --size 1500x900 --hidden` → `wrote /tmp/b4f1_old.png (1500x900)`; imagem aberta: somador de 4 bits com os quatro `full adder` no canvas, barra de status `47 components, 5 wires` |
| 4 | Galeria: dois componentes novos em caixa com `2k+1` e `2k`; `104 components`; paleta com os dois itens no fim de `Gates`, com ícone | passou, com ressalva na paleta (ver Pendências) | `./vibesim --gallery --scale 1 --screenshot /tmp/b4f1_gallery.png --frames 8 --size 1500x900 --hidden` → `wrote /tmp/b4f1_gallery.png (1500x900)`; imagem aberta: canvas com `Odd Parity` (caixa `2k+1`) e `Even Parity` (caixa `2k`) na 3ª linha; barra de status `104 components, 0 wires`. Nessa captura a paleta termina em `XNOR` (o resto de `Gates` fica abaixo da área visível). Capturas extras: `/tmp/b4f1_palette.png` (mesmo comando + `--script /tmp/b4f1_palette.script --frames 20`, script = `uiclick 68 132` que fecha a pasta `Wiring`) mostra `Gates` inteira, terminando em `Odd Parity` e `Even Parity`, cada um com ícone de caixa; `/tmp/b4f1_zoom.png` (mesmo comando + `--zoom 40 --center 27,37`) mostra as duas caixas de perto, com 2 entradas e 1 saída |
| 5 | Folha de ícones: células `Odd Parity` (`2k+1`) e `Even Parity` (`2k`); nenhum `MISSING` | passou | `./vibesim --icon-sheet --scale 1 --screenshot /tmp/b4f1_sheet.png --frames 8 --size 1500x900 --hidden` → `wrote /tmp/b4f1_sheet.png (1500x900)`; imagem aberta: 52 células, as duas novas depois de `Controlled Inverter`, nenhuma com `MISSING` |
| 6 | `git diff --stat -- src/io src/editor src/app` sem nada novo; nenhum arquivo de imagem novo | passou | `git diff --stat -- src/io src/editor src/app` → só `src/app/app.cppm | 15 ++++++++++++++-`, que já estava modificado antes desta fase (não toquei). `git status --short` → nenhuma linha `??` de imagem; os `??` são `_plan/...` e `tests/ui/*.script` anteriores à fase |

Fumaça: a aplicação sobe nas três capturas (código de saída 0); nenhum processo ficou aberto.

## Pendências / dúvidas
- Item 4, paleta: com o comando exato do checklist (1500x900) a lista da paleta só chega até `XNOR`; o fim de `Gates` fica fora da área visível, com ou sem esta fase. A prova está em `/tmp/b4f1_palette.png`, feita com um script que fecha a pasta `Wiring` (o script está em `/tmp`, fora do repositório). Se o verificador precisar do comando exato mostrando o fim de `Gates`, o critério precisa de ajuste pelo planejador.
- `git status --short` no WSL lista `M vibesim.jpg` e `M third_party/imgui/backends/vulkan/generate_spv.sh` (diff de 0 linhas / mesmo tamanho em bytes). Não foram tocados nesta fase; parece diferença de modo ou de fim de linha entre o git do Windows e o do WSL. Fora do escopo.
- `README.md` e `src/ui/ui.cppm` já tinham mudanças não commitadas de outras fases; as desta fase são só a linha `Gates` do README e o `case` das paridades em `draw_component_overlay`.
- Manual do usuário (`docs/`) não cita os tipos novos; `documentar_manual` está desligado.
