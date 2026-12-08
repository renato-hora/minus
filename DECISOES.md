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

### 2.6. Ordenação Numérica de Contas Irmãs (`Ordenacao_Exibir_Hierarquia` e `comparacao_de_contas`)
- **O que faz:** Exibe o plano de contas com as subcontas de cada nível ordenadas pelo código hierárquico. Como `Conta` é um TAD opaco, a função não reordena a árvore: em cada nó, copia os ponteiros das filhas (obtidos por `Conta_Obter_Filha_Indice`) para um vetor temporário alocado com `malloc`, ordena esse vetor com `qsort`, exibe recursivamente cada filha na ordem obtida e libera o vetor com `free`. O comparador `comparacao_de_contas` compara os códigos segmento a segmento, convertendo cada segmento para inteiro com `strtol` (base 10). Se os segmentos comparados forem iguais até o fim de um dos códigos, o mais curto vem antes (`1.2` antes de `1.2.1`); se algum segmento não for numérico, recorre a `strcmp` como critério de desempate.
- **Por que é usada:**
  1. **Ordem numérica correta:** Uma comparação textual com `strcmp` colocaria `1.10` antes de `1.2`. Comparar cada segmento como número garante `1.1`, `1.2`, `1.10`.
  2. **Preservação do encapsulamento:** A função usa apenas os acessores públicos de `contas.h` (`Conta_Obter_Codigo`, `Conta_Obter_Nome`, `Conta_Obter_Quantidade_Filhas`, `Conta_Obter_Filha_Indice`, `Conta_Calcular_Saldo_Centavos`), sem acessar `contas_filhas` diretamente. `contas.c` e `contas.h` não foram alterados.
  3. **Independência da ordem de cadastro:** A estrutura da árvore e a tabela hash (que guarda ponteiros para as contas) permanecem intactas; apenas a ordem de exibição muda.
- **Complexidade Temporal:** Ordenação em todos os níveis: $\mathcal{O}\left(\sum_i f_i \log f_i\right) \subseteq \mathcal{O}(N \log F)$, onde $f_i$ é a quantidade de filhas do nó $i$, $N$ o total de contas e $F$ o maior número de filhas de uma conta; cada comparação é $\mathcal{O}(1)$, pois os códigos têm tamanho máximo fixo. A exibição mantém o custo do `Conta_Exibir_Hierarquia` original, que recalcula o saldo da subárvore em cada nó ($\mathcal{O}(N \times H)$ no pior caso($\mathcal{O}(N)$ da 2.5 se refere só ao cálculo do saldo total.)).
- - **Trade-off Assumido:** Como a ordenação foi isolada em `ordenacao.c` e `Conta` é um TAD opaco, a função não consegue reordenar o vetor `contas_filhas` e precisa reimplementar a exibição da hierarquia, o que duplica a lógica do `Conta_Exibir_Hierarquia` original e exige um vetor temporário alocado com `malloc` em cada nó com filhas. A alternativa seria implementar a ordenação dentro de `contas.c`, ordenando o próprio vetor de filhas no lugar, com menos código e sem alocação extra. Optou-se pelo isolamento para manter as structs opacas e não alterar módulos já utilizados e testados pelo restante da equipe, aceitando o custo adicional de $\mathcal{O}(F)$ de memória por nó e a duplicação da rotina de exibição.
- **Complexidade Espacial:** $\mathcal{O}(H \times F)$ auxiliar na Heap (os vetores temporários dos nós do caminho atual da recursão permanecem vivos até o retorno) mais $\mathcal{O}(H)$ na pilha de chamadas, onde $H$ é a altura máxima da árvore.
 
---
 
### 2.7. Navegação e Seta de Posição do Extrato (`Menu_Extrato`)
- **O que faz:** Lê o código da conta, valida sua existência (`Tabela_Contas_Buscar`), cria o extrato e, em laço, exibe o lançamento atual com suas partidas, precedido por uma seta piscante (`\033[5m>\033[0m`). Aceita `n` (próximo, mais recente), `p` (anterior, mais antigo) e `0` (voltar), avisa quando o usuário já está no primeiro ou no último lançamento e destrói o extrato ao sair.
- **Por que é usada:**
  1. **Seta sem biblioteca adicional:** A sequência de escape ANSI é a mesma técnica já usada em `Limpar_Tela`, dispensando bibliotecas fora das já utilizadas no projeto. O efeito de piscar é executado pelo próprio terminal e pode não ocorrer em terminais que ignoram esse atributo.
  2. **Navegação por comandos de texto:** A leitura de teclas de seta do teclado ou a animação por redesenho exigiriam entrada sem bloqueio (`conio.h` ou `termios`), pois `scanf` bloqueia a execução; por isso a navegação usa letras seguidas de Enter, mantendo o código portável.
  3. **Tratamento de casos de borda:** Conta inexistente, conta sem movimentações e tentativas de avançar ou retroceder além dos extremos são tratadas com aviso, sem encerrar o programa.
- **Complexidade Temporal:** $\mathcal{O}(M \times P)$ para abrir o extrato (item 1.3); depois, $\mathcal{O}(1)$ por comando de navegação e $\mathcal{O}(P)$ por tela redesenhada, que imprime as $P$ partidas do lançamento atual.
- **Complexidade Espacial:** $\mathcal{O}(1)$ auxiliar na *stack* (buffer `codigo[64]`), além da lista $\mathcal{O}(K)$ do item 1.3.
  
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
  
### 4.3. Modularização dos Recursos de Extrato e Ordenação
- **Encapsulamento Mantido:** O extrato navegável e a ordenação do plano de contas foram implementados exclusivamente em módulos novos. A estrutura `No_Extrato` e a `struct Extrato` são definidas apenas dentro de `extrato.c`, e `extrato.h` expõe somente o tipo opaco `Extrato` e as cinco funções públicas (`Extrato_Criar`, `Extrato_Avancar`, `Extrato_Voltar`, `Extrato_Atual` e `Extrato_Destruir`). Já `ordenacao.c` utiliza apenas os acessores públicos de `contas.h`, sem acessar diretamente o vetor `contas_filhas`. Nenhum campo interno de `Conta`, `Lancamento` ou `Colecao_Lancamentos` foi exposto, e `contas.c` e `lancamentos.c` não precisaram ser alterados.
- **Integração Mínima com a Interface:** A única mudança em módulos já existentes ficou restrita a `interface.c` e `interface.h`: a nova função `Menu_Extrato`, a opção `[11] Extrato de uma conta` no menu principal e a troca da chamada em `Menu_Exibir_Saldo` para `Ordenacao_Exibir_Hierarquia`. Os demais módulos clientes (`historico.c`, `agendamentos.c`, `main.c`) mantiveram suas interfaces públicas intactas.
- **Gestão de Memória e Compilação:** `Extrato_Destruir` libera cada nó da lista e a estrutura descritora, mas nunca os lançamentos, que continuam pertencendo à coleção; o vetor temporário de filhas da ordenação é liberado com `free` após a recursão. Os módulos compilam sem avisos sob `gcc -Wall -Wextra -std=c11`, e uma sessão de teste com AddressSanitizer e LeakSanitizer (extrato de conta com lançamentos, sem lançamentos e inexistente, navegação nos dois sentidos e exibição ordenada do plano de contas) não registrou erros de memória nem vazamentos.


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

---

## Busca Rápida de Contas - Tabela Hash (`busca.h` / `busca.c`)

### (a) Quais estruturas de dados foram escolhidas e para quê

Para acelerar a busca de contas, usamos uma **Tabela Hash com encadeamento separado**, organizada no TAD opaco `Tabela_Contas` (`busca.h` / `busca.c`). A estrutura guarda um vetor dinâmico de ponteiros (`No_Hash **gabetas`), a capacidade da tabela (iniciada em `101`, um número primo) e a quantidade de contas já indexadas.

Cada nó `No_Hash` armazena apenas um ponteiro `Conta *`, que aponta para a conta já existente na árvore, e o ponteiro `proximo` para lidar com colisões na mesma gabeta. Para espalhar as chaves, a função `tabela_hash` aplica um hash polinomial com multiplicador 31 sobre os caracteres do código hierárquico e tira o módulo pela capacidade.

**Papel das funções principais:**
* `Tabela_Contas_Criar`: aloca a tabela e inicializa o vetor de gabetas zerado com `calloc`.
* `Tabela_Contas_Inserir`: guarda o ponteiro de cada conta recém-criada na árvore (além das 5 raízes no `main.c`), bloqueando códigos duplicados.
* `Tabela_Contas_Buscar`: encontra direto a `Conta *` a partir do código hierárquico. Ela entra na criação de contas, no registro, edição e remoção de lançamentos, na efetivação de agendamentos, no recálculo de saldos do desfazer/refazer e na consulta de extrato.
* `Tabela_Contas_Destruir`: libera só os nós `No_Hash` e o vetor de gabetas, sem mexer nas `Conta`, que continuam sob responsabilidade da árvore.

---

### (b) Por que ela atende aos requisitos melhor que as alternativas consideradas

1. **Troca da busca linear na árvore:** na Fase 1, qualquer validação de conta ou atualização de saldo precisava percorrer as 5 árvores recursivamente (`Conta_Buscar_Subconta`), o que custava $\mathcal{O}(N)$ por busca (e $\mathcal{O}(P \times N)$ por lançamento). Com a Tabela Hash, a árvore fica responsável apenas pela hierarquia e pelos saldos consolidados, enquanto a busca por código cai para $\mathcal{O}(1)$ na média.
2. **Encadeamento separado em vez de endereçamento aberto:** o encadeamento separado resolve colisões de forma bem mais direta e não exige redimensionamento imediato nem marcadores especiais (tombstones) caso precisemos remover contas no futuro.
3. **Capacidade prima (`101`) com hash polinomial:** ajuda a quebrar padrões de colisão em códigos parecidos, como `1.1`, `1.2`, `1.10` e `2.1`.

---

### (c) Custo (tempo de execução) das operações principais

Chamando de $N$ o total de contas cadastradas e de $C$ a capacidade da tabela (com fator de carga $\alpha = N / C$):

* **`Tabela_Contas_Criar`:** $\mathcal{O}(C)$ de tempo e espaço.
* **`Tabela_Contas_Inserir`:** $\mathcal{O}(1)$ no caso médio ($\mathcal{O}(N)$ no pior caso, se todas as chaves caírem na mesma gabeta) e $\mathcal{O}(1)$ de espaço por nó inserido.
* **`Tabela_Contas_Buscar`:** $\mathcal{O}(1)$ no caso médio ($\mathcal{O}(N)$ no pior caso) e $\mathcal{O}(1)$ de espaço.
* **`Tabela_Contas_Destruir`:** $\mathcal{O}(C + N)$ de tempo e $\mathcal{O}(1)$ de espaço auxiliar.

---

## Lançamentos Agendados - Fila Ordenada por Data (`agendamentos.h` / `agendamentos.c`)

### (a) Quais estruturas de dados foram escolhidas e para quê

Para os agendamentos, adotamos uma **Fila de Prioridade implementada com Lista Simplesmente Encadeada ordenada por data**, no TAD opaco `Fila_Agendamentos` (`agendamentos.h` / `agendamentos.c`).

Cada nó `No_Agendamento` guarda um ponteiro `Lancamento *` e o ponteiro `proximo`. Já a `Fila_Agendamentos` mantém o ponteiro `inicio` (sempre apontando para o agendamento com a data mais próxima) e o contador `quantidade`. Como as datas seguem o formato `AAAA/MM/DD HH:MM:SS`, dá para manter a ordem cronológica direto com `strcmp`.

**Papel das funções principais:**
* `Fila_Agendamentos_Enfileirar`: insere o lançamento futuro já na posição cronológica correta, mantendo a ordem de chegada quando há datas iguais.
* `Fila_Agendamentos_Inicio` e `Fila_Agendamentos_Desenfileirar`: consultam e retiram o primeiro item da fila em tempo constante quando avançamos a data (`Menu_Avancar_Data`), passando a posse do `Lancamento *` para a `Colecao_Lancamentos` sem destruí-lo.
* `Fila_Agendamentos_Obter_Quantidade`, `Obter_Indice`, `Buscar_Posicao_Por_Id`, `Remover_Da_Posicao` e `Remover_Lancamento`: atendem à listagem (`Menu_Listar_Agendamentos`), edição, remoção e integração com o desfazer/refazer.
* `Fila_Agendamentos_Destruir`: libera todos os nós e destrói os lançamentos ainda pendentes caso o programa seja encerrado antes da efetivação.

---

### (b) Por que ela atende aos requisitos melhor que as alternativas consideradas

1. **Efetivação direta ao avançar a data:** como a fila já fica ordenada por data, quando `data_atual` avança basta checar o primeiro elemento (`Fila_Agendamentos_Inicio`) e ir desenfileirando enquanto a data for menor ou igual à nova data atual, parando assim que aparecer o primeiro lançamento que ainda não venceu.
2. **Lista encadeada ordenada em vez de vetor dinâmico:** em um vetor, inserir um agendamento no meio ou remover do começo obrigaria a deslocar todos os elementos seguintes na memória ($\mathcal{O}(A)$ cópias). Na lista encadeada, tirar do início custa $\mathcal{O}(1)$ e a inserção ordenada só troca ponteiros, sem realocações nem cópias.
3. **Separação da coleção principal:** manter os agendamentos fora da `Colecao_Lancamentos` impede que lançamentos futuros mexam no saldo das contas ou poluam o extrato antes do vencimento.

---

### (c) Custo (tempo de execução) das operações principais

Chamando de $A$ o número de lançamentos agendados pendentes na fila:

* **`Fila_Agendamentos_Criar`, `Inicio`, `Obter_Quantidade` e `Desenfileirar`:** $\mathcal{O}(1)$ de tempo e espaço.
* **`Fila_Agendamentos_Enfileirar`:** $\mathcal{O}(1)$ no melhor caso (fila vazia ou data anterior ao início) e $\mathcal{O}(A)$ no pior caso para encontrar a posição certa; $\mathcal{O}(1)$ de espaço por nó.
* **`Fila_Agendamentos_Obter_Indice`, `Buscar_Posicao_Por_Id`, `Remover_Da_Posicao`, `Remover_Lancamento` e `Destruir`:** $\mathcal{O}(A)$ de tempo e $\mathcal{O}(1)$ de espaço auxiliar.
* **Memória total da fila:** $\mathcal{O}(A)$ na Heap.

---

# Fase 3: Persistência, Importação CSV e Atributos com Bits

## Persistência em Arquivo Binário (`arquivo.h` / `arquivo.c` e `main.c`)

### (a) Formato do arquivo binário e estruturas utilizadas

Para salvar e carregar o estado completo do sistema (`minus.dat`), criamos o módulo `arquivo.h` / `arquivo.c`. Ele grava e lê os dados campo a campo em modo binário (`"wb"` e `"rb"`) usando os tipos inteiros de tamanho fixo da `<stdint.h>` (`uint8_t`, `int32_t`, `uint32_t` e `uint64_t`).

Já as strings de tamanho variável seguem o esquema de tamanho prefixado (length-prefixed) nas funções auxiliares `escrever_string` e `ler_string`. Primeiro a gente grava um `uint32_t` com a quantidade de caracteres e depois grava só esses bytes, sem o `'\0'`, que é colocado de volta na hora da leitura.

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
* Validação dos dados lidos: limite máximo de tamanho para cada string (`tam >= tamanho_destino`), tipos válidos de conta e de partida, `qtd_partidas` entre `2` e `1000`, valores maiores que zero, máscara sem bits desconhecidos (`(flags & ~MASCARA_ATRIBUTOS_VALIDOS) != 0u`), busca na `Tabela_Contas` para confirmar que a conta existe e aceita valores, e a validação da Regra de Ouro (`Lancamento_Validar_Regra_Ouro`).
* Conferência de sobra no final do arquivo: se ainda existir qualquer byte depois do último agendamento, o arquivo é rejeitado.
* No `main.c`, se `Arquivo_Carregar` retornar `ARQUIVO_ERRO`, o programa mostra uma mensagem de erro, destrói qualquer dado que tenha sido carregado pela metade e reinicia as estruturas limpas, sem travar e sem deixar vazamento de memória.

---

### (b) Por que essas escolhas atendem melhor aos requisitos que as alternativas consideradas

1. **Serialização campo a campo com `<stdint.h>` vs. gravar `struct` inteira (`fwrite(&conta, sizeof(Conta), 1, f)`):** as structs do sistema guardam ponteiros (`char *`, `Partida **`) que viram endereços de RAM inválidos quando o programa abre de novo, e também têm padding de alinhamento na memória. Gravando campo a campo com os tipos fixos da `<stdint.h>`, não vai padding para o disco e o tamanho não muda entre sistemas operacionais diferentes (por exemplo, `long` tem 4 bytes no Windows 64-bit e 8 bytes no Linux 64-bit).
2. **Contas salvas em pré-ordem vs. ordem arbitrária:** quando a gente percorre a árvore em pré-ordem, toda conta pai (como `1.1`) sempre é salva e lida antes das filhas (como `1.1.2`). Na hora de carregar, é só cortar o último trecho do código buscando o último `'.'` com `strrchr` e achar o pai em $\mathcal{O}(1)$ na `Tabela_Contas`, sem precisar ler o arquivo duas vezes.
3. **Recálculo dos saldos ao carregar os lançamentos vs. salvar saldos brutos das contas:** em vez de salvar os saldos prontos das contas (o que poderia deixar o saldo batendo errado com as movimentações se alguém mexesse no arquivo), nós recalculamos tudo chamando `Conta_Atualizar_Saldo` conforme cada lançamento efetivado é carregado. Assim o saldo final sempre bate com o histórico.
4. **Encapsulamento mantido:** o `arquivo.c` só mexe em `Conta`, `Lancamento`, `Colecao_Lancamentos`, `Fila_Agendamentos` e `Tabela_Contas` usando os getters e as funções públicas dos `.h`. Nenhum TAD opaco é quebrado.

---

### (c) Custo (tempo de execução e espaço) das operações principais

Considerando $N$ o número de subcontas, $H$ a altura máxima da árvore, $M$ o total de lançamentos efetivados, $A$ o total de agendamentos pendentes, $P$ a quantidade média de partidas por lançamento e $L$ o comprimento de uma string:

* **`escrever_string` e `ler_string`:** $\mathcal{O}(L)$ de tempo e $\mathcal{O}(1)$ de espaço auxiliar (operam diretamente sobre buffers fixos na *stack* sem alocação dinâmica).
* **`contar_subcontas` e `salvar_subcontas`:** $\mathcal{O}(N)$ de tempo (visita cada subconta exatamente uma vez em pré-ordem) e $\mathcal{O}(H)$ de espaço na pilha de chamadas da recursão.
* **`carregar_subcontas`:** $\mathcal{O}(N)$ de tempo no caso médio ($\mathcal{O}(N^2)$ no pior caso teórico de colisão total na Tabela Hash), pois cada conta pai é localizada em $\mathcal{O}(1)$ médio na `Tabela_Contas`, e $\mathcal{O}(N)$ de espaço na Heap para as contas e nós da hash.
* **`salvar_lancamento`, `carregar_lancamento` e `validar_contas_lancamento`:** $\mathcal{O}(P)$ de tempo médio por lançamento (cada conta de partida é validada em $\mathcal{O}(1)$ médio na `Tabela_Contas`) e $\mathcal{O}(P)$ de espaço na Heap para o lançamento e suas partidas.
* **`Arquivo_Salvar`:** $\mathcal{O}(N + M \times P + A^2 + A \times P)$ de tempo e $\mathcal{O}(H)$ de espaço auxiliar. As subcontas e os lançamentos efetivados são percorridos em tempo linear (o cache de cursor da `Colecao_Lancamentos` garante $\mathcal{O}(1)$ por acesso sequencial). Já os agendamentos usam `Fila_Agendamentos_Obter_Indice` (travessia a partir de `inicio`), gerando o termo $\mathcal{O}(A^2)$ — custo aceitável na prática por manter o TAD opaco e porque a quantidade de agendamentos futuros $A$ tende a ser pequena frente ao histórico $M$.
* **`Arquivo_Carregar`:** $\mathcal{O}(N + M \times P + A^2 + A \times P)$ de tempo no caso médio e $\mathcal{O}(N + M \times P + A \times P)$ de espaço na Heap. Como os lançamentos efetivados já foram gravados em ordem cronológica, `Colecao_Lancamentos_Adicionar` encadeia cada item diretamente pelo ponteiro `fim` em $\mathcal{O}(1)$ e recalcula os saldos em $\mathcal{O}(P)$ via `Tabela_Contas`; os agendamentos são reenfileirados ordenadamente em $\mathcal{O}(A^2)$.

| Operação (`arquivo.c`) | Tempo (caso médio) | Espaço auxiliar |
| :--- | :---: | :---: |
| `escrever_string` / `ler_string` | $\mathcal{O}(L)$ | $\mathcal{O}(1)$ |
| `contar_subcontas` / `salvar_subcontas` | $\mathcal{O}(N)$ | $\mathcal{O}(H)$ |
| `carregar_subcontas` | $\mathcal{O}(N)$ | $\mathcal{O}(1)$ |
| `salvar_lancamento` / `carregar_lancamento` | $\mathcal{O}(P)$ | $\mathcal{O}(1)$ |
| `Arquivo_Salvar` | $\mathcal{O}(N + M \times P + A^2 + A \times P)$ | $\mathcal{O}(H)$ |
| `Arquivo_Carregar` | $\mathcal{O}(N + M \times P + A^2 + A \times P)$ | $\mathcal{O}(1)$ |
