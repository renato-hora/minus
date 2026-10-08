# Decisões de Estruturas de Dados e Análise de Complexidade (Big-O) — Fase 1

Este documento detalha exclusivamente as estruturas de dados escolhidas para a Fase 1 do sistema, a análise da sua complexidade temporal e espacial em **Big-O Notation ($\mathcal{O}$)**, e a razão do uso das funções, estruturas de dados, etc.

---

## 1. Mapeamento das Estruturas de Dados e Notação Big-O

### 1.1. Árvore N-ária (`struct Conta`)
* **Aplicação:** Representação hierárquica do plano de contas (Pai $\rightarrow$ Filho $\rightarrow$ Neto).
* **Organização em Memória:** Cada nó contém um vetor dinâmico de ponteiros (`Conta **contas_filhas`) para os seus nós inferiores.

**Análise de Complexidade:**
* **Inserção de Subconta (`Adicionar_Conta_Filha`):** $\mathcal{O}(1)$ *amortizado*. A alocação no vetor de ponteiros utiliza expansão por duplicação.
* **Busca por Código (`Buscar_Conta`):** $\mathcal{O}(N)$ no pior caso, onde $N$ é o total de contas. Percorre os nós da árvore sequencialmente até encontrar o código.
* **Cálculo de Saldo da Subárvore (`Calcular_Saldo_Centavos`):** $\mathcal{O}(K)$ temporal, onde $K$ é o número de nós pertencentes à subárvore consultada ($K \le N$).
* **Complexidade Espacial Auxiliar:** $\mathcal{O}(H)$ na pilha de chamadas (*call stack*), onde $H$ é a altura máxima da árvore.

---

### 1.2. Vetores Dinâmicos com Redimensionamento Geométrico
* **Aplicação:**
    * Histórico global de lançamentos (`Lancamento *todos_lancamentos`).
    * Lista de partidas por lançamento (`Partida *partidas`).
    * Lista de subcontas filhas (`Conta **contas_filhas`).
* **Estratégia de Expansão:** Sempre que a capacidade do vetor é atingida, a sua dimensão é dobrada (`capacidade * 2`) via `realloc`.

**Análise de Complexidade:**
* **Inserção de Elemento:** $\mathcal{O}(1)$ *amortizado*.
    * *Por que não expandir $+1$ a cada inserção?* A expansão de $1$ em $1$ exigiria copiar todos os elementos anteriores em cada novo registo, resultando numa complexidade acumulada ineficiente de $\mathcal{O}(N^2)$. Dobrando a capacidade, o custo de cópia ocorre apenas em intervalos de potência de 2 ($1, 2, 4, 8, 16\dots$), garantindo custo médio constante por inserção.
* **Acesso Direto por Índice:** $\mathcal{O}(1)$.
* **Listagem do Histórico:** $\mathcal{O}(M \times P)$, onde $M$ é o número de lançamentos e $P$ o número de partidas por lançamento.

---

### 1.3. Pilha Explícita na Heap (`Conta **pilha`)
* **Aplicação:** Navegação iterativa na árvore dentro da função `Buscar_Conta`.
* **Organização em Memória:** Um vetor dinâmico de ponteiros alocado na Heap que funciona como uma estrutura LIFO (*Last-In, First-Out*).

**Análise de Complexidade:**
* **Empilhar e Desempilhar:** $\mathcal{O}(1)$.
* **Complexidade Espacial Auxiliar:** $\mathcal{O}(D)$, onde $D$ é a largura/profundidade máxima atingida durante a travessia.
* **Justificação do Uso:** Substitui a recursão na pesquisa de contas para evitar o risco de *Stack Overflow* (estouro da pilha de chamadas do sistema operativo) em árvores de grande profundidade.

---

## 2. Funções de Controlo de Interface e Ecrã

### 2.1. Função `limpar_tela()`
* **O que faz:** Executa a limpeza do console (através de comandos de sistema como `system("cls")` / `system("clear")`).
* **Por que é usada:**
    1. **Organização Visual:** Impede que o texto de operações anteriores (como listagens antigas ou mensagens de erro já resolvidas) acumule no ecrã.
    2. **Manutenção do Estado da Interface:** Garante que cada menu ou relatório seja apresentado num ecrã limpo, simulando a navegação de uma aplicação gráfica.
* **Complexidade Temporal:** $\mathcal{O}(1)$ — invoca uma instrução pontual de limpeza.
* **Complexidade Espacial:** $\mathcal{O}(1)$ — não aloca memória adicional.

### 2.2. Função `esperar()`
* **O que faz:** Interrompe temporariamente a execução do programa até que o utilizador coloque uma tecla.
* **Por que é usada:**
    1. **Controlo do Tempo de Leitura:** Sem esta pausa, o programa executaria o `limpar_tela()` imediatamente depois de imprimir um relatório ou mensagem de confirmação, fazendo com que a informação desaparecesse antes do usuário conseguir ler.
    2. **Sincronização de Fluxo:** Cria um ponto de confirmação consciente ("Aperte ENTER para continuar...") entre a visualização dos dados e o regresso ao menu principal.
* **Complexidade Temporal:** $\mathcal{O}(1)$ — aguarda pela leitura de um único caráter no buffer de entrada.
* **Complexidade Espacial:** $\mathcal{O}(1)$ — utiliza apenas o buffer de entrada padrão (`stdin`).

---

## 3. Tabela Resumo de Complexidade das Estruturas

| Estrutura de Dados | Operação Principal | Complexidade Temporal | Complexidade Espacial |
| :--- | :--- | :---: | :---: |
| **Árvore N-ária (`Conta`)** | Pesquisa de Nó por Código | $\mathcal{O}(N)$ | $\mathcal{O}(1)$ |
| | Percurso e Agregação de Saldos | $\mathcal{O}(K)$ | $\mathcal{O}(H)$ *(pilha de recursão)* |
| **Pilha Explícita (`Conta**`)** | Operações Push / Pop | $\mathcal{O}(1)$ | $\mathcal{O}(D)$ *(memória heap)* |
| **Vetor Dinâmico (`Lancamento`)** | Inserção ao Fim | $\mathcal{O}(1)$ *amortizado* | $\mathcal{O}(1)$ |
| | Leitura Completa de Partidas | $\mathcal{O}(M \times P)$ | $\mathcal{O}(1)$ |
| **Rotinas de Interface (`limpar/esperar`)** | Limpeza e Pausa de Ecrã | $\mathcal{O}(1)$ | $\mathcal{O}(1)$ |

*Legenda:*
* $N$: Número total de contas na árvore.
* $K$: Número de nós na subárvore consultada ($K \le N$).
* $H$: Altura máxima da árvore.
* $D$: Profundidade/largura do percurso na pilha.
* $M$: Total de lançamentos registados.
* $P$: Quantidade de partidas por lançamento.




# Sobre a questão da parte da monetária:

Estruturas de dados escolhidas:
-long long e unsigned long, armazenando os valores monetários em centavos;
-buffer de texto temporario(char[64];
-Conta com ponteiros para Contas-Filhas

Justificativas das escolhas:
- Se usassemos double ou float iria gerar imprecisões quando fossem feitas as operações, por isso decidimos converter os valores para centavos em long long e assim fazer as operações e o uso do unsigned long long é só para quando tiver valores muito altos e não dar overflow
- Com o buffer temporário, conseguimos utilizar tanto "," quanto "." para representar os valores, como por exemplo 120,00 é igual a 120.00
- A árvore reflete naturalmente a relação de subordinação entre contas parentes e filhas. A consolidação do saldo de uma conta-pai depende diretamente da soma dos saldos da sua subárvore, tornando a navegação por nós mais direta e intuitiva do que buscas em listas planas.

Custo Computacional:
Ler_Valor_Centavos:Tempo: $O(1)$ — O comprimento máximo da entrada é limitado a 63 caracteres pelo buffer. As chamadas strchr, strlen e atoll executam em tempo constante na prática.Espaço: $O(1)$ — Alocação fixa de 64 bytes na pilha de execução.Calcular_Saldo_Centavos:Tempo: $O(V)$ — Onde $V$ é o número total de contas na subárvore a partir da conta consultada. A função realiza uma busca em profundidade (DFS), visitando cada nó exatamente uma vez.Espaço (Memória Auxiliary): $O(H)$ — Onde $H$ é a altura máxima da árvore de contas, referente ao espaço utilizado pela pilha de chamadas da recursão. Em estruturas rasas (2 a 4 níveis), o consumo de memória é desprezível.
