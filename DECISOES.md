# Decisões de Estruturas de Dados e Análise de Complexidade (Big-O) — Fase 1

Este documento detalha exclusivamente as estruturas de dados escolhidas para a Fase 1 do sistema, a análise da sua complexidade temporal e espacial em **Big-O Notation ($\mathcal{O}$)**, e a razão do uso das funções, estruturas de dados, etc., e a organização modular do código-fonte.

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

### 2.3. Função `Limpar_Buffer()`
* **O que faz:** Lê e descarta todos os caracteres residuais presentes no buffer de entrada padrão (`stdin`), caractere por caractere, até encontrar uma quebra de linha (`\n`) ou o fim do fluxo de dados (`EOF`).
* **Por que é usada:**
    1. **Robustez e Prevenção de Loops Infinitos:** Quando o `scanf` tenta ler um tipo específico (como `%d` para um número inteiro) e o utilizador introduz um tipo inválido (como uma letra), o `scanf` falha e recusa-se a consumir o caractere. Esse caractere inválido fica preso no buffer. Sem a função `Limpar_Buffer`, a próxima iteração do menu tentaria ler o mesmo caractere repetidamente em frações de segundo, resultando num loop infinito.
    2. **Integridade na Leitura de Strings:** Após leituras numéricas ou leituras de texto com limite de espaço, a quebra de linha (a tecla *Enter* primida pelo utilizador) ou restos de palavras ficam no `stdin`. A limpeza garante que os `scanf` subsequentes (especialmente aqueles baseados em `[^\n]`) iniciem com a memória do teclado totalmente limpa, impedindo que "engulam" lixo de operações anteriores e pulem etapas de cadastro.
* **Complexidade Temporal:** $\mathcal{O}(C)$, onde $C$ é o número de caracteres residuais atualmente presos no buffer do teclado. Para efeitos práticos e de interação humana, a complexidade é considerada instantânea.
* **Complexidade Espacial:** $\mathcal{O}(1)$ — aloca estritamente uma única variável primitiva auxiliar (`int c`) na pilha de chamadas (*call stack*), não consumindo memória adicional.

---
## 3. Resumo de Complexidade das Estruturas

* **Árvore N-ária (`Conta`):**
  * **Pesquisa de Nó por Código (`Buscar_Conta`):** Complexidade temporal $\mathcal{O}(N)$ e espacial $\mathcal{O}(1)$.
  * **Percurso e Agregação de Saldos (`Calcular_Saldo_Centavos`):** Complexidade temporal $\mathcal{O}(V)$ e espacial auxiliar $\mathcal{O}(H)$ *(pilha de recursão)*.
* **Pilha Explícita (`Conta**`):**
  * **Operações Push / Pop:** Complexidade temporal $\mathcal{O}(1)$ e espacial auxiliar $\mathcal{O}(D)$ *(memória heap)*.
* **Vetor Dinâmico (`Lancamento`):**
  * **Inserção ao Fim:** Complexidade temporal $\mathcal{O}(1)$ *amortizado* e espacial $\mathcal{O}(1)$.
  * **Leitura Completa de Partidas:** Complexidade temporal $\mathcal{O}(M \times P)$ e espacial $\mathcal{O}(1)$.
* **Buffer Monetário (`char[64]`):**
  * **Parsing de Valor Monetário (`Ler_Valor_Centavos`):** Complexidade temporal $\mathcal{O}(1)$ e espacial $\mathcal{O}(1)$ *(stack)*.
* **Rotinas de Interface (`limpar/esperar`):**
  * **Limpeza e Pausa de Ecrã:** Complexidade temporal $\mathcal{O}(1)$ e espacial $\mathcal{O}(1)$.
| **Organização Modular** | Separação do código em arquivos | Sem impacto | Sem impacto |

*Legenda:*
* $N$: Número total de contas na árvore.
* $V$: Número total de contas na subárvore consultada ($V \le N$).
* $H$: Altura máxima da árvore.
* $D$: Profundidade/largura do percurso na pilha.
* $M$: Total de lançamentos registrados.
* $P$: Quantidade de partidas por lançamento.
---


## 4. Organização Modular do Projeto

### 4.1. Divisão em Módulos
* **Aplicação:** Separação do código-fonte em arquivos independentes, cada um com uma responsabilidade única.
* **Organização em Arquivos:** Cada módulo é composto por um par `.h` (interface pública) e `.c` (implementação). As exceções são `tipos.h`, que contém apenas declarações de tipos, e `main.c`, que não possui cabeçalho.

| Módulo | Responsabilidade | Interface pública (`.h`) |
| :--- | :--- | :--- |
| **`tipos.h`** | Tipos compartilhados | `struct Conta`, `struct Partida`, `struct Lancamento` e os enums `Estado_Programa`, `Tipo_Conta`, `Tipo_Partida` |
| **`contas.c / contas.h`** | Árvore N-ária de contas | `Criar_Conta`, `Buscar_Conta`, `Exibir_Saldo`, `Atualizar_Saldos_Lancamento`, `Liberar_Contas` |
| **`lancamentos.c / lancamentos.h`** | Histórico de lançamentos e partidas | `Registrar_Lancamentos`, `Listar_Lancamentos`, `Liberar_Lancamentos` |
| **`interface.c / interface.h`** | Menu e rotinas de entrada e saída | `Menu`, `Limpar_Tela`, `Limpar_Buffer`, `Esperar`, `Ler_Valor_Centavos`, `Obter_Data_Hora_Atual` |
| **`main.c`** | Ponto de entrada | Cria as cinco contas principais, executa o laço do menu e libera a memória |

---

### 4.2. Dependências entre Módulos
* **Nos cabeçalhos:** `contas.h`, `lancamentos.h` e `interface.h` incluem apenas `tipos.h` (`interface.h` inclui também `<stddef.h>`, para `size_t`). Os cabeçalhos, portanto, não formam ciclos.
* **Nas implementações:**
    * `contas.c` inclui `contas.h` e `interface.h`.
    * `lancamentos.c` inclui `lancamentos.h`, `contas.h` e `interface.h`.
    * `interface.c` inclui `interface.h`, `contas.h` e `lancamentos.h`, pois `Menu` aciona os demais módulos.
    * `main.c` inclui `tipos.h`, `contas.h`, `lancamentos.h` e `interface.h`.
* **Justificação do Uso:** A dependência mútua entre `interface` e os módulos `contas` e `lancamentos` não gera inclusão circular pois todos os cabeçalhos dependem apenas de `tipos.h`, que fica na base.

---

### 4.3. Interfaces e Encapsulamento
* **O que faz:** Cada `.h` expõe apenas os protótipos que outros módulos precisam. As funções auxiliares ficam restritas ao `.c` com `static`:
    * `contas.c`: `Calcular_Saldo_Centavos`, `Alocar_Conta`, `Adicionar_Conta_Filha`, `Exibir_Contas_Hierarquia`.
    * `lancamentos.c`: `Regra_Ouro`, `Salvar_Lancamento`, `Ler_Uma_Partida`, `Coletar_Partidas`.
* **motivo do uso:**
    1. **Include guards (`#ifndef` / `#define` / `#endif`):** Todos os cabeçalhos (`TIPOS_H`, `CONTAS_H`, `LANCAMENTOS_H`, `INTERFACE_H`) os utilizam, permitindo incluir o mesmo arquivo em vários lugares sem erro de redefinição.
    2. **Encapsulamento:** Os detalhes de implementação ficam escondidos; os demais módulos dependem somente das funções declaradas no `.h`.
    3. **Estado sem variáveis globais:** `main.c` mantém as contas principais, o vetor de lançamentos, a quantidade e a capacidade, e os repassa por parâmetro ao `Menu` e, a partir dele, aos outros módulos.

---

### 4.4. Justificação da Modularização
1. **Separação de Responsabilidades:** Cada arquivo trata de um único assunto, o que facilita localizar e corrigir erros.
2. **Trabalho em Paralelo:** Os integrantes do grupo podem editar módulos diferentes com menos conflitos.

---

### 4.5. Compilação
* **Makefile:** Usa `gcc` com `-Wall -Wextra`, compila todos os `.c` do diretório (`$(wildcard *.c)`) e é refeito quando qualquer `.c` ou `.h` muda.
    * `make` gera o executável `minus`.
    * `make clean` remove o executável.
* **Flags de aviso:** `-Wall -Wextra` ativam avisos adicionais do compilador, como o de função usada sem declaração (por exemplo, quando falta um `#include`).

---

### 4.6. Impacto na Complexidade
* **Complexidade Temporal:** Sem alteração. A modularização não muda os algoritmos das seções 1 e 2; as chamadas entre módulos são chamadas de função comuns, sem custo assintótico adicional.
* **Complexidade Espacial:** Sem alteração.



# 5- Parte da conversão monetária:

Estruturas de dados escolhidas:
-long long e unsigned long, armazenando os valores monetários em centavos;
-buffer de texto temporario (char[64]);
-Conta com ponteiros para Contas-Filhas

Justificativas das escolhas:
- Se usassemos double ou float iria gerar imprecisões quando fossem feitas as operações, por isso decidimos converter os valores para centavos em long long e assim fazer as operações e o uso do unsigned long long é só para quando tiver valores muito altos e não dar overflow
- Com o buffer temporário, conseguimos utilizar tanto "," quanto "." para representar os valores, como por exemplo 120,00 é igual a 120.00
- A árvore reflete naturalmente a relação de subordinação entre contas parentes e filhas. A consolidação do saldo de uma conta-pai depende diretamente da soma dos saldos da sua subárvore, tornando a navegação por nós mais direta e intuitiva do que buscas em listas planas.

Custo Computacional:
Ler_Valor_Centavos:Tempo: $O(1)$ — O comprimento máximo da entrada é limitado a 63 caracteres pelo buffer. As chamadas strchr, strlen e atoll executam em tempo constante na prática.Espaço: $O(1)$ — Alocação fixa de 64 bytes na pilha de execução.Calcular_Saldo_Centavos:Tempo: $O(V)$ — Onde $V$ é o número total de contas na subárvore a partir da conta consultada. A função realiza uma busca em profundidade (DFS), visitando cada nó exatamente uma vez.Espaço (Memória Auxiliary): $O(H)$ — Onde $H$ é a altura máxima da árvore de contas, referente ao espaço utilizado pela pilha de chamadas da recursão. Em estruturas rasas (2 a 4 níveis), o consumo de memória é desprezível.
