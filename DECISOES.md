# Decisões de Projeto — MINUS

---

# Fase 1 — Fundações: Contas, Lançamentos e Saldos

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

## 3. Resumo de Complexidade das Estruturas (Fase 1)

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

*Legenda:*
* $N$: Número total de contas na árvore.
* $V$: Número total de contas na subárvore consultada ($V \le N$).
* $H$: Altura máxima da árvore.
* $D$: Profundidade/largura do percurso na pilha.
* $M$: Total de lançamentos registrados.
* $P$: Quantidade de partidas por lançamento.

---

## 4. Organização Modular do Projeto (Fase 1)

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

### 4.2. Dependências entre Módulos
* **Nos cabeçalhos:** `contas.h`, `lancamentos.h` e `interface.h` incluem apenas `tipos.h` (`interface.h` inclui também `<stddef.h>`, para `size_t`). Os cabeçalhos, portanto, não formam ciclos.
* **Nas implementações:**
    * `contas.c` inclui `contas.h` e `interface.h`.
    * `lancamentos.c` inclui `lancamentos.h`, `contas.h` e `interface.h`.
    * `interface.c` inclui `interface.h`, `contas.h` e `lancamentos.h`, pois `Menu` aciona os demais módulos.
    * `main.c` inclui `tipos.h`, `contas.h`, `lancamentos.h` e `interface.h`.
* **Justificação do Uso:** A dependência mútua entre `interface` e os módulos `contas` e `lancamentos` não gera inclusão circular pois todos os cabeçalhos dependem apenas de `tipos.h`, que fica na base.

### 4.3. Interfaces e Encapsulamento
* **O que faz:** Cada `.h` expõe apenas os protótipos que outros módulos precisam. As funções auxiliares ficam restritas ao `.c` com `static`:
    * `contas.c`: `Calcular_Saldo_Centavos`, `Alocar_Conta`, `Adicionar_Conta_Filha`, `Exibir_Contas_Hierarquia`.
    * `lancamentos.c`: `Regra_Ouro`, `Salvar_Lancamento`, `Ler_Uma_Partida`, `Coletar_Partidas`.
* **Motivo do uso:**
    1. **Include guards (`#ifndef` / `#define` / `#endif`):** Todos os cabeçalhos (`TIPOS_H`, `CONTAS_H`, `LANCAMENTOS_H`, `INTERFACE_H`) os utilizam, permitindo incluir o mesmo arquivo em vários lugares sem erro de redefinição.
    2. **Encapsulamento:** Os detalhes de implementação ficam escondidos; os demais módulos dependem somente das funções declaradas no `.h`.
    3. **Estado sem variáveis globais:** `main.c` mantém as contas principais, o vetor de lançamentos, a quantidade e a capacidade, e os repassa por parâmetro ao `Menu` e, a partir dele, aos outros módulos.

### 4.4. Justificação da Modularização
1. **Separação de Responsabilidades:** Cada arquivo trata de um único assunto, o que facilita localizar e corrigir erros.
2. **Trabalho em Paralelo:** Os integrantes do grupo podem editar módulos diferentes com menos conflitos.

### 4.5. Compilação
* **Makefile:** Usa `gcc` com `-Wall -Wextra`, compila todos os `.c` do diretório (`$(wildcard *.c)`) e é refeito quando qualquer `.c` ou `.h` muda.
    * `make` gera o executável `minus`.
    * `make clean` remove o executável.
* **Flags de aviso:** `-Wall -Wextra` ativam avisos adicionais do compilador, como o de função usada sem declaração (por exemplo, quando falta um `#include`).

### 4.6. Impacto na Complexidade
* **Complexidade Temporal:** Sem alteração. A modularização não muda os algoritmos das seções 1 e 2; as chamadas entre módulos são chamadas de função comuns, sem custo assintótico adicional.
* **Complexidade Espacial:** Sem alteração.

## 5. Conversão Monetária

**Estruturas de dados escolhidas:**
- `long long` e `unsigned long long`, armazenando os valores monetários em centavos;
- buffer de texto temporário (`char[64]`);
- `Conta` com ponteiros para Contas-Filhas.

**Justificativas das escolhas:**
- Se usássemos `double` ou `float` iria gerar imprecisões quando fossem feitas as operações, por isso decidimos converter os valores para centavos em `long long` e assim fazer as operações, e o uso do `unsigned long long` é para representar os valores positivos das partidas com folga.
- Com o buffer temporário, conseguimos utilizar tanto `,` quanto `.` para representar os valores, como por exemplo `120,00` equivalente a `120.00`.
- A árvore reflete naturalmente a relação de subordinação entre contas pai e filhas. A consolidação do saldo de uma conta-pai depende diretamente da soma dos saldos da sua subárvore, tornando a navegação por nós mais direta e intuitiva do que buscas em listas planas.

**Custo Computacional:**
- `Ler_Valor_Centavos`: Tempo $\mathcal{O}(1)$ — o comprimento máximo da entrada é limitado a 63 caracteres pelo buffer. As chamadas `strchr`, `strlen` e `atoll` executam em tempo constante na prática. Espaço $\mathcal{O}(1)$ — alocação fixa de 64 bytes na pilha de execução.
- `Calcular_Saldo_Centavos`: Tempo $\mathcal{O}(V)$ — onde $V$ é o número total de contas na subárvore a partir da conta consultada. A função realiza uma busca em profundidade (DFS), visitando cada nó exatamente uma vez. Espaço auxiliar $\mathcal{O}(H)$ — onde $H$ é a altura máxima da árvore de contas, referente à pilha de chamadas da recursão.

---

# Fase 2 — O Razão Vivo: Histórico, Correções e Hierarquia

Este documento detalha exclusivamente as estruturas de dados, otimizações e rotinas de validação implementadas na Fase 2 do sistema, a análise da sua complexidade temporal e espacial em **Big-O Notation ($\mathcal{O}$)**, a razão do uso das funções e o impacto na organização modular do código-fonte.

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

### 1.3. Lista Duplamente Encadeada do Extrato (`struct Extrato` e `No_Extrato`)
- **Aplicação:** Extrato navegável de uma conta (`extrato.c` / `extrato.h`), que permite percorrer, lançamento a lançamento, os lançamentos que movimentam a conta escolhida, avançando e retrocedendo no tempo a partir do ponto em que o usuário está.
- **Organização em Memória:** Cada elemento é um nó (`No_Extrato`) com um ponteiro `const Lancamento *` (o nó aponta para o lançamento já existente na coleção, sem copiá-lo e sem ser dono dele) e dois ponteiros de encadeamento (`anterior` e `proximo`). A estrutura descritora `Extrato` mantém `inicio`, `fim` e `atual`, sendo `atual` o cursor que indica o lançamento exibido. A lista é montada em `Extrato_Criar`, que percorre a `Colecao_Lancamentos` em ordem cronológica e encadeia no final apenas os lançamentos que possuem alguma partida na conta informada (`Movimentacao_Bancaria`, por comparação de código com `strcmp`). Ao ser criado, o cursor é posicionado em `fim`, isto é, no lançamento mais recente.

**Análise de Complexidade:**
- **Montagem (`Extrato_Criar`):** $\mathcal{O}(M \times P)$ temporal — percorre os $M$ lançamentos da coleção (cada acesso sequencial por índice custa $\mathcal{O}(1)$ graças ao cache de cursor do item 1.2) e examina as $P$ partidas de cada um; a inserção de cada nó no final da lista é $\mathcal{O}(1)$. Espacialmente, $\mathcal{O}(K)$ na Heap, onde $K \le M$ é a quantidade de lançamentos que movimentam a conta.
- **Avançar, Retroceder e Consultar o Lançamento Atual (`Extrato_Avancar`, `Extrato_Voltar`, `Extrato_Atual`):** $\mathcal{O}(1)$ temporal e $\mathcal{O}(1)$ espacial — cada passo apenas move o ponteiro `atual` para `proximo` ou `anterior`, em qualquer posição da lista e em qualquer sentido.
- **Destruição (`Extrato_Destruir`):** $\mathcal{O}(K)$ temporal e $\mathcal{O}(1)$ espacial auxiliar — percorre a lista guardando o `proximo` antes de liberar cada nó. Libera apenas os nós e a estrutura descritora, nunca os lançamentos, que continuam pertencendo à coleção.
- **Justificativa do Uso:**
  1. **Retroceder sem percorrer tudo desde o início:** O requisito proíbe que voltar no extrato exija reiniciar a travessia. Com o ponteiro `anterior`, retroceder é um único passo, simétrico ao avançar.
  2. **Por que uma lista própria e não a coleção global:** A coleção guarda os lançamentos de todas as contas. Navegar por ela com acesso indexado e pular os lançamentos de outras contas faria cada passo de retrocesso varrer, no pior caso, $\mathcal{O}(M)$ lançamentos alheios. Com a lista filtrada, cada passo é $\mathcal{O}(1)$, e o custo $\mathcal{O}(M \times P)$ de filtrar é pago uma única vez, ao abrir o extrato.
  3. **Encapsulamento:** Como `interface.c` não enxerga os ponteiros internos de `No_Lancamento`, a lista do extrato é construída apenas com as funções públicas de `lancamentos.h`, sem alterar `lancamentos.c`.
  4. **Ciclo de vida seguro:** O extrato é criado ao abrir a tela e destruído ao sair dela. As operações que descartam ou substituem lançamentos (edição, remoção e desfazer/refazer) não ocorrem enquanto o extrato está aberto, o que evita ponteiros pendentes para lançamentos liberados.

---

## 2. Funções de Sincronização, Validação e Consolidação (Fase 2)

### 2.1. Sincronização de Índice Cronológico com o Histórico (`Menu_Registrar_Lancamento` e `Menu_Avancar_Data`)
- **O que faz:** Logo após inserir um lançamento efetivado (ou efetivar um agendamento vencido) na lista cronológica, consulta `Colecao_Lancamentos_Buscar_Posicao_Por_Id` para obter o índice exato onde o registro foi encadeado antes de gravar a operação em `Historico_Operacoes`.
- **Por que é usada:**
  1. **Consistência do Desfazer/Refazer:** Como lançamentos retroativos entram no início ou no meio da lista em vez do final, assumir a última posição (`quantidade - 1`) faria com que as operações de **Desfazer** e **Refazer** removessem ou reinserissem lançamentos na posição errada.
  2. **Separação de Linhas do Tempo:** Mantém a coleção ordenada pela data contábil enquanto as pilhas de histórico preservam a ordem cronológica das ações do usuário.
- **Complexidade Temporal:** $\mathcal{O}(M)$ — percorre a lista até localizar o identificador recém-inserido.
- **Complexidade Espacial:** $\mathcal{O}(1)$ — utiliza apenas uma variável inteira auxiliar na *stack*.

### 2.2. Função `Ler_Data()` (Validação Estrita de Datas)
- **O que faz:** Lê a data como texto (`char buffer[20]`), exige comprimento exato de 10 caracteres no formato `AAAA/MM/DD`, detecta caracteres residuais colados via `sscanf("%d/%d/%d%c", ...)` e valida limites de ano (`1900`–`2100`), mês (`1`–`12`) e dias válidos por mês, incluindo anos bissextos.
- **Por que é usada:**
  1. **Integridade da Ordenação Cronológica:** Impede que strings malformadas (como `2026/11/14abc`, meses inexistentes ou `29/02` em anos não bissextos) entrem na coleção ou na fila de agendamentos e corrompam a comparação lexicográfica de datas.
  2. **Robustez de Entrada:** Rejeita qualquer erro de digitação antes de alocar memória ou alterar o estado do sistema.
- **Complexidade Temporal:** $\mathcal{O}(1)$ — opera sobre um buffer fixo de 20 bytes.
- **Complexidade Espacial:** $\mathcal{O}(1)$ — alocação estática na *stack*.

### 2.3. Função `Ler_Valor_Centavos()` (Validação Caractere a Caractere)
- **O que faz:** Antes de converter o texto digitado para centavos inteiros (`unsigned long long`), valida toda a string no `buffer[64]`, rejeitando sinais negativos, caracteres não numéricos (ex.: `12.3a`), múltiplos separadores decimais (ex.: `12,34,56`), separadores sem dígitos adjacentes (`.50` ou `120.`) e valores com mais de duas casas decimais (`10.999`).
- **Por que é usada:**
  1. **Prevenção de Conversão Parcial:** Evita que funções como `atoll` convertam apenas o prefixo numérico de uma entrada inválida e ignorem letras no meio do número.
  2. **Preservação da Regra de Ouro:** Garante que somente valores monetários exatos e estritamente positivos componham as partidas de débito e crédito.
- **Complexidade Temporal:** $\mathcal{O}(1)$ — percorre no máximo 63 caracteres.
- **Complexidade Espacial:** $\mathcal{O}(1)$ — buffer fixo de 64 bytes na *stack*.

### 2.4. Validação de Prefixo Hierárquico (`Menu_Criar_Conta`)
- **O que faz:** Verifica se o código hierárquico informado inicia exatamente com o código da categoria raiz selecionada seguido de ponto (`strncmp` e `cod_sub[len_raiz] == '.'`) e bloqueia códigos terminados em ponto (ex.: `1.`).
- **Por que é usada:**
  1. **Coerência Estrutural da Árvore:** Impede que o usuário selecione uma categoria principal (ex.: `[1] Ativo`) e cadastre uma subconta pertencente a outra raiz (ex.: `2.1`).
  2. **Prevenção de Códigos Incompletos:** Garante que todo nó filho possua um sufixo válido após o último separador.
- **Complexidade Temporal:** $\mathcal{O}(1)$ — comparações em strings de tamanho máximo fixo (64 bytes).
- **Complexidade Espacial:** $\mathcal{O}(1)$ — não aloca memória adicional.

### 2.5. Consolidação do Saldo Total (`Menu_Exibir_Saldo`)
- **O que faz:** Acumula o retorno recursivo de `Conta_Calcular_Saldo_Centavos` das 5 categorias principais em uma variável inteira `long long saldo_total_centavos` e exibe o `SALDO TOTAL` formatado ao final da hierarquia de contas.
- **Por que é usada:**
  1. **Visão Consolidada:** Permite visualizar imediatamente o saldo agregado de todas as categorias principais do plano de contas em uma única tela.
  2. **Precisão Monetária:** Realiza toda a soma em centavos inteiros antes de formatar a saída em reais, evitando erros acumulados de ponto flutuante.
- **Complexidade Temporal:** $\mathcal{O}(N)$, onde $N$ é o número total de contas nas 5 árvores de categorias.
- **Complexidade Espacial:** $\mathcal{O}(H)$ auxiliar na pilha de chamadas da recursão, onde $H$ é a altura máxima da árvore.

### 2.6. Ordenação Numérica de Contas Irmãs (`Ordenacao_Exibir_Hierarquia` e `Ordenacao_Comparar_Contas`)
- **O que faz:** Exibe o plano de contas com as subcontas de cada nível ordenadas pelo código hierárquico. Como `Conta` é um TAD opaco, a função não reordena a árvore: em cada nó, copia os ponteiros das filhas (obtidos por `Conta_Obter_Filha_Indice`) para um vetor temporário alocado com `malloc`, ordena esse vetor com `qsort`, exibe recursivamente cada filha na ordem obtida e libera o vetor com `free`. O comparador compara os códigos segmento a segmento, convertendo cada segmento para inteiro com `strtol` (base 10). Se os segmentos comparados forem iguais até o fim de um dos códigos, o mais curto vem antes (`1.2` antes de `1.2.1`); se algum segmento não for numérico, recorre a `strcmp` como critério de desempate.
- **Por que é usada:**
  1. **Ordem numérica correta:** Uma comparação textual com `strcmp` colocaria `1.10` antes de `1.2`. Comparar cada segmento como número garante `1.1`, `1.2`, `1.10`.
  2. **Preservação do encapsulamento:** A função usa apenas os acessores públicos de `contas.h`, sem acessar `contas_filhas` diretamente.
  3. **Independência da ordem de cadastro:** A estrutura da árvore e a tabela hash (que guarda ponteiros para as contas) permanecem intactas; apenas a ordem de exibição muda.
- **Complexidade Temporal:** Ordenação em todos os níveis: $\mathcal{O}\left(\sum_i f_i \log f_i\right) \subseteq \mathcal{O}(N \log F)$, onde $f_i$ é a quantidade de filhas do nó $i$, $N$ o total de contas e $F$ o maior número de filhas de uma conta; cada comparação é $\mathcal{O}(1)$, pois os códigos têm tamanho máximo fixo. A exibição recalcula o saldo da subárvore em cada nó ($\mathcal{O}(N \times H)$ no pior caso).
- **Trade-off Assumido:** Como a ordenação foi isolada em `ordenacao.c` e `Conta` é um TAD opaco, a função não reordena o vetor `contas_filhas` no lugar e exige um vetor temporário alocado com `malloc` em cada nó com filhas. Optou-se pelo isolamento para manter as structs opacas e não alterar módulos já testados pelo restante da equipe.
- **Complexidade Espacial:** $\mathcal{O}(H \times F)$ auxiliar na Heap mais $\mathcal{O}(H)$ na pilha de chamadas, onde $H$ é a altura máxima da árvore.

### 2.7. Navegação e Seta de Posição do Extrato (`Menu_Extrato`)
- **O que faz:** Lê o código da conta, valida sua existência (`Tabela_Contas_Buscar`), cria o extrato e, em laço, exibe o lançamento atual com suas partidas, precedido por uma seta piscante (`\033[5m>\033[0m`). Aceita `n` (próximo, mais recente), `p` (anterior, mais antigo) e `0` (voltar), avisa quando o usuário já está no primeiro ou no último lançamento e destrói o extrato ao sair.
- **Por que é usada:**
  1. **Seta sem biblioteca adicional:** A sequência de escape ANSI é a mesma técnica já usada em `Limpar_Tela`, dispensando bibliotecas externas.
  2. **Navegação por comandos de texto:** Mantém portabilidade C11 sem depender de `conio.h` ou `termios`.
  3. **Tratamento de casos de borda:** Conta inexistente, conta sem movimentações e tentativas de avançar ou retroceder além dos extremos são tratadas com aviso, sem encerrar o programa.
- **Complexidade Temporal:** $\mathcal{O}(M \times P)$ para abrir o extrato; depois, $\mathcal{O}(1)$ por comando de navegação e $\mathcal{O}(P)$ por tela redesenhada.
- **Complexidade Espacial:** $\mathcal{O}(1)$ auxiliar na *stack*, além da lista $\mathcal{O}(K)$.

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
| **Lista do Extrato (`Extrato`)** | Montagem do extrato de uma conta | $\mathcal{O}(M \times P)$ | $\mathcal{O}(K)$ |
| | Avançar / Retroceder / Consultar lançamento atual | $\mathcal{O}(1)$ | $\mathcal{O}(1)$ |
| | Destruição do extrato | $\mathcal{O}(K)$ | $\mathcal{O}(1)$ |
| **Ordenação de Contas Irmãs (`Ordenacao_Exibir_Hierarquia`)** | Ordenação das filhas em todos os níveis (`qsort`) | $\mathcal{O}(N \log F)$ | $\mathcal{O}(H \times F)$ |

---

## 4. Histórico de Operações — Desfazer / Refazer (`historico.h` / `historico.c`)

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

### (b) Por que elas atendem aos requisitos melhor que as alternativas consideradas

1. **Aderência natural à política LIFO (*Last-In, First-Out*):** O requisito exige que a última operação realizada seja a primeira a ser desfeita, e a última desfeita seja a primeira a ser refeita. A pilha modela essa regra diretamente pelo acesso exclusivo ao topo.
2. **Vetor dinâmico (`realloc`) vs. Lista Encadeada:** Optou-se por pilhas baseadas em array dinâmico (dobrando a capacidade a partir de 8 posições) em vez de nós encadeados com `malloc` individual, evitando sobrecarga de alocações pequenas.
3. **Armazenamento de deltas/ponteiros vs. Snapshots completos do sistema:** Salvar cópias inteiras da coleção multiplicaria o consumo de memória e tornaria cada registro $\mathcal{O}(N)$. Guardar apenas o `Registro_Operacao` permite reverter e recalcular apenas as partidas envolvidas.
4. **Duas pilhas separadas vs. Lista duplamente encadeada com cursor:** Isola os estados passados dos futuros, tornando a limpeza do histórico de *redo* direta e segura.

### (c) Custo (tempo de execução) das operações principais

Considerando $P$ como o número de partidas dentro de um lançamento, $N$ como o número de lançamentos na coleção e $K$ como a quantidade de operações acumuladas nas pilhas:

* **`Empilhar_Operacao` / `Desempilhar_Operacao`:** $\mathcal{O}(1)$ amortizado para empilhar e $\mathcal{O}(1)$ no pior caso para desempilhar.
* **`Historico_Operacoes_Registrar_*`:** $\mathcal{O}(1)$ amortizado no caso comum ($\mathcal{O}(M)$ para limpar a `pilha_refazer` quando há $M$ operações descartadas).
* **`Recalcular_Saldos_Lancamento`:** $\mathcal{O}(P)$, localizando cada conta na `Tabela_Contas` em $\mathcal{O}(1)$ médio.
* **`Historico_Operacoes_Desfazer_Ultima` e `Historico_Operacoes_Refazer_Ultima`:** $\mathcal{O}(P)$ para pilhas e saldos, e $\mathcal{O}(N)$ no pior caso na `Colecao_Lancamentos` ou `Fila_Agendamentos`.
* **`Historico_Operacoes_Destruir`:** $\mathcal{O}(K)$.

---

## 5. Busca Rápida de Contas — Tabela Hash (`busca.h` / `busca.c`)

### (a) Quais estruturas de dados foram escolhidas e para quê

Para acelerar a busca de contas, usamos uma **Tabela Hash com encadeamento separado**, organizada no TAD opaco `Tabela_Contas` (`busca.h` / `busca.c`). A estrutura guarda um vetor dinâmico de ponteiros (`No_Hash **gavetas`), a capacidade da tabela (iniciada em `101`, um número primo) e a quantidade de contas já indexadas.

Cada nó `No_Hash` armazena apenas um ponteiro `Conta *`, que aponta para a conta já existente na árvore, e o ponteiro `proximo` para lidar com colisões na mesma gaveta. Para espalhar as chaves, a função `tabela_hash` aplica um hash polinomial com multiplicador 31 sobre os caracteres do código hierárquico e tira o módulo pela capacidade.

**Papel das funções principais:**
* `Tabela_Contas_Criar`: aloca a tabela e inicializa o vetor de gavetas zerado com `calloc`.
* `Tabela_Contas_Inserir`: guarda o ponteiro de cada conta recém-criada na árvore (além das 5 raízes no `main.c`), bloqueando códigos duplicados.
* `Tabela_Contas_Buscar`: encontra direto a `Conta *` a partir do código hierárquico.
* `Tabela_Contas_Destruir`: libera só os nós `No_Hash` e o vetor de gavetas, sem mexer nas `Conta`, que continuam sob responsabilidade da árvore.

### (b) Por que ela atende aos requisitos melhor que as alternativas consideradas

1. **Troca da busca linear na árvore:** na Fase 1, qualquer validação de conta ou atualização de saldo precisava percorrer as 5 árvores recursivamente, custando $\mathcal{O}(N)$ por busca. Com a Tabela Hash, a busca cai para $\mathcal{O}(1)$ na média.
2. **Encadeamento separado em vez de endereçamento aberto:** resolve colisões de forma direta sem exigir redimensionamento imediato nem marcadores especiais (*tombstones*).
3. **Capacidade prima (`101`) com hash polinomial:** ajuda a quebrar padrões de colisão em códigos parecidos, como `1.1`, `1.2`, `1.10` e `2.1`.

### (c) Custo (tempo de execução) das operações principais

Chamando de $N$ o total de contas cadastradas e de $C$ a capacidade da tabela:

* **`Tabela_Contas_Criar`:** $\mathcal{O}(C)$ de tempo e espaço.
* **`Tabela_Contas_Inserir`:** $\mathcal{O}(1)$ no caso médio ($\mathcal{O}(N)$ no pior caso) e $\mathcal{O}(1)$ de espaço por nó inserido.
* **`Tabela_Contas_Buscar`:** $\mathcal{O}(1)$ no caso médio ($\mathcal{O}(N)$ no pior caso) e $\mathcal{O}(1)$ de espaço.
* **`Tabela_Contas_Destruir`:** $\mathcal{O}(C + N)$ de tempo e $\mathcal{O}(1)$ de espaço auxiliar.

---

## 6. Lançamentos Agendados — Fila Ordenada por Data (`agendamentos.h` / `agendamentos.c`)

### (a) Quais estruturas de dados foram escolhidas e para quê

Para os agendamentos, adotamos uma **Fila de Prioridade implementada com Lista Simplesmente Encadeada ordenada por data**, no TAD opaco `Fila_Agendamentos` (`agendamentos.h` / `agendamentos.c`).

Cada nó `No_Agendamento` guarda um ponteiro `Lancamento *` e o ponteiro `proximo`. Já a `Fila_Agendamentos` mantém o ponteiro `inicio` (sempre apontando para o agendamento com a data mais próxima) e o contador `quantidade`. Como as datas seguem o formato `AAAA/MM/DD HH:MM:SS`, dá para manter a ordem cronológica direto com `strcmp`.

### (b) Por que ela atende aos requisitos melhor que as alternativas consideradas

1. **Efetivação direta ao avançar a data:** quando `data_atual` avança, basta checar `Fila_Agendamentos_Inicio` e ir desenfileirando enquanto a data for menor ou igual à nova data atual.
2. **Lista encadeada ordenada em vez de vetor dinâmico:** tirar do início custa $\mathcal{O}(1)$ e a inserção ordenada só troca ponteiros, sem realocações nem cópias.
3. **Separação da coleção principal:** impede que lançamentos futuros mexam no saldo das contas ou poluam o extrato antes do vencimento.

### (c) Custo (tempo de execução) das operações principais

Chamando de $A$ o número de lançamentos agendados pendentes na fila:

* **`Fila_Agendamentos_Criar`, `Inicio`, `Obter_Quantidade` e `Desenfileirar`:** $\mathcal{O}(1)$ de tempo e espaço.
* **`Fila_Agendamentos_Enfileirar`:** $\mathcal{O}(1)$ no melhor caso e $\mathcal{O}(A)$ no pior caso; $\mathcal{O}(1)$ de espaço por nó.
* **`Fila_Agendamentos_Obter_Indice`, `Buscar_Posicao_Por_Id`, `Remover_Da_Posicao`, `Remover_Lancamento` e `Destruir`:** $\mathcal{O}(A)$ de tempo e $\mathcal{O}(1)$ de espaço auxiliar.
* **Memória total da fila:** $\mathcal{O}(A)$ na Heap.

---

# Fase 3 — Persistência, Importação CSV e Atributos com Bits

## 1. Persistência em Arquivo Binário (`arquivo.h` / `arquivo.c` e `main.c`)

### (a) Formato do arquivo binário e estruturas utilizadas

Para salvar e carregar o estado completo do sistema (`minus.dat`), criamos o módulo `arquivo.h` / `arquivo.c`. Ele grava e lê os dados campo a campo em modo binário (`"wb"` e `"rb"`) usando os tipos inteiros de tamanho fixo da `<stdint.h>` (`uint8_t`, `int32_t`, `uint32_t` e `uint64_t`).

Já as strings de tamanho variável seguem o esquema de tamanho prefixado (*length-prefixed*) nas funções auxiliares `escrever_string` e `ler_string`. Primeiro gravamos um `uint32_t` com a quantidade de caracteres e depois gravamos só esses bytes, sem o `'\0'`, que é colocado de volta na hora da leitura.

**Layout sequencial do arquivo `minus.dat`:**

1. **Cabeçalho:**
   * `magic` (`3` bytes): assinatura fixa `"MNS"` para identificar arquivos válidos do MINUS.
   * `versao` (`uint32_t`, 4 bytes): versão do formato (`1`).
   * `data_atual` (string com tamanho prefixado): data simulada do sistema.
   * `total_subcontas` (`uint32_t`, 4 bytes): quantidade de subcontas criadas além das 5 categorias raiz.
   * `total_lancamentos` (`uint32_t`, 4 bytes): quantidade de lançamentos efetivados.
   * `total_agendamentos` (`uint32_t`, 4 bytes): quantidade de lançamentos agendados pendentes.
2. **Bloco de Subcontas (em pré-ordem, `total_subcontas` registros):**
   * `codigo` (string), `nome` (string) e `tipo` (`uint8_t`: `SEM_VALOR` ou `COM_VALOR`).
3. **Bloco de Lançamentos Efetivados (`total_lancamentos` registros) e Bloco de Agendamentos (`total_agendamentos` registros):**
   * `id` (`int32_t`), `data_hora` (string), `descricao` (string), `flags` (`uint32_t`, campo de bits dos 5 atributos) e `qtd_partidas` (`uint32_t`).
   * Para cada partida: `codigo_conta` (string), `tipo` (`uint8_t`: `DEBITO` ou `CREDITO`) e `valor_centavos` (`uint64_t`).

**Detecção de arquivo corrompido ou truncado:**

* Conferência do número mágico (`"MNS"`) com `memcmp` e da versão (`1`).
* Checagem do valor de retorno de todos os `fread`, o que pega truncamento em qualquer ponto do arquivo.
* Validação dos dados lidos: limite máximo de tamanho para cada string (`tam >= tamanho_destino`), tipos válidos de conta e de partida, `qtd_partidas` entre `2` e `1000`, valores maiores que zero, máscara sem bits desconhecidos (`(flags & ~MASCARA_ATRIBUTOS_VALIDOS) != 0u`), busca na `Tabela_Contas` para confirmar que a conta existe e aceita valores, detecção de IDs duplicados e validação da Regra de Ouro (`Lancamento_Validar_Regra_Ouro`).
* Conferência de sobra no final do arquivo: se ainda existir qualquer byte depois do último agendamento, o arquivo é rejeitado.
* No `main.c`, se `Arquivo_Carregar` retornar `ARQUIVO_ERRO`, o programa mostra uma mensagem de erro, destrói qualquer dado que tenha sido carregado pela metade e reinicia as estruturas limpas, sem travar e sem deixar vazamento de memória.

### (b) Por que essas escolhas atendem melhor aos requisitos que as alternativas consideradas

1. **Serialização campo a campo com `<stdint.h>` vs. gravar `struct` inteira (`fwrite(&conta, sizeof(Conta), 1, f)`):** as structs do sistema guardam ponteiros (`char *`, `Partida **`) que viram endereços de RAM inválidos quando o programa abre de novo, e também têm *padding* de alinhamento na memória. Gravando campo a campo com `<stdint.h>`, não vai *padding* para o disco e o tamanho não muda entre sistemas operacionais diferentes.
2. **Contas salvas em pré-ordem vs. ordem arbitrária:** toda conta pai (como `1.1`) sempre é salva e lida antes das filhas (como `1.1.2`). Na hora de carregar, basta buscar o último `'.'` com `strrchr` e achar o pai em $\mathcal{O}(1)$ na `Tabela_Contas`, sem precisar ler o arquivo duas vezes.
3. **Recálculo dos saldos ao carregar os lançamentos vs. salvar saldos brutos:** recalculamos os saldos chamando `Conta_Atualizar_Saldo` conforme cada lançamento efetivado é carregado, garantindo consistência total com o histórico.
4. **Encapsulamento mantido:** `arquivo.c` só acessa `Conta`, `Lancamento`, `Colecao_Lancamentos`, `Fila_Agendamentos` e `Tabela_Contas` pelas funções públicas dos `.h`.

### (c) Custo (tempo de execução e espaço) das operações principais

Considerando $N$ o número de subcontas, $H$ a altura máxima da árvore, $M$ o total de lançamentos efetivados, $A$ o total de agendamentos pendentes, $P$ a quantidade média de partidas por lançamento e $L$ o comprimento de uma string:

| Operação (`arquivo.c`) | Tempo (caso médio) | Espaço auxiliar |
| :--- | :---: | :---: |
| `escrever_string` / `ler_string` | $\mathcal{O}(L)$ | $\mathcal{O}(1)$ |
| `contar_subcontas` / `salvar_subcontas` | $\mathcal{O}(N)$ | $\mathcal{O}(H)$ |
| `carregar_subcontas` | $\mathcal{O}(N)$ | $\mathcal{O}(1)$ |
| `salvar_lancamento` / `carregar_lancamento` | $\mathcal{O}(P)$ | $\mathcal{O}(1)$ |
| `Arquivo_Salvar` | $\mathcal{O}(N + M \times P + A^2 + A \times P)$ | $\mathcal{O}(H)$ |
| `Arquivo_Carregar` | $\mathcal{O}(N + M \times P + A^2 + A \times P)$ | $\mathcal{O}(M + A)$ *(Conjunto de IDs, Fase 4)* |

---

## 2. Importação de Extrato CSV (`importacaoCSV.h` / `importacaoCSV.c`)

### (a) Desacoplamento via TAD (`Importador_CSV` e `Registro_CSV`)
Toda a leitura, análise léxica e validação do arquivo CSV foi encapsulada no módulo `importacaoCSV.h` / `importacaoCSV.c`, sem chamadas a `printf` ou `scanf` dentro do TAD:
- **`Importador_CSV`**: Armazena dinamicamente dois vetores separados após a leitura do arquivo — um vetor de `Registro_CSV *` válidos e um vetor de strings contendo as mensagens de erro das linhas descartadas.
- **`Registro_CSV`**: Estrutura opaca que guarda o número da linha original (`numero_linha`), a data normalizada (`AAAA/MM/DD 00:00:00`), a descrição, o valor absoluto em centavos (`unsigned long long`) e o indicador de direção (`eh_saida`).
- **Camada de Interface (`interface.c`)**: Consome os getters do TAD para exibir os avisos de linhas malformadas, perguntar ao usuário a estratégia de contrapartida (única ou linha a linha) e efetivar os lançamentos válidos.

### (b) Formato Aceito, Mapeamento Contábil e Resiliência
- **Layout esperado:** `data;descricao;valor` (delimitado por dois `;`). Cabeçalho opcional iniciando com `data;` é ignorado.
- **Datas:** Aceita `AAAA/MM/DD` ou `AAAA-MM-DD`, validando ano (`1900`–`2100`), mês (`1`–`12`) e dias do mês (incluindo bissextos).
- **Valores monetários:** Aceita `.` ou `,` com até 2 casas decimais e limite de 12 dígitos na parte inteira, convertendo para centavos inteiros (`unsigned long long`). Valores zerados são rejeitados.
- **Partidas dobradas:** Entradas (valor positivo) geram **Débito** na conta bancária e **Crédito** na contrapartida; saídas (valor negativo) fazem o inverso. Datas posteriores a `data_atual` vão automaticamente para `Fila_Agendamentos` com `ATTR_AGENDADO`, e todos recebem `ATTR_IMPORTADO`.
- **Resiliência:** Linhas malformadas são registradas com o número exato da linha no vetor de erros, reportadas ao usuário e puladas sem interromper o restante da importação.

---

## 3. Atributos de Lançamento com Bits (`lancamentos.h` / `lancamentos.c`, `arquivo.c` e `interface.c`)

### (a) Estrutura de dados e operações utilizadas

Cada `Lancamento` guarda todos os seus atributos em **um único campo `unsigned int atributos`**, com máscaras definidas com `<<`:

| Atributo | Máscara | Valor |
| :--- | :--- | :---: |
| Conciliado | `ATTR_CONCILIADO (1u << 0)` | `0x01` |
| Estornado | `ATTR_ESTORNADO (1u << 1)` | `0x02` |
| Agendado | `ATTR_AGENDADO (1u << 2)` | `0x04` |
| Importado | `ATTR_IMPORTADO (1u << 3)` | `0x08` |
| Marcado para revisão | `ATTR_REVISAO (1u << 4)` | `0x10` |

O campo é privado ao TAD `Lancamento` e manipulado exclusivamente por operadores bit-a-bit (`|`, `&`, `~`, `^`) via `Lancamento_Adicionar_Atributo`, `Remover_Atributo`, `Alternar_Atributo`, `Possui_Atributo`, `Definir_Atributos`, `Obter_Atributos` e `Formatar_Atributos`.

Na interface, `Menu_Marcar_Atributos` alterna atributos de qualquer lançamento efetivado ou agendado, e `Menu_Filtrar_Por_Atributos` suporta **3 estados por atributo** (`[+]` deve ter, `[-]` não deve ter, `[ ]` ignorar) com duas máscaras (`mascara_sim` e `mascara_nao`), permitindo filtros combinados como *"importados e não conciliados"*. Na persistência binária, o campo é gravado como `uint32_t` mascarado por `MASCARA_ATRIBUTOS_VALIDOS` e rejeitado se houver bits desconhecidos na carga.

### (b) Justificativa e Custo

1. **Um campo de bits vs. cinco campos `int`:** reduz de ~20 bytes para 4 bytes por lançamento e transforma combinações de atributos em uma única operação `&`.
2. **Macros com `1u << n`:** evita erros de digitação em potências de 2 e evita comportamento indefinido em deslocamentos/negações com `unsigned`.
3. **Complexidade:** todas as operações de bit são $\mathcal{O}(1)$ de tempo e espaço; `Lancamento_Formatar_Atributos` é $\mathcal{O}(K) = \mathcal{O}(1)$ ($K = 5$); `Menu_Marcar_Atributos` e `Menu_Filtrar_Por_Atributos` são $\mathcal{O}(M + A^2)$ em tempo e $\mathcal{O}(1)$ em espaço auxiliar.

---

# Fase 4 — Relatórios, Otimizações e Robustez

## 1. Relatório Livre: Painel de Metas e Investimentos (`relatorio_investimentos.h` / `relatorio_investimentos.c` e `interface.c`)

### (a) Quais estruturas de dados foram escolhidas e para quê

O relatório de metas e investimentos foi construído como o **TAD opaco `Relatorio_Investimentos`** (nos arquivos `relatorio_investimentos.h` e `relatorio_investimentos.c`), mantendo toda a regra de negócio e agregação contábil separada da camada de exibição em `interface.c`, que consome os resultados apenas por getters.

Internamente, a `struct Relatorio_Investimentos` organiza os dados em **três vetores dinâmicos** alocados na Heap:
* **`Item_Ativo *ativos`:** vetor com todas as subcontas folha (`COM_VALOR`) da árvore de Ativos (`1.*`), armazenando o ponteiro `const Conta *`, o saldo em centavos e o percentual sobre o total de ativos positivos. Ele passa por uma ordenação decrescente de saldo via `qsort` (`comparar_ativos_desc`), mostrando logo de cara onde o patrimônio está concentrado.
* **`Item_Carteira *carteira`:** usado quando filtramos uma conta ou carteira específica (ex.: `1.4 Investimentos` ou `1.3 Reserva`), armazenando cada folha daquela subárvore com `saldo_inicial_centavos`, `aportado_centavos`, `valor_atual_centavos`, `rendimento_centavos` e `rentabilidade_pct`.
* **`Resumo_Mensal *meses`:** vetor dinâmico com expansão geométrica ($\times 2$ via `realloc`) e indexado pelo rótulo `"AAAA/MM"`, consolidando por mês `receita_centavos` (`3.*`), `despesa_centavos` (`4.*`) e `aportado_centavos` na subárvore filtrada.

Para distinguir o que entrou como **saldo inicial**, **novo aporte** ou **rendimento/perda** em uma conta de investimento sem alterar o modelo de partidas dobradas, usamos a função auxiliar `classificar_fluxo_lancamento`, que devolve uma `struct Fluxo_Classificado` (`saldo_inicial`, `aportado`, `rendimento`) olhando para as contrapartidas no lado oposto do lançamento:
* Contrapartida em **Patrimônio Líquido (`5.*`)**: vai para `saldo_inicial_centavos`.
* Contrapartida em outros **Ativos ou Passivos (`1.*`, `2.*`)**: entra em `aportado_centavos` (cobrindo transferências, aportes e resgates).
* Contrapartida em **Receitas ou Despesas (`3.*`, `4.*`)**: vai para `rendimento_centavos` (juros, dividendos e perdas).

### (b) Por que essas escolhas atendem melhor aos requisitos que as alternativas consideradas

1. **TAD opaco sem `printf` vs. cálculo e impressão acoplados:** separar a geração do relatório (`Relatorio_Investimentos_Gerar`) da formatação visual em `interface.c` (funções `exibir_distribuicao_ativos`, `exibir_carteira_investimentos`, `exibir_resumo_geral_mensal` e `exibir_aportes_mensais`) mantém o mesmo padrão arquitetural do `Balancete` e dos demais TADs das Fases 2 e 3. Isso facilita testes automatizados e permite recalcular metas percentuais na interface (`Relatorio_Investimentos_Calcular_Meta_Mes`) sem precisar recarregar os dados.
2. **Passagem única sobre os lançamentos (`processar_lancamentos`) + busca reversa de mês:** em vez de percorrer a `Colecao_Lancamentos` uma vez para a carteira e outra para o resumo mensal, `processar_lancamentos` faz uma única varredura sequencial, aproveitando o cache de cursor em $\mathcal{O}(1)$ da coleção. Como os lançamentos já ficam ordenados cronologicamente, `buscar_ou_criar_mes` percorre o vetor `meses` de trás para frente (`i = qtd_meses - 1; i >= 0; i--`), encontrando o mês atual logo na primeira comparação (custo $\mathcal{O}(1)$ na prática) sem precisar de uma tabela hash extra só para poucos meses.
3. **Classificação pela contrapartida do lado oposto vs. soma bruta de débitos e créditos:** somar apenas débitos na conta de investimento misturaria aportes com rendimentos e saldos de abertura. Analisar apenas as partidas do lado oposto também evita que uma despesa acessória no mesmo lado (como uma taxa de corretagem em `4.*` lançada junto com o débito do aporte) seja confundida com rendimento, conservando na ponta do lápis que `saldo_inicial + aportado + rendimento == valor_atual` em centavos.
4. **Barras de progresso em ASCII puro (`[#]` / `[-]`) com cores ANSI vs. caracteres Unicode:** caracteres Unicode de bloco costumam quebrar em consoles Windows com codepage CP850, enquanto barras ASCII puras com cores ANSI garantem renderização igual tanto no Linux quanto no Windows usando apenas `printf` da biblioteca padrão C11.

### (c) Custo (tempo de execução e espaço) das operações principais

Considerando $V_a$ o total de nós na subárvore de Ativos, $N_a$ o número de subcontas folha de Ativos, $H$ a altura da árvore de contas, $V_k$ o total de nós e $K$ a quantidade de folhas dentro da conta filtrada (`conta_filtro`, com $K \le N_a$), $M$ o total de lançamentos efetivados, $P$ a quantidade média de partidas por lançamento e $T$ o número de meses distintos no histórico:

* **`preencher_distribuicao_ativos`:** $\mathcal{O}(V_a + N_a \log N_a)$ de tempo (coleta DFS das folhas e cálculo dos saldos em $\mathcal{O}(V_a)$ + `qsort` em $\mathcal{O}(N_a \log N_a)$) e $\mathcal{O}(N_a + H)$ de espaço auxiliar (vetor de itens + pilha da recursão).
* **`inicializar_carteira`:** $\mathcal{O}(V_k)$ de tempo e $\mathcal{O}(K + H)$ de espaço auxiliar.
* **`buscar_ou_criar_mes`:** $\mathcal{O}(1)$ no caso comum (busca reversa sobre histórico cronológico) e $\mathcal{O}(T)$ no pior caso; inserção em $\mathcal{O}(1)$ amortizado.
* **`processar_lancamentos`:** $\mathcal{O}(M \times (K + 1) \times P)$ de tempo no caso comum (na visão geral, quando $K = 0$, reduz para $\mathcal{O}(M \times P)$; se os lançamentos vierem fora de ordem, soma-se $\mathcal{O}(M \times T)$) e $\mathcal{O}(T)$ de espaço para o vetor de meses.
* **`Relatorio_Investimentos_Obter_*` e `Calcular_Meta_Mes`:** $\mathcal{O}(1)$ de tempo e espaço.
* **`Relatorio_Investimentos_Destruir`:** $\mathcal{O}(1)$ de tempo (três `free` de vetores contíguos + struct descritora).

| Operação (`relatorio_investimentos.c`) | Tempo | Espaço auxiliar |
| :--- | :---: | :---: |
| `preencher_distribuicao_ativos` | $\mathcal{O}(V_a + N_a \log N_a)$ | $\mathcal{O}(N_a + H)$ |
| `inicializar_carteira` | $\mathcal{O}(V_k)$ | $\mathcal{O}(K + H)$ |
| `buscar_ou_criar_mes` | $\mathcal{O}(1)$ *(cronológico)* / $\mathcal{O}(T)$ *(pior caso)* | $\mathcal{O}(1)$ amortizado |
| `processar_lancamentos` | $\mathcal{O}(M \times (K + 1) \times P)$ | $\mathcal{O}(T)$ |
| `Relatorio_Investimentos_Gerar` | $\mathcal{O}(V_a + N_a \log N_a + M \times (K + 1) \times P)$ | $\mathcal{O}(N_a + K + T + H)$ |
| Getters e `Calcular_Meta_Mes` | $\mathcal{O}(1)$ | $\mathcal{O}(1)$ |
| `Relatorio_Investimentos_Destruir` | $\mathcal{O}(1)$ | $\mathcal{O}(1)$ |

---

## 2. Relatório Obrigatório: Balancete de Verificação (`balancete.h` / `balancete.c` e `interface.c`)

### (a) Quais estruturas de dados foram escolhidas e para quê

* **TAD opaco `Balancete`** (struct definida só em `balancete.c`, sem `printf`): guarda o resultado já calculado; `interface.c` apenas formata a saída pelos getters.
* **Vetor dinâmico plano de `Linha_Balancete`** (`conta`, `nivel`, `pai`, `debitos`, `creditos`), com crescimento por duplicação (`realloc`, capacidade inicial 16). Ele é preenchido por uma DFS recursiva em pré-ordem sobre a árvore de contas; as filhas de cada nó são copiadas para um vetor temporário e ordenadas com `qsort` (`Ordenacao_Comparar_Contas`), então a ordem numérica (`1.2` antes de `1.10`) é a mesma do plano de contas. O campo `pai` guarda o **índice** da linha pai no vetor.
* **Vetor auxiliar de índice (`Entrada_Indice` = código + posição)**, ordenado por código com `qsort` e consultado com `bsearch`. É temporário: é criado e liberado dentro de `Balancete_Gerar`.
* **Acumuladores em `unsigned long long` (centavos)**: débitos, créditos, e os totais de saldos devedores e credores.

### (b) Por que atendem melhor que as alternativas consideradas

1. **Calcular o período do zero vs. reutilizar `Conta_Calcular_Saldo_Centavos`:** o saldo guardado na `Conta` é acumulado desde sempre e só tem um número por conta, sem separar débito de crédito. O balancete precisa de débitos e créditos *dentro de um intervalo de datas*, então é preciso reprocessar as partidas dos lançamentos do período.
2. **`bsearch` no índice ordenado vs. busca linear por partida:** para cada partida precisamos achar a linha da conta. A busca linear custaria O(V) por partida (O(M·P·V) no total); com o índice ordenado cai para O(log V). A `Tabela_Contas` (hash) não foi usada porque `Balancete_Gerar` não a recebe e o índice já é necessário para a ordenação hierárquica.
3. **Vetor plano com índice do pai vs. agregar recursivamente por nó:** como a pré-ordem garante que todo descendente tem índice maior que o do ancestral, basta um único laço de trás para frente somando cada linha no pai. Isso agrega toda a hierarquia em O(V), sem recursão adicional e sem recalcular subárvores (que custaria O(V·H)).
4. **Totais somados só nas contas folha (`COM_VALOR`):** contas agrupadoras já exibem a soma das filhas; somá-las nos totais contaria o mesmo valor duas vezes.
5. **Duas provas de fechamento em `Balancete_Fecha`:** (i) Σ débitos = Σ créditos e (ii) Σ saldos devedores = Σ saldos credores, além de exigir **zero partidas ignoradas** (partida em conta inexistente ou agrupadora). Assim, um lançamento corrompido ou uma conta removida faz o balancete acusar erro em vez de "fechar" por acaso.
6. **Inteiros em centavos (`unsigned long long`) vs. `double`:** a soma de milhares de partidas é exata, sem diferença de R$ 0,01. Como `Ler_Valor_Centavos` limita cada valor a 12 dígitos de reais, não há risco de overflow nas somas.
7. **TAD sem I/O:** separa a regra contábil da formatação, no mesmo padrão dos demais TADs (`Extrato`, `Relatorio_Investimentos`).
8. **Período por comparação de strings:** as datas `AAAA/MM/DD` são comparadas com `strncmp` nos 10 primeiros caracteres, o que é cronológico por construção. "Todo o período" usa as sentinelas `0000/00/00` e `9999/99/99`. Considera apenas lançamentos efetivados (agendamentos ainda não afetam os saldos).

### (c) Custo (tempo de execução e espaço) das operações principais

Sendo V = nº de contas, F = maior nº de filhas de uma conta, H = altura da árvore, M = lançamentos efetivados e P = partidas por lançamento:

| Operação | Tempo | Espaço auxiliar |
| :--- | :---: | :---: |
| Montagem das linhas (`adicionar_conta`, DFS + `qsort` das filhas) | O(V log F) | O(V) + O(H·F) temporário |
| Construção e ordenação do índice | O(V log V) | O(V) temporário |
| Acumulação das partidas do período (`bsearch`) | O(M·P·log V) | O(1) |
| Agregação hierárquica (laço reverso) | O(V) | O(1) |
| Totais e `Balancete_Fecha` | O(V) / O(1) | O(1) |
| **`Balancete_Gerar` (total)** | **O(V log V + M·P·log V)** | **O(V + H·F)** |
| Getters (`Obter_*`) | O(1) | O(1) |
| `Balancete_Destruir` | O(1) | O(1) |

Observação: cada comparação de código custa O(L), com L ≤ 63 (tamanho máximo do código), tratado como constante. O acesso sequencial à coleção custa O(1) por lançamento graças ao cache de cursor.

### Evidência (base `dados_demo.dat`)
Todo o período: débitos = créditos = R$ 57.735,60 e saldos devedores = credores = R$ 31.245,55 → "O balancete FECHA". Outubro/2026: R$ 12.386,70 e R$ 6.367,35, também fechando.

## 3. Otimizações de Desempenho e Robustez na Fase 4 (`arquivo.c`, `interface.c` e `contas.c`)

### 3.1. Validação de IDs Duplicados com Conjunto Hash (`Conjunto_Ids` em `arquivo.c`)
- **Estrutura escolhida:** conjunto hash interno (`struct Conjunto_Ids`) de inteiros positivos com **endereçamento aberto e sondagem linear**, usando `0` como sentinela de posição vazia (já que todo ID válido de lançamento é estritamente maior que `0`), capacidade inicial `16` e expansão por duplicação (`capacidade * 2`) sempre que o fator de carga chega em $0{,}5$ (`quantidade * 2 >= capacidade`).
- **Por que substituiu a versão da Fase 3:** na Fase 3, `Arquivo_Carregar` chamava `id_duplicado`, que percorria todos os lançamentos efetivados ($M$) e agendados ($A$) já carregados para cada novo registro lido do disco, gerando custo quadrático $\mathcal{O}((M + A)^2)$ mesmo em arquivos válidos. Com `Conjunto_Ids`, cada verificação e inserção de ID custa $\mathcal{O}(1)$ amortizado, reduzindo a verificação total na carga para $\mathcal{O}(M + A)$ de tempo médio e $\mathcal{O}(M + A)$ de espaço temporário (liberado imediatamente no final de `Arquivo_Carregar`).

### 3.2. Otimização de Geração de IDs na Importação CSV (`Menu_Importar_Extrato` em `interface.c`)
- **Mudança:** na Fase 3, `Obter_Proximo_Id` era chamado dentro do laço para cada uma das $V$ linhas válidas do CSV, varrendo toda a coleção e a fila a cada linha em $\mathcal{O}(V \times (M + A))$. Na Fase 4, `proximo_id` passou a ser calculado **uma única vez** antes do laço e incrementado em `1` (`proximo_id++`) a cada lançamento importado, reduzindo o custo para $\mathcal{O}(M + A + V)$.

### 3.3. Robustez de Entrada, Memória e Limpeza
- **Prevenção de *overflow* em `Ler_Valor_Centavos` (`interface.c`):** após ignorar zeros à esquerda, a parte inteira fica limitada a no máximo **12 dígitos** (até R$ 999.999.999.999,99), alinhada a `importacaoCSV.c`. Isso bloqueia qualquer *signed integer overflow* em `atoll` e `reais * 100`, mantendo margem segura para acumular milhares de lançamentos em `long long` centavos.
- **Proteção contra `EOF` e *double-free* (`interface.c`):** todos os laços de leitura em `Menu_Principal` e nos submenus agora verificam `EOF` e `feof(stdin)` (encerrando sem loop infinito em entradas redirecionadas e testes com Valgrind), todas as chamadas `scanf` checam retorno (zero warnings `-Wunused-result` no GCC Linux) e os caminhos de erro em `Menu_Importar_Extrato` e `Menu_Criar_Conta` evitam *double-free* e *dangling pointers*.
- **Remoção de código morto (`contas.c` / `contas.h`):** removidas `Conta_Buscar_Subconta` e `Conta_Exibir_Hierarquia`, que já haviam sido totalmente substituídas por `Tabela_Contas_Buscar` e `Ordenacao_Exibir_Hierarquia`, tornando `contas.c` um TAD puro sem chamadas a `printf`.

### 3.4. Massa de Dados de Demonstração (`Minus/dados_demo.dat` e `Minus/extrato_demo.csv`)
- **`dados_demo.dat`:** base realista de **4 meses** (setembro a dezembro de 2026) gerada via `Arquivo_Salvar`, com **32 subcontas** em até 3 níveis hierárquicos (incluindo `4.1` a `4.10` para exercitar a ordenação numérica e `1.4 Investimentos` com renda fixa e variável), **74 lançamentos efetivados** (abertura com 7 partidas, salários com desconto de INSS, pagamento misto, estorno, aportes/rendimentos e todos os 5 atributos de bits) e **4 agendamentos futuros**.
- **`extrato_demo.csv`:** arquivo texto de teste com 7 movimentações válidas (datas com `/` e `-`, decimais com `,` e `.`, entradas, saídas e 1 lançamento futuro) e 3 linhas malformadas para demonstrar o relatório de erros.

## 4. Relatório Livre: Despesas por Categoria (`relatorio_despesas.h` / `relatorio_despesas.c` e `interface.c`)

Disponível no menu principal em **`[18] Despesas por categoria`**. Mostra, em um período escolhido (todo o período ou duas datas), quanto foi gasto em cada categoria de despesa, com percentual do total e um gráfico de barras em ASCII. A categoria de maior gasto é marcada com `<- maior gasto` ao lado.

### (a) Quais estruturas de dados foram escolhidas e para quê

* **Categoria:** cada filha direta da conta raiz `4 - Despesa` (por exemplo `4.1 Moradia`, `4.2 Alimentacao`). O total de uma categoria soma **toda a sua subárvore**, então uma partida em `4.1.2` entra em `4.1`. A pertinência é testada por `codigo_pertence_subarvore`, que compara o prefixo e exige que o próximo caractere seja `'\0'` ou `'.'` (assim `4.1` não captura `4.10`).
* **Vetor de `Item_Categoria`** (`categoria` + `total_centavos`), alocado uma vez com `malloc` com uma posição por categoria e ordenado por total decrescente com `qsort` (empate resolvido pelo código da conta).
* **Cálculo do total:** percorre os lançamentos efetivados cuja data (`AAAA/MM/DD`) está no período, com a mesma regra de comparação do balancete (`strncmp` com 10 caracteres). Para cada partida na subárvore de Despesa, soma `+valor` se for débito e `-valor` se for crédito, que é a natureza devedora da conta de despesa. Assim, estornos e devoluções abatem o gasto.
* **Exibição:** a tabela mostra código, nome, total em R$, percentual e a barra de 30 posições (`=` cheio, `.` vazio, proporcional ao percentual). Categorias com total zero ou negativo no período não aparecem, e o rodapé mostra o total de despesas.
* **Separação de responsabilidades:** `relatorio_despesas.c` só calcula e imprime. Quem lê a opção, pede as datas e valida o período é `Menu_Despesas_Por_Categoria`, em `interface.c`.

### (b) Por que essas escolhas atendem melhor aos requisitos que as alternativas consideradas

1. **Agrupar por filha direta de Despesa vs. listar cada conta folha:** o plano de contas tem até 3 níveis, e 32 subcontas em um gráfico ficariam ilegíveis. Agrupar pelo primeiro nível dá poucas barras que contam a história ("onde o dinheiro vai"), e quem quiser o detalhe tem o balancete e o extrato.
2. **Calcular a partir dos lançamentos vs. ler o saldo das contas:** o saldo guardado na conta é o acumulado desde sempre, e o relatório precisa de um **período**. Somar as partidas dentro das datas é o mesmo critério do balancete, então os valores são comparáveis.
3. **Centavos inteiros (`long long`) nas somas vs. `double`:** a soma é exata. O `double` só é usado na hora de exibir o valor e de calcular o percentual da barra.
4. **Débito menos crédito vs. somar só débitos:** um estorno ou reembolso lançado como crédito na conta de despesa deve reduzir o gasto, senão o relatório mostraria mais despesa do que realmente houve.
5. **Barra proporcional ao total vs. ao maior valor:** com a barra baseada no percentual do total, a leitura é direta ("Moradia é 43,7% do que gastei").
6. **Barra em ASCII puro, sem cores ANSI:** funciona em qualquer terminal e atende a recomendação de gráfico de barras em ASCII.
7. **Ordenar do maior para o menor e marcar o maior gasto:** em um relatório de despesas, o que importa é onde está o peso, então o "maior vilão" aparece na primeira linha e destacado.
8. **Considerar só lançamentos efetivados:** lançamentos agendados ainda não aconteceram, e o balancete adota o mesmo critério. O relatório avisa isso no cabeçalho.

### (c) Custo (tempo de execução e espaço) das operações principais

Considerando $M$ o total de lançamentos efetivados, $P$ a quantidade média de partidas por lançamento, $C$ o número de categorias (filhas diretas de Despesa) e $B = 30$ a largura da barra:

* **Percurso dos lançamentos:** $\mathcal{O}(M)$ acessos à coleção, cada um em $\mathcal{O}(1)$ pelo cache de cursor, já que o acesso é sequencial.
* **Classificação de cada partida:** até $C$ testes de prefixo por partida, cada um proporcional ao tamanho do código da conta (limitado e pequeno). Total de $\mathcal{O}(M \times P \times C)$.
* **Ordenação das categorias (`qsort`):** $\mathcal{O}(C \log C)$.
* **Exibição:** $\mathcal{O}(C \times B)$, ou seja, $\mathcal{O}(C)$.
* **Total:** $\mathcal{O}(M \times P \times C + C \log C)$ de tempo e $\mathcal{O}(C)$ de espaço. Como $C$ é pequeno (10 nos dados de demonstração), na prática o custo é linear em $M \times P$.

| Operação | Tempo | Espaço auxiliar |
| :--- | :---: | :---: |
| `codigo_pertence_subarvore` | $\mathcal{O}(1)$ (código curto) | $\mathcal{O}(1)$ |
| Acumular totais por categoria | $\mathcal{O}(M \times P \times C)$ | $\mathcal{O}(C)$ |
| Ordenar categorias (`qsort`) | $\mathcal{O}(C \log C)$ | $\mathcal{O}(1)$ |
| `imprimir_barra` | $\mathcal{O}(B)$ | $\mathcal{O}(1)$ |
| `Relatorio_Exibir_Despesas_Por_Categoria` | $\mathcal{O}(M \times P \times C + C \log C)$ | $\mathcal{O}(C)$ |

### Evidência (base `dados_demo.dat`)
Todo o período, `[18] Despesas por categoria`: total de despesas de R$ 14.815,00, igual ao saldo devedor de `4 - Despesa` no balancete. As três maiores categorias são Moradia (R$ 6.480,25, 43,7%, marcada como maior gasto), Alimentação (R$ 2.923,65, 19,7%) e Impostos e INSS (R$ 1.920,00, 13,0%). A menor é Assinaturas (R$ 224,40, 1,5%).


## 5. Relatório obrigatório: Extrato de Conta por Período com Saldo Acumulado (`extrato.h`, `extrato.c` e `interface.c`)

### (a) Estruturas de dados escolhidas e finalidade

* **Vetor dinâmico contíguo de itens do período (`Item_Periodo *itens_periodo` dentro de `struct Extrato`):** array alocado dinamicamente e redimensionado por duplicação de capacidade (`realloc`), onde cada entrada armazena o ponteiro não-proprietário para o lançamento (`const Lancamento *lancamento`), a variação líquida do lançamento na conta consultada (`variacao_centavos`) e o saldo acumulado até aquela linha (`saldo_acumulado_centavos`).
* **Lista duplamente encadeada pré-existente (`No_Extrato`):** mantida na mesma `struct Extrato` para preservar compatibilidade com a navegação interativa registro a registro (`Menu_Extrato` / `Extrato_Avancar` / `Extrato_Voltar`).

### (b) Por que atendem melhor que as alternativas consideradas

* **Vetor dinâmico ordenado com `qsort` vs. Lista duplamente encadeada sem ordenação:** para exibir o **saldo acumulado linha a linha** entre duas datas, a ordem cronológica estrita é obrigatória — se um único lançamento estiver fora de ordem, todos os saldos acumulados subsequentes ficam incorretos. Embora a `Colecao_Lancamentos` já tente manter ordem na inserção, operações posicionais (`Colecao_Lancamentos_Inserir_Na_Posicao` ou `Substituir_Na_Posicao`) podem quebrar essa ordenação. Filtrar os registros do intervalo para um vetor contíguo permite ordená-los explicitamente por `(data_hora, id)` via `qsort`, calcular a soma de prefixos em uma única passada com excelente localidade de cache e oferecer acesso direto $O(1)$ por índice durante a renderização da tabela em `Menu_Extrato_Periodo`.
* **Vetor dinâmico de itens vs. Recalcular saldos na interface durante a impressão:** encapsular a variação líquida (`variacao_na_conta`, respeitando a natureza devedora das contas iniciadas por `'1'` e `'4'` e credora das demais) e o saldo acumulado dentro do TAD `Extrato` evita misturar regras contábeis com código de formatação (`printf`) em `interface.c`, além de permitir consultar qualquer linha arbitrariamente sem reprocessar os lançamentos anteriores.
* **Inteiros em centavos (`long long`) vs. `double`:** somar variações linha a linha em ponto flutuante acumula erros de arredondamento ao longo de períodos longos. Trabalhar integralmente em centavos garante precisão exata em cada linha e no saldo final do período.

### (c) Custo das operações principais

* **Construção do extrato por período (`Extrato_Criar_Periodo`):** $O(N \cdot P + K \log K)$, onde $N$ é o total de lançamentos efetivados na coleção, $P$ é o número médio de partidas por lançamento (verificadas na filtragem por conta e intervalo de datas) e $K$ é a quantidade de lançamentos encontrados dentro do período $[data\_inicial, data\_final]$ ($K \le N$). A ordenação via `qsort` custa $O(K \log K)$ e o cálculo sequencial do saldo acumulado linha a linha custa $O(K)$.
* **Consulta de quantidade, lançamento, variação e saldo acumulado (`Extrato_Quantidade`, `Extrato_Obter_Lancamento`, `Extrato_Obter_Variacao_Conta`, `Extrato_Obter_Saldo_Acumulado`):** $O(1)$ por indexação direta no vetor contíguo `itens_periodo`.
* **Liberação de memória (`Extrato_Destruir`):** $O(1)$ para liberar o vetor contíguo `itens_periodo` e a estrutura `Extrato` (e $O(K)$ apenas ao percorrer os nós encadeados do extrato navegável), sem destruir os `Lancamento *` (cuja posse permanece na `Colecao_Lancamentos`).
### Legenda de grandezas
- **N**: quantidade total de lançamentos efetivados na `Colecao_Lancamentos` percorridos na filtragem.
- **K**: quantidade de lançamentos da conta selecionada que caem dentro do período `[data_inicial, data_final]`.
- **P**: quantidade de partidas de um lançamento ao verificar se ele toca a conta e qual o valor/tipo.
