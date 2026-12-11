# Dúvidas · Interface no estilo Logisim

Escopo: decisões da seção 7 de `_plan/print/INVENTARIO.md`. Estado geral em 2026-12-10: 4 fechadas (D1, D2, D3, D5), D4 respondida com uma pendência aberta (4.3), que não trava nenhuma fase.

<a id="indice"></a>
## Índice

| Nº | Estado | Resumo |
|---|---|---|
| [1](#d1) | ✅ | Estilo dos ícones |
| [2](#d2) | ✅ | Os 9 componentes que faltam |
| [3](#d3) | ✅ | Idioma da interface |
| [4](#d4) | 🟡📢 | Itens dos menus Projeto, Janela, Ajuda |
| ↳ [4.1](#d4) | ✅ | Itens de painel saem do menu View? |
| ↳ [4.2](#d4-2) | ✅ | Itens de menu sem função equivalente |
| ↳ [4.3](#d4) | 🔴 | Espelhar também Arquivo, Editar, Simular? |
| [5](#d5) | ✅ | Aparência do subcircuito entra no escopo? |

🔴 aberta · 🟡 respondida com pendência · ✅ fechada · 🚨 urgente · 📢 subdúvida aberta · ⏸️ stand-by · ⛔ fora do escopo por ora

<a id="d1"></a>
## 1 · ✅ Estilo dos ícones

**Contexto:** a paleta mostra texto abreviado (`IN`, `&`, `>=1`) e a toolbar só texto. Os ícones novos têm de ser próprios: nada copiado do Logisim (GPL). Exemplo: o item `AND` hoje mostra `&`; passaria a mostrar a forma em D.

- **A** ⭐ Ícones vetoriais próprios, descritos como primitivas (linha, arco, círculo, texto) numa tabela em módulo sem ImGui e desenhados com `ImDrawList`. 👍 nítidos em 16 px, servem também para ferramentas da toolbar (seta, mão, play), testáveis sem janela (teste falha se faltar ícone). 👎 50 desenhos feitos à mão; a forma pode divergir um pouco da do canvas.
- **B** Miniatura do próprio componente, renderizada pelo SDF do canvas para uma textura. 👍 ícone idêntico ao componente. 👎 componentes em caixa (somador, mux, RAM) viram retângulo com texto ilegível em 16 px; exige render para textura; não cobre as ferramentas da toolbar; cobertura difícil de testar sem janela.
- **C** Híbrido: SDF para as portas, `ImDrawList` para o resto. 👍 portas idênticas ao canvas. 👎 dois caminhos de código para manter e para testar.

⭐ **Recomendação:** A.

❓ **Pergunta:** A, B ou C?

📝 **Decisão:** A, ícones vetoriais próprios desenhados com `ImDrawList`. Resposta do usuário em 2026-12-10: "A;"

📦 Os blocos 1 e 2 seguem como planejados.

[⬆️ Voltar ao índice](#indice)

<a id="d2"></a>
## 2 · ✅ Os 9 componentes que faltam

**Contexto:** o Logisim tem 9 itens que o VibeSim não tem: Paridade ímpar, Paridade par, Indexador de bits, Gerador de valor aleatório, Transistor, Porta de Transmissão, Joystick, Teclado, TTY. Todos mexem no motor (`src/sim/`) e criam nomes novos no `.vsim`. Exemplo: Paridade ímpar é combinacional e barata; Teclado e TTY pedem buffer de caracteres e janela própria.

- **A** Todos os 9 agora, antes da interface. 👍 biblioteca completa cedo. 👎 atrasa os blocos 1 a 3; Transistor e Porta de Transmissão mexem na resolução de barramento, risco alto.
- **B** ⭐ Depois dos blocos 1 a 3, em duas levas: primeiro os 4 baratos (2 paridades, Indexador, Gerador aleatório), depois os 5 caros. 👍 interface fecha primeiro; risco do motor fica isolado. 👎 biblioteca completa demora mais.
- **C** Só os 4 baratos, depois dos blocos 1 a 3; os 5 caros ficam fora. 👍 custo baixo. 👎 a árvore nunca bate 100% com a do Logisim.
- **D** Nenhum. 👍 zero risco no motor. 👎 9 lacunas permanentes.

⭐ **Recomendação:** B.

❓ **Pergunta:** A, B, C ou D?

📝 **Decisão:** B, depois dos blocos 1 a 3, em duas levas: 4 baratos primeiro, 5 caros depois. Resposta do usuário em 2026-12-10: "B;"

📦 O bloco 4 começa só com os blocos 1 a 3 aprovados. A leva dos 5 caros é dividida em fases quando a leva dos 4 baratos estiver aprovada.

[⬆️ Voltar ao índice](#indice)

<a id="d3"></a>
## 3 · ✅ Idioma da interface

**Contexto:** o app inteiro está em inglês; as prints do Logisim estão em PT-BR (`Portas`, `Somador`). Atenção: `TypeInfo.name` (ex.: `Input Pin`) é ao mesmo tempo o nome na paleta e a chave gravada no `.vsim`. Traduzir exige um nome de exibição separado, sem tocar na chave.

- **A** ⭐ Manter inglês por ora. 👍 nenhum trabalho; igual ao upstream do fork. 👎 difere das prints.
- **B** PT-BR fixo. 👍 igual às prints. 👎 afasta do upstream; todo texto novo passa a ser traduzido.
- **C** Os dois, com seletor no menu. 👍 serve aos dois públicos. 👎 maior custo: tabela de textos e toda string da interface passa por ela.

⭐ **Recomendação:** A agora; se quiser PT-BR, vira um bloco próprio depois dos blocos 1 a 3.

❓ **Pergunta:** A, B ou C?

📝 **Decisão:** A, manter inglês por ora. Resposta do usuário em 2026-12-10: "A;"

📦 Os blocos 1 a 4 escrevem tooltips, rótulos e nomes de menu em inglês.

[⬆️ Voltar ao índice](#indice)

<a id="d4"></a>
## 4 · 🟡📢 Itens dos menus Projeto, Janela, Ajuda

**Contexto:** as prints mostram só os nomes dos menus, não o conteúdo. Hoje existem `File`, `Edit`, `Simulate`, `View`. Exemplo: adicionar circuito hoje só existe como botão `+ Add` no painel `Circuits`.

- **A** ⭐ Mínimo, só com funções que o app já tem. `Project`: Add circuit, Remove circuit, Move up, Move down, Set as main, Rename. `Window`: mostrar/ocultar cada painel (Components, Circuits, Properties, Timing) e Reset layout. `Help`: Keyboard shortcuts (lista dos atalhos) e About (nome, versão, link do repositório). 👍 nada novo no motor; cabe numa fase. 👎 menus mais curtos que os do Logisim.
- **B** Só `Project` e `Help` como em A; sem `Window`. 👍 menor. 👎 fica um menu a menos que nas prints.
- **C** Espelhar o Logisim item a item. 👍 mais fiel. 👎 preciso que você liste os itens (as prints não mostram) e vários não têm função equivalente no VibeSim.

⭐ **Recomendação:** A.

❓ **Pergunta:** A, B ou C?

📝 **Decisão:** C, espelhar o Logisim item a item, pelas prints de `_plan/print2/`. Resposta do usuário em 2026-12-10: "C; Vide `_docs\print2`, mais prints;" (a pasta é `_plan/print2/`).

📦 Itens com função equivalente no VibeSim entram já (Bloco 03 · Fase 02): `Project` (Add Circuit..., Move Circuit Up, Move Circuit Down, Set As Main Circuit, Remove Circuit), `Window` (Minimize, Maximize, Close, nome do projeto aberto), `Help` (About...). Os demais dependem de 4.2.

📢 **Pendências:**

| Nº | Estado | Subdúvida |
|---|---|---|
| 4.1 | ✅ | Não se aplica com a opção C. O menu `View` do VibeSim continua como está (tema, grade, zoom, painéis): o Logisim não tem equivalente e nada é removido. |
| 4.2 | ✅ | Ver bloco [4.2](#d4-2): itens sem função equivalente aparecem cinza. |
| 4.3 | 🔴 | As prints também mostram `Arquivo`, `Editar` e `Simular`. Espelhar esses três também (ex.: `Abrir recente`, `Fechar`, `Imprimir`, `Habilitar simulação`), ou ficam como estão? O pedido original (U7) cobre só `Projeto`, `Janela` e `Ajuda`. ⭐ Ficam como estão. |

🔗 Os nomes ficam em inglês (`Project`, `Window`, `Help`), pela [dúvida 3](#d3).

[⬆️ Voltar ao índice](#indice)

<a id="d4-2"></a>
### 4.2 · ✅ Itens de menu sem função equivalente

**Contexto:** 15 itens das prints não têm função no VibeSim. `Project`: Carregar biblioteca, Descarregar bibliotecas, Restaurar forma padrão, Ver ferramentas, Ver simulações, Editar layout do circuito, Editar forma do circuito, Analisar circuito, Obter estatísticas do circuito, Opções. `Window`: Análise Combinacional, Preferências. `Help`: Tutorial, Guia do Usuário, Biblioteca de Referência. Exemplo: `Analisar circuito` abre no Logisim uma janela de tabela-verdade que o VibeSim não tem.

- **A** ⭐ Aparecem **cinza** (desativados), na posição certa. 👍 menu visualmente igual às prints; custo baixo; cada item é ligado quando a função existir. 👎 menu com muitos itens mortos.
- **B** Ficam de fora até a função existir. 👍 menu só com o que funciona. 👎 difere das prints.
- **C** Implementar as funções. 👍 fidelidade total. 👎 vários blocos novos (bibliotecas, análise combinacional, preferências, ajuda embutida); os três de aparência já dependem do bloco da [dúvida 5](#d5).

⭐ **Recomendação:** A. Os três itens de `Help` podem abrir o `README` e a pasta `docs/` em vez de ficarem cinza, se você quiser.

❓ **Pergunta:** A, B ou C?

📝 **Decisão:** A, os 15 itens aparecem cinza (desativados), na posição certa. Resposta do usuário em 2026-12-10: "A;"

📦 Bloco 03 · Fase 03 destravada e reescrita com essa decisão. Os três itens de `Help` também ficam cinza (a sugestão de abrir o `README` não foi pedida).

[⬆️ Voltar a 4](#d4)

<a id="d5"></a>
## 5 · ✅ Aparência do subcircuito entra no escopo?

**Contexto:** o Logisim alterna entre Layout e Aparência do circuito (segunda linha da toolbar) e deixa desenhar a caixa do subcircuito. No VibeSim a aparência é fixa: caixa com o nome e os pinos (U8 do inventário).

- **A** ⭐ Fora do escopo. 👍 nenhum custo. 👎 a segunda linha de botões do Logisim não terá equivalente.
- **B** Entra depois, como bloco novo. 👍 mais fiel. 👎 pede editor de aparência e muda o formato `.vsim`.

⭐ **Recomendação:** A.

❓ **Pergunta:** A ou B?

📝 **Decisão:** B, entra depois, como bloco novo. Resposta do usuário em 2026-12-10: "B;"

📦 Fica reservado o Bloco 05 (aparência do subcircuito), a planejar depois dos blocos 1 a 4. Vai mexer no formato `.vsim`.

[⬆️ Voltar ao índice](#indice)