# Bloco 04 · Fase 04: Segunda leva (Transistor, Transmission Gate, Joystick, Keyboard, TTY)

Status: bloqueada

## Pedido

Depois dos quatro componentes baratos (fases 01 a 03 deste bloco), faltam os cinco caros do Logisim: `Transistor`, `Transmission Gate`, `Joystick`, `Keyboard`, `TTY`.

Esta fase é só um marcador: **não deve ser implementada como está**. Ela será dividida em fases próprias (previsão: uma para Transistor e Transmission Gate, uma para Joystick, uma para Keyboard e TTY) quando as fases 01 a 03 estiverem aprovadas, porque o desenho depende de ler o motor com calma:

- Transistor e Transmission Gate conduzem ou isolam um sinal: interagem com a resolução de barramento (tri-state e pull) em `src/sim/engine.cpp`.
- Joystick é entrada interativa no canvas (arrastar), como o `Button` é hoje para clique.
- Keyboard e TTY guardam uma fila de caracteres e recebem teclado; TTY desenha texto no canvas.

## Premissas

- **Decisão do usuário (2026-12-10):** os cinco caros entram depois dos quatro baratos, numa segunda leva.
- O replanejamento pode abrir dúvidas novas para o usuário (ex.: tamanho do TTY, tipos P e N do transistor).

## Depende de

- Bloco 04 · Fases 01, 02 e 03 aprovadas.
- Replanejamento pelo `planejador` (dividir em fases).

## Escopo

- Pode mexer: a definir no replanejamento.
- Não mexer: tudo, até o replanejamento. Sem `git add`, commit, push ou stash.

## Checklist de verificação (critérios de aceite)

> Base para seguir em frente: a próxima fase só começa depois que todos estes itens forem confirmados em `Verificacao`. O planejador só escreve a lista; quem confere é o verificador.

Provisório; será reescrito, por componente, no replanejamento.

- [ ] 1. `make -j$(nproc) CXX=g++-15` termina sem erro; `make test CXX=g++-15; echo $?` imprime `0`, sem `FAIL`, incluindo `test_icons` (todo tipo novo tem ícone).
- [ ] 2. Cada um dos cinco tipos tem teste próprio em `tests/test_engine.cpp` e aparece rotulado na captura `./vibesim --gallery --scale 1 --screenshot /tmp/b4f4_gallery.png --frames 8 --size 1500x900 --hidden`, com a barra de status dizendo `118 components`.
