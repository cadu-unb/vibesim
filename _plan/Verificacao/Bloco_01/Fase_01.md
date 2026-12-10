# Verificação · Bloco 01 · Fase 01

Veredito: APROVADO
Contagem: OK 16 · FALHA 0 · NÃO VERIFICÁVEL 1 · NÃO PEDIDO 0

Verificado em 2026-12-10, no WSL (Ubuntu), raiz do repositório, `GALLIUM_DRIVER=d3d12`. Capturas próprias em `/tmp/verif_b1f1/` (fora do repositório). O único NÃO VERIFICÁVEL é um detalhe do relatório ("sem aviso"), não um critério de aceite, por isso não vira ressalva.

| # | Item (critério ou afirmação) | Marca | Evidência |
|---|---|---|---|
| C1a | `make -j$(nproc) CXX=g++-15` termina sem erro | OK | saída `make: Nothing to be done for 'all'.`, `echo $?` → `0`; `make -q` → `0`; `vibesim` (20:54:22) mais novo que `src/app/app.cppm` (20:54:10), e o binário já traz `--scale` e `uiclick` (itens C2 a C4) |
| C1b | `make test CXX=g++-15; echo $?` imprime `0`, com `N checks passed, 0 failed` | OK | `TEST_EXIT=0`; `97 checks passed, 0 failed` (test_engine) e `103 checks passed, 0 failed` (test_editor) |
| C2 | `./vibesim --help` contém `--scale` | OK | `usage: vibesim [file.vsim] [--demo] [--light] [--run] [--scale S]` + 2 linhas; exit 0 |
| C3a | `--scale 1` e `--scale 2` geram dois PNG 1500x900 não vazios | OK | `wrote ... (1500x900)`, exit 0 nos dois; `file` → `PNG image data, 1500 x 900, 8-bit/color RGBA`; 5401378 bytes cada |
| C3b | Em `s1` a paleta `Components` mostra `XOR` | OK | `/tmp/verif_b1f1/s1.png` aberto: grupo `Gates` lista `AND, OR, NOT, XOR, NAND, NOR, XNOR` |
| C3c | Em `s2` o texto é visivelmente maior e `XOR` não aparece na paleta | OK | `/tmp/verif_b1f1/s2.png` aberto: texto cerca de 2x; paleta acaba em `Tunnel` e no topo cortado do item seguinte; `s1` x `s2` diferem em 435.277 pixels |
| C4 | `uiclick 58 768` + `wait 3` destaca `half adder` em `Circuits` e a etiqueta do canvas diz `half adder` | OK | `/tmp/verif_b1f1/click.png` aberto: linha `half adder` destacada, etiqueta `half adder` (`not simulated...`), barra de status `4 components`; em `s1`, sem script, etiqueta `gallery`. Coordenada (58, 768) usada sem ajuste |
| C5a | `git status --short` lista por esta fase só `src/app/app.cppm` e `README.md` | OK | ` M .gitignore`, ` M README.md`, ` M _plan/_duvidas/01_interface_logisim.md`, ` M src/app/app.cppm`, `?? _plan/Retorno/`; `.gitignore` e `_plan/` estão na lista de exceções do critério |
| C5b | `git diff --stat -- src/sim src/io` não imprime nada | OK | saída vazia; também vazia para `src/model src/ui src/render tests docs CHANGELOG.md` |
| R1 | `Args` ganhou `double scale = 0` | OK | `src/app/app.cppm:165` |
| R2 | `ws.ui_scale` usa `args_.scale` quando > 0, antes de `load_fonts` | OK | `src/app/app.cppm:181` (`load_fonts` em `:183`) |
| R3 | `--scale S` lido com `std::atof` em `run_app` | OK | `src/app/app.cppm:637` |
| R4 | `uiclick PX PY` em `run_script`, ao lado de `click`, usando `script_queue_` (aperta/solta) | OK | `src/app/app.cppm:319-324`; funcionamento em C4 |
| R5 | `README.md`: `[--scale S]` na linha de opções e `uiclick PX PY` na lista de comandos | OK | `git diff -- README.md`: só essas duas linhas mudaram (+3/-2) |
| R6 | Valor inválido em `--scale` cai na escala do monitor (premissa do pedido) | OK | capturas próprias contra a execução sem `--scale`: `--scale abc` difere em 334 px, `--scale -3` em 341 px, `--scale 0` em 23 px, `--scale 1` em 340 px (ruído do contador de fps e do Timing); `--scale 2` difere em 435.277 px |
| R7 | Documentação de código: comentários em `Args::scale`, `ws.ui_scale`, `--scale` e `uiclick` no bloco acima de `run_script`; sem público novo | OK | `src/app/app.cppm:165`, `:180`, `:283-284`, `:637`; `//`, inglês, explicam o porquê; diff não traz função/classe nova nem lógica além do pedido |
| R8 | A compilação de `app.cppm` e o link rodaram "sem aviso" | NÃO VERIFICÁVEL | o build já estava em dia (`Nothing to be done`); recompilar exigiria `make clean` ou tocar no fonte, e o verificador não altera o projeto |

## Falhas e lacunas
- Nenhuma falha.
- Escopo: o diff da fase tem só `src/app/app.cppm` (+13/-2) e `README.md` (+3/-2), dentro do "Pode mexer". Nenhum critério ficou sem cobertura no relatório.
- `_plan/_duvidas/01_interface_logisim.md` apareceu como alterado durante esta verificação (não estava no `git status` do início). Fica em `_plan/`, que o critério 5 exclui, e o relatório não o cita; não foi mudança desta fase conferida aqui.
- `third_party/imgui/backends/vulkan/generate_spv.sh` e `vibesim.jpg` não aparecem como alterados no git do WSL (aparecem no git do Windows), como o relatório já anotou. Não afeta o critério 5.

## Não verificado
- R8: ausência de avisos do compilador na compilação de `app.cppm` (build incremental sem nada a recompilar).
- Comportamento de `uiclick` com janela visível (sem `--hidden`), em que o mouse real pode interferir: o pedido só exige o caso `--hidden`.
