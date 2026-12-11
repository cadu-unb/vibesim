# Índice do planejamento

Pedido: aproximar a interface do VibeSim da do Logisim. Fonte: `_plan/print/INVENTARIO.md`, prints em `_plan/print/` e `_plan/print2/`. Decisões do usuário: `_plan/_duvidas/01_interface_logisim.md` e `_plan/_duvidas/02_revisao_do_plano.md`.

Atualizado em 2026-12-10, depois da revisão geral do plano.

## Ordem de execução recomendada

Um bloco de cada vez, em ordem. As fases marcadas "aprovada" já rodaram fora de ordem e não se repetem.

1. Bloco 01: Fase 04, depois Fase 05.
2. Bloco 02: Fases 02, 03, 04.
3. Bloco 03: Fases 02, 03.
4. Bloco 04: Fases 01, 02, 03; depois replanejar a Fase 04.

## Bloco 01 · Ícones gráficos na paleta (U1, U3)

| Fase | Título | Status | Depende de |
|---|---|---|---|
| [01](Bloco_01/Fase_01.md) | Apoio de captura (`--scale` e `uiclick`) | aprovada | nada |
| [02](Bloco_01/Fase_02.md) | Módulo de ícones, folha de ícones e ícones de Wiring e Gates (21) | aprovada com ressalvas | B01·F01 |
| [03](Bloco_01/Fase_03.md) | Ícones dos 29 tipos restantes e cobertura total | aprovada | B01·F02 |
| [04](Bloco_01/Fase_04.md) | Ícone de pasta e hierarquia; folha em escala maior; teste de ordem dos ícones | pendente | B01·F03 |
| [05](Bloco_01/Fase_05.md) | Alvos de clique por nome nos scripts (`uiclick @nome`) | pendente | B01·F01, B03·F01 |

## Bloco 02 · Barra de ferramentas e botões de circuito (U2, U4, U5)

| Fase | Título | Status | Depende de |
|---|---|---|---|
| [01](Bloco_02/Fase_01.md) | Reordenar circuitos no editor (`move_circuit`) | aprovada | nada |
| [02](Bloco_02/Fase_02.md) | Botões de circuito com ícone (`+` `↑` `↓` `✕`) | pendente | B02·F01, Bloco 01 |
| [03](Bloco_02/Fase_03.md) | Barra de ferramentas com ícones | pendente | B02·F02 |
| [04](Bloco_02/Fase_04.md) | Atalhos de componente na barra (pinos, NOT, AND, OR) | pendente | B02·F03 |

## Bloco 03 · Zoom clicável e menus (U6, U7)

| Fase | Título | Status | Depende de |
|---|---|---|---|
| [01](Bloco_03/Fase_01.md) | Controle de zoom clicável | aprovada | B01·F01 |
| [02](Bloco_03/Fase_02.md) | Menus `Project`, `Window` e `Help` (itens com função) | pendente | B02·F01, B01·F05 |
| [03](Bloco_03/Fase_03.md) | Itens de menu sem função equivalente (desativados) | pendente | B03·F02 |

## Bloco 04 · Componentes que faltam (seção 4 do inventário)

Só começa com os blocos 01 a 03 aprovados (decisão do usuário).

| Fase | Título | Status | Depende de |
|---|---|---|---|
| [01](Bloco_04/Fase_01.md) | `Odd Parity` e `Even Parity` | pendente | Blocos 01 a 03 |
| [02](Bloco_04/Fase_02.md) | `Bit Finder` | pendente | B04·F01 |
| [03](Bloco_04/Fase_03.md) | `Random Generator` | pendente | B04·F02 |
| [04](Bloco_04/Fase_04.md) | Segunda leva: Transistor, Transmission Gate, Joystick, Keyboard, TTY | **bloqueada** | B04·F01 a F03, replanejamento |

## Bloco 05 · Aparência do subcircuito (U8)

Reservado, sem fases. Decisão do usuário: entra depois, como bloco novo. A planejar quando os blocos 01 a 04 estiverem aprovados. Vai mexer no formato `.vsim`.

## Aguardando decisão (arquivo `02_revisao_do_plano.md`)

- Dúvida 1: layout do painel esquerdo como no Logisim (bloco novo, se aceito; afeta B02·F02).
- Dúvida 2: mover o controle de zoom para a barra de status (fase nova no bloco 03, se aceito).
- Dúvida 3: fase de revisão visual contra as prints no fim do bloco 03.
- Dúvida 4: ritmo do ciclo e dos commits.

## Fora do plano por decisão

- U9 (interface em PT-BR): o usuário decidiu manter inglês por ora.
- `Arquivo`, `Editar`, `Simular` espelhados do Logisim: aguardam a dúvida 4.3 do arquivo `01_interface_logisim.md`.
