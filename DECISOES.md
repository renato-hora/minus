# Decisões de Estruturas de Dados e Análise de Complexidade (Big-O) — Fase 2

Este documento detalha exclusivamente as estruturas de dados, otimizações e rotinas de validação implementadas por nossa parte na Fase 2 do sistema, a análise da sua complexidade temporal e espacial em **Big-O Notation ($\mathcal{O}$)**, a razão do uso das funções e o impacto na organização modular do código-fonte.

---

## 1. Mapeamento das Estruturas de Dados e Notação Big-O

### 1.1. Lista Duplamente Encadeada Ordenada (`struct Colecao_Lancamentos` e `No_Lancamento`)
- **Aplicação:** Armazenamento em ordem cronológica dos lançamentos efetivados (`lancamentos.c`), suportando lançamentos na data atual e lançamentos retroativos sem deslocar ou copiar registros já existentes.
- **Organização em Memória:** Cada elemento é encapsulado em um nó (`No_Lancamento`) que guarda o ponteiro para o `Lancamento` e dois ponteiros de encadeamento (`anterior` e `proximo`). A estrutura descritora `Colecao_Lancamentos` mantém ponteiros diretos para os extremos (`inicio` e `fim`) e o contador `quantidade`.

**Análise de Complexidade:**
- **Inserção na Data Atual (`Colecao_Lancamentos_Adicionar` — Melhor Caso):** $\mathcal{O}(1)$ temporal. A busca pela posição cronológica inicia pelo ponteiro `fim` e retrocede; como lançamentos correntes possuem data igual ou posterior ao último registro, o encadeamento ocorre imediatamente no final sem percorrer o histórico.
- **Inserção Retroativa (`Colecao_Lancamentos_Adicionar` — Caso Médio / Pior Caso):** $\mathcal{O}(M)$ temporal para localizar a posição correta via comparação lexicográfica de datas (`strcmp` no formato `AAAA/MM/DD HH:MM:SS`), onde $M$ é o total de lançamentos registrados, e $\mathcal{O}(1)$ para religar os ponteiros vizinhos.
- **Inserção, Remoção e Substituição por Posição (`Inserir_Na_Posicao`, `Remover_Da_Posicao`, `Substituir_Na_Posicao`):** $\mathcal{O}(1)$ nas extremidades (`0` e `quantidade`) e $\mathcal{O}(M)$ no meio para navegação até o nó, com $\mathcal{O}(1)$ para religamento de ponteiros.
- **Complexidade Espacial Auxiliar:** $\mathcal{O}(M)$ na Heap para os $M$ nós `No_Lancamento` alocados ($\mathcal{O}(1)$ por inserção).
- **Justificativa do Uso:** Substitui o vetor dinâmico da Fase 1 porque, em um vetor, inserir um lançamento antigo no início ou no meio exigiria deslocar todos os ponteiros subsequentes ($\mathcal{O}(M)$ cópias em memória). Com a lista duplamente encadeada, a inserção retroativa apenas atualiza os ponteiros `anterior` e `proximo` dos nós adjacentes, sem mover nem copiar nenhum lançamento existente.

---

### 1.2. Cache de Cursor Sequencial e Busca Bidirecional (`cache_no` e `cache_indice`)
- **Aplicação:** Otimização do acesso indexado na função `Colecao_Lancamentos_Obter_Indice` (`lancamentos.c`), utilizada durante a listagem completa de lançamentos (`Menu_Listar_Lancamentos`) e na geração de identificadores (`Obter_Proximo_Id`).
- **Organização em Memória:** Dois campos internos na `struct Colecao_Lancamentos`: um ponteiro para o último nó consultado (`No_Lancamento *cache_no`) e o seu índice correspondente (`int cache_indice`).

**Análise de Complexidade:**
- **Acesso Repetido ou Sequencial (`i == cache_indice`, `i == cache_indice + 1` ou `i == cache_indice - 1`):** $\mathcal{O}(1)$ temporal.
- **Acesso Aleatório (*Cache Miss*):** $\mathcal{O}(M)$ temporal (limitado a no máximo $M/2$ passos). Quando o índice solicitado não é adjacente ao cursor atual, o algoritmo escolhe a extremidade mais próxima: percorre a partir de `inicio` se $i \le M/2$, ou retrocede a partir de `fim` se $i > M/2$.
- **Listagem Completa do Histórico:** $\mathcal{O}(M \times P)$, onde $M$ é o número de lançamentos e $P$ a quantidade de partidas por lançamento.
- **Complexidade Espacial Auxiliar:** $\mathcal{O}(1)$ — armazena apenas um ponteiro e um inteiro na estrutura descritora.
- **Justificativa do Uso:** Resolve o conflito de desempenho entre a lista encadeada e o encapsulamento dos TADs opacos. Como `interface.c` não tem acesso direto aos ponteiros `proximo` e `anterior` da lista, percorre os registros por meio de laços `for` indexados ($i = 0, 1, \dots, M-1$). Sem o cache, cada iteração reiniciaria a travessia desde `inicio`, degradando a listagem para $\mathcal{O}(M^2)$. Funcionando como um marcador de posição, o cache avança um único ponteiro por passo em $\mathcal{O}(1)$ e é invalidado (`cache_no = NULL`, `cache_indice = -1`) em toda inserção ou remoção para evitar acessos a índices desatualizados ou ponteiros liberados.

---

## 2. Funções de Sincronização, Validação e Consolidação

### 2.1. Sincronização de Índice Cronológico com o Histórico (`Menu_Registrar_Lancamento` e `Menu_Avancar_Data`)
- **O que faz:** Logo após inserir um lançamento efetivado (ou efetivar um agendamento vencido) na lista cronológica, consulta `Colecao_Lancamentos_Buscar_Posicao_Por_Id` para obter o índice exato onde o registro foi encadeado antes de gravar a operação em `Historico_Operacoes`.
- **Por que é usada:**
  1. **Consistência do Desfazer/Refazer:** Como lançamentos retroativos entram no início ou no meio da lista em vez do final, assumir a última posição (`quantidade - 1`) faria com que as operações de **Desfazer** e **Refazer** removessem ou reinserissem lançamentos na posição errada.
  2. **Separação de Linhas do Tempo:** Mantém a coleção ordenada pela data contábil enquanto as pilhas de histórico preservam a ordem cronológica das ações do usuário.
- **Complexidade Temporal:** $\mathcal{O}(M)$ — percorre a lista até localizar o identificador recém-inserido.
- **Complexidade Espacial:** $\mathcal{O}(1)$ — utiliza apenas uma variável inteira auxiliar na *stack*.

---

### 2.2. Função `Ler_Data()` (Validação Estrita de Datas)
- **O que faz:** Lê a data como texto (`char buffer[20]`), exige comprimento exato de 10 caracteres no formato `AAAA/MM/DD`, detecta caracteres residuais colados via `sscanf("%d/%d/%d%c", ...)` e valida limites de ano (`1900`–`2100`), mês (`1`–`12`) e dias válidos por mês, incluindo anos bissextos.
- **Por que é usada:**
  1. **Integridade da Ordenação Cronológica:** Impede que strings malformadas (como `2026/11/14abc`, meses inexistentes ou `29/02` em anos não bissextos) entrem na coleção ou na fila de agendamentos e corrompam a comparação lexicográfica de datas.
  2. **Robustez de Entrada:** Rejeita qualquer erro de digitação antes de alocar memória ou alterar o estado do sistema.
- **Complexidade Temporal:** $\mathcal{O}(1)$ — opera sobre um buffer fixo de 20 bytes.
- **Complexidade Espacial:** $\mathcal{O}(1)$ — alocação estática na *stack*.

---

### 2.3. Função `Ler_Valor_Centavos()` (Validação Caractere a Caractere)
- **O que faz:** Antes de converter o texto digitado para centavos inteiros (`unsigned long long`), valida toda a string no `buffer[64]`, rejeitando sinais negativos, caracteres não numéricos (ex.: `12.3a`), múltiplos separadores decimais (ex.: `12,34,56`), separadores sem dígitos adjacentes (`.50` ou `120.`) e valores com mais de duas casas decimais (`10.999`).
- **Por que é usada:**
  1. **Prevenção de Conversão Parcial:** Evita que funções como `atoll` convertam apenas o prefixo numérico de uma entrada inválida e ignorem letras no meio do número.
  2. **Preservação da Regra de Ouro:** Garante que somente valores monetários exatos e estritamente positivos componham as partidas de débito e crédito.
- **Complexidade Temporal:** $\mathcal{O}(1)$ — percorre no máximo 63 caracteres.
- **Complexidade Espacial:** $\mathcal{O}(1)$ — buffer fixo de 64 bytes na *stack*.

---

### 2.4. Validação de Prefixo Hierárquico (`Menu_Criar_Conta`)
- **O que faz:** Verifica se o código hierárquico informado inicia exatamente com o código da categoria raiz selecionada seguido de ponto (`strncmp` e `cod_sub[len_raiz] == '.'`) e bloqueia códigos terminados em ponto (ex.: `1.`).
- **Por que é usada:**
  1. **Coerência Estrutural da Árvore:** Impede que o usuário selecione uma categoria principal (ex.: `[1] Ativo`) e cadastre uma subconta pertencente a outra raiz (ex.: `2.1`).
  2. **Prevenção de Códigos Incompletos:** Garante que todo nó filho possua um sufixo válido após o último separador.
- **Complexidade Temporal:** $\mathcal{O}(1)$ — comparações em strings de tamanho máximo fixo (64 bytes).
- **Complexidade Espacial:** $\mathcal{O}(1)$ — não aloca memória adicional.

---

### 2.5. Consolidação do Saldo Total (`Menu_Exibir_Saldo`)
- **O que faz:** Acumula o retorno recursivo de `Conta_Calcular_Saldo_Centavos` das 5 categorias principais em uma variável inteira `long long saldo_total_centavos` e exibe o `SALDO TOTAL` formatado ao final da hierarquia de contas.
- **Por que é usada:**
  1. **Visão Consolidada:** Permite visualizar imediatamente o saldo agregado de todas as categorias principais do plano de contas em uma única tela.
  2. **Precisão Monetária:** Realiza toda a soma em centavos inteiros antes de formatar a saída em reais, evitando erros acumulados de ponto flutuante.
- **Complexidade Temporal:** $\mathcal{O}(N)$, onde $N$ é o número total de contas nas 5 árvores de categorias.
- **Complexidade Espacial:** $\mathcal{O}(H)$ auxiliar na pilha de chamadas da recursão, onde $H$ é a altura máxima da árvore.

---

## 3. Resumo de Complexidade das Estruturas e Rotinas (Fase 2)

| Estrutura / Rotina | Operação Principal | Complexidade Temporal | Complexidade Espacial |
| :--- | :--- | :---: | :---: |
| **Lista Duplamente Encadeada (`Colecao_Lancamentos`)** | Inserção na data atual (via `fim`) | $\mathcal{O}(1)$ | $\mathcal{O}(1)$ |
| | Inserção retroativa (busca + religamento) | $\mathcal{O}(M)$ *(busca)* / $\mathcal{O}(1)$ *(ponteiros)* | $\mathcal{O}(1)$ |
| | Remoção / Substituição por posição | $\mathcal{O}(M)$ *(busca)* / $\mathcal{O}(1)$ *(ponteiros)* | $\mathcal{O}(1)$ |
| **Cache de Cursor (`cache_no` / `cache_indice`)** | Acesso sequencial por índice | $\mathcal{O}(1)$ | $\mathcal{O}(1)$ |
| | Acesso aleatório (*cache miss* bidirecional) | $\mathcal{O}(M)$ | $\mathcal{O}(1)$ |
| | Listagem completa de lançamentos | $\mathcal{O}(M \times P)$ | $\mathcal{O}(1)$ |
| **Sincronização de Histórico (`Buscar_Posicao_Por_Id`)** | Localização do índice cronológico inserido | $\mathcal{O}(M)$ | $\mathcal{O}(1)$ |
| **Validações (`Ler_Data` / `Ler_Valor_Centavos`)** | Parsing estrito de data e valor monetário | $\mathcal{O}(1)$ | $\mathcal{O}(1)$ |
| **Consolidação de Saldos (`Menu_Exibir_Saldo`)** | Exibição hierárquica e Saldo Total | $\mathcal{O}(N)$ | $\mathcal{O}(H)$ *(pilha de recursão)* |

*Legenda:*
- $M$: Total de lançamentos efetivados registrados na coleção.
- $P$: Quantidade de partidas por lançamento.
- $N$: Número total de contas nas 5 categorias do plano de contas.
- $H$: Altura máxima da árvore de contas.

---

## 4. Impacto na Organização Modular, TADs Opacos e Compilação

### 4.1. Preservação dos TADs Opacos
- **Encapsulamento Mantido:** Toda a transição de vetor dinâmico para lista duplamente encadeada com cache de cursor foi realizada exclusivamente dentro de `lancamentos.c`. Nenhum cabeçalho (`.h`) precisou expor campos internos das structs, e nenhum módulo cliente (`interface.c`, `historico.c`, `main.c`) teve sua interface pública alterada.

### 4.2. Gestão de Memória (Valgrind) e Compilação C11
- **Liberação Completa da Lista:** Em `Colecao_Lancamentos_Destruir`, cada nó `No_Lancamento` alocado dinamicamente é percorrido e liberado (`free`) juntamente com o seu respectivo `Lancamento`, mantendo zero vazamentos de memória e zero acessos inválidos no Valgrind.
- **Compilação Sem Warnings:** Todas as leituras com `scanf` e chamadas de sistema (`system`) verificam explicitamente o valor de retorno, garantindo compilação limpa sem avisos (`-Wunused-result`) sob `gcc -Wall -Wextra -std=c11`.


## Histórico de Operações (Desfazer / Refazer)

### (a) Quais estruturas de dados foram escolhidas e para quê

Para implementar o mecanismo de desfazer (*undo*) e refazer (*redo*), foram utilizadas **duas Pilhas Sequenciais Dinâmicas** (`pilha_desfazer` e `pilha_refazer`), encapsuladas na estrutura `Historico_Operacoes` (`historico.h` / `historico.c`).

Cada elemento empilhado é um `Registro_Operacao`, que armazena:
* O tipo da operação realizada (`INCLUSAO`, `EDICAO`, `REMOCAO`, além das variantes de `AGENDAMENTO` e `EFETIVACAO`);
* A posição original do lançamento na coleção (`posicao_colecao`);
* Os ponteiros para o estado anterior (`lancamento_anterior`) e/ou o novo estado (`lancamento_novo`) do lançamento afetado.

**Papel das estruturas e funções principais:**
* `Historico_Operacoes_Registrar_*` (Inclusão, Edição, Remoção, Agendamento e Efetivação): empilha um novo `Registro_Operacao` no topo de `pilha_desfazer` e limpa completamente a `pilha_refazer`.
* `Historico_Operacoes_Desfazer_Ultima`: desempilha o registro do topo de `pilha_desfazer`, reverte seus efeitos na coleção de lançamentos e nos saldos das contas via `Recalcular_Saldos_Lancamento`, e empilha esse mesmo registro no topo de `pilha_refazer`.
* `Historico_Operacoes_Refazer_Ultima`: desempilha o registro do topo de `pilha_refazer`, reaplica a alteração na coleção/fila e nos saldos das contas, e o devolve ao topo de `pilha_desfazer`.
* `Limpar_Pilha_Desfazer`, `Limpar_Pilha_Refazer` e `Historico_Operacoes_Destruir`: gerenciam o ciclo de vida e a posse de memória dos lançamentos descartados, evitando vazamentos de memória quando registros saem definitivamente do histórico.

---

### (b) Por que elas atendem aos requisitos melhor que as alternativas consideradas

1. **Aderência natural à política LIFO (*Last-In, First-Out*):** O requisito exige que a última operação realizada seja a primeira a ser desfeita, e a última desfeita seja a primeira a ser refeita. A pilha modela essa regra de negócio diretamente pelo acesso exclusivo ao topo, sem necessidade de buscas ou ordenações.
2. **Vetor dinâmico (`realloc`) vs. Lista Encadeada:** Optou-se por pilhas baseadas em array dinâmico (dobrando a capacidade a partir de 8 posições) em vez de nós encadeados com `malloc` individual. Como operações de desfazer/refazer acontecem em sequência na memória, o array dinâmico evita a sobrecarga de alocar/liberar pequenos nós a cada clique do usuário.
3. **Armazenamento de deltas/ponteiros vs. Snapshots completos do sistema:** Uma alternativa considerada seria salvar uma cópia inteira da `Colecao_Lancamentos` e dos saldos da `Tabela_Contas` a cada operação. Embora simples de implementar, isso multiplicaria o consumo de memória e tornaria cada registro $O(N)$ no total de lançamentos existentes. Armazenar apenas o `Registro_Operacao` (com os ponteiros para o lançamento alterado e sua posição) permite reverter a operação e recalcular apenas as partidas envolvidas.
4. **Duas pilhas separadas vs. Lista duplamente encadeada com cursor:** Usar duas pilhas isola os estados passados dos estados futuros, tornando a limpeza do histórico de *redo* (`Limpar_Pilha_Refazer`) uma operação direta de destruição dos ponteiros descartados, sem risco de corromper ponteiros vizinhos em uma lista.

---

### (c) Custo (tempo de execução) das operações principais

Considerando $P$ como o número de partidas dentro de um lançamento (geralmente $P = 2$), $N$ como o número de lançamentos na coleção e $K$ como a quantidade de operações acumuladas nas pilhas:

* **`Empilhar_Operacao` / `Desempilhar_Operacao`:** **$O(1)$ amortizado** para empilhar (devido ao crescimento exponencial da capacidade via `realloc`) e **$O(1)$ no pior caso** para desempilhar.
* **`Historico_Operacoes_Registrar_*`:** **$O(1)$ amortizado** no caso comum. Quando a `pilha_refazer` contém $M$ operações descartadas, o custo é **$O(M)$** para liberar a memória dos lançamentos órfãos (cada lançamento é destruído no máximo uma vez em todo o ciclo de vida do programa).
* **`Recalcular_Saldos_Lancamento`:** **$O(P)$**, pois percorre apenas as partidas do lançamento específico e localiza cada conta na `Tabela_Contas` (tabela hash) em $O(1)$ médio.
* **`Historico_Operacoes_Desfazer_Ultima` e `Historico_Operacoes_Refazer_Ultima`:**
  * Manipulação das pilhas e recálculo de saldos: **$O(P)$**.
  * Atualização da estrutura principal: **$O(N)$** no pior caso quando envolve inserir, remover ou substituir por índice na `Colecao_Lancamentos` (lista duplamente encadeada) ou manter a ordem cronológica na `Fila_Agendamentos`.
* **`Historico_Operacoes_Destruir`:** **$O(K)$**, percorrendo ambas as pilhas uma única vez para liberar os lançamentos que não estão mais referenciados nas estruturas principais.
