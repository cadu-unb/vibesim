# Índice do planejamento

Pedido: aproximar a interface do VibeSim da do Logisim. Fonte: `_plan/print/INVENTARIO.md`, prints em `_plan/print/` e `_plan/print2/`. Decisões do usuário: `_plan/_duvidas/01_interface_logisim.md`.

Atualizado em 2026-12-10.

## Bloco 01 · Ícones gráficos na paleta (U1, U3)

| Fase | Título | Status | Depende de |
|---|---|---|---|
| [01](Bloco_01/Fase_01.md) | Apoio de captura (`--scale` e `uiclick`) | pendente | nada |
| [02](Bloco_01/Fase_02.md) | Módulo de ícones, folha de ícones e ícones de Wiring e Gates (21) | pendente | B01·F01 |
| [03](Bloco_01/Fase_03.md) | Ícones dos 29 tipos restantes e cobertura total | pendente | B01·F02 |
| [04](Bloco_01/Fase_04.md) | Ícone de pasta e hierarquia na paleta | pendente | B01·F03 |

## Bloco 02 · Barra de ferramentas e botões de circuito (U2, U4, U5)

| Fase | Título | Status | Depende de |
|---|---|---|---|
| [01](Bloco_02/Fase_01.md) | Reordenar circuitos no editor (`move_circuit`) | pendente | nada |
| [02](Bloco_02/Fase_02.md) | Botões de circuito com ícone (`+` `↑` `↓` `✕`) | pendente | B02·F01, Bloco 01 |
| [03](Bloco_02/Fase_03.md) | Barra de ferramentas com ícones | pendente | B02·F02 |
| [04](Bloco_02/Fase_04.md) | Atalhos de componente na barra (pinos, NOT, AND, OR) | pendente | B02·F03 |

## Bloco 03 · Zoom clicável e menus (U6, U7)

| Fase | Título | Status | Depende de |
|---|---|---|---|
| [01](Bloco_03/Fase_01.md) | Controle de zoom clicável | pendente | B01·F01 |
| [02](Bloco_03/Fase_02.md) | Menus `Project`, `Window` e `Help` (itens com função) | pendente | B02·F01, B01·F01 |
| [03](Bloco_03/Fase_03.md) | Itens de menu sem função equivalente | **bloqueada** | B03·F02, dúvida 4.2 |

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

## Fora do plano por decisão

- U9 (interface em PT-BR): o usuário decidiu manter inglês por ora.
- `Arquivo`, `Editar`, `Simular` espelhados do Logisim: aguardam a dúvida 4.3.
