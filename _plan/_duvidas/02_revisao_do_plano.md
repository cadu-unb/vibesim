# Dúvidas · Revisão do plano (2026-12-10)

Escopo: decisões que saíram da revisão geral, depois de 5 fases aprovadas. Estado geral: 4 abertas. Nenhuma trava as fases já planejadas.

<a id="indice"></a>
## Índice

| Nº | Estado | Resumo |
|---|---|---|
| [1](#d1) | 🔴 | Layout do painel esquerdo como no Logisim |
| [2](#d2) | 🔴 | Lugar do controle de zoom |
| [3](#d3) | 🔴 | Revisão visual contra as prints no fim |
| [4](#d4) | 🔴 | Ritmo do ciclo e dos commits |

🔴 aberta · 🟡 respondida com pendência · ✅ fechada · 🚨 urgente · 📢 subdúvida aberta · ⏸️ stand-by · ⛔ fora do escopo por ora

<a id="d1"></a>
## 1 · 🔴 Layout do painel esquerdo como no Logisim

**Contexto:** a maior diferença visual que sobra não é de ícone, é de arrumação. No Logisim o painel esquerdo é uma árvore só (projeto → circuitos → pastas de componentes) com a tabela de atributos logo abaixo. No VibeSim os circuitos ficam num painel `Circuits` separado e as propriedades num painel `Properties` à direita. Nenhuma fase planejada mexe nisso. Exemplo: nas prints, `main` aparece dentro da árvore, acima de `Conexão`.

- **A** ⭐ Bloco novo, depois do bloco 3 e antes do bloco 4: os circuitos viram os primeiros nós da árvore `Components`, os botões `+` `↑` `↓` `✕` ficam acima dela e `Properties` vai para baixo da árvore, à esquerda. 👍 é o que mais aproxima a tela das prints. 👎 mexe no layout padrão e nos painéis; a fase dos botões de circuito (Bloco 02 · Fase 02) é refeita em parte.
- **B** Só mover `Properties` para baixo da paleta, à esquerda; `Circuits` continua separado. 👍 barato, uma fase. 👎 árvore ainda diferente das prints.
- **C** Não mexer no layout. 👍 nenhum custo; quem já usa o VibeSim não estranha. 👎 a tela segue com cara diferente do Logisim mesmo com todos os ícones.

⭐ **Recomendação:** A. Se for A, vale decidir **antes** de rodar o Bloco 02 · Fase 02, para os botões já nascerem no lugar certo.

❓ **Pergunta:** A, B ou C?

[⬆️ Voltar ao índice](#indice)

<a id="d2"></a>
## 2 · 🔴 Lugar do controle de zoom

**Contexto:** o controle `[−] 100% [+]` foi feito no canto inferior direito do canvas e aprovado, mas ficou com três defeitos pequenos registrados: cobre o circuito quando há componente naquele canto (na demo, fica sobre a saída `Carry`), o fantasma do componente em colocação passa por baixo dele, e os tooltips não têm o atraso dos outros botões. No Logisim o zoom fica fora do canvas, no canto inferior esquerdo da janela.

- **A** ⭐ Mover para a barra de status, à esquerda, com botões ImGui comuns. 👍 some com os três defeitos de uma vez; fica onde o Logisim põe. 👎 uma fase curta a mais.
- **B** Deixar como está. 👍 nenhum custo. 👎 os três defeitos ficam.

⭐ **Recomendação:** A.

❓ **Pergunta:** A ou B?

[⬆️ Voltar ao índice](#indice)

<a id="d3"></a>
## 3 · 🔴 Revisão visual contra as prints no fim

**Contexto:** cada fase é conferida contra o próprio checklist, mas ninguém compara a tela final com as prints do Logisim lado a lado. Dá para todas as fases passarem e o conjunto ainda destoar (tamanho de ícone, espaçamento, cor). Exemplo: os ícones da paleta ficaram com 18 px e traço de uma cor só; nas prints os ícones têm cor de preenchimento.

- **A** ⭐ Uma fase de revisão no fim do bloco 3: o verificador gera capturas nos dois temas, põe ao lado das prints e entrega uma **lista de diferenças** (não aprova nem reprova). Você escolhe quais viram ajuste. 👍 pega o que o checklist por fase não pega. 👎 uma rodada a mais, e possíveis fases de ajuste depois.
- **B** Você mesmo olha o app aberto e me diz o que ajustar. 👍 sem custo de ciclo. 👎 depende do seu tempo; nada fica registrado.
- **C** Não revisar. 👍 mais rápido. 👎 risco de o conjunto destoar.

⭐ **Recomendação:** A.

❓ **Pergunta:** A, B ou C?

[⬆️ Voltar ao índice](#indice)

<a id="d4"></a>
## 4 · 🔴 Ritmo do ciclo e dos commits

**Contexto:** hoje `ciclo.parar_entre_fases` está `true`, então o ciclo para depois de cada fase e você precisa mandar seguir. E o changelog prevê um commit por bloco, mas os blocos rodaram intercalados e o código de três blocos acabou num commit só. Exemplo: `src/ui/ui.cppm` recebeu zoom (bloco 3) e ícones (bloco 1) antes de qualquer commit.

- **A** ⭐ `parar_entre_fases: false` (o ciclo só para em bloqueio, ressalva ou reprovação final) e blocos **em ordem**, um de cada vez, com um commit ao fim de cada bloco. 👍 menos idas e vindas; commits batem com os blocos. 👎 você vê menos pontos de parada.
- **B** Manter `true` e um commit por fase aprovada. 👍 controle fino; cada commit é pequeno. 👎 muitas confirmações e muitos commits.
- **C** Como está. 👍 nada muda. 👎 os atritos de hoje continuam.

⭐ **Recomendação:** A.

❓ **Pergunta:** A, B ou C?

[⬆️ Voltar ao índice](#indice)
