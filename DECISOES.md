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


## Decisões Arquiteturais — Importação de Extrato CSV (`Importador_CSV`)

## 1. Desacoplamento via TAD (`Importador_CSV` e `Registro_CSV`)
Toda a leitura, análise léxica e validação do arquivo CSV foi encapsulada no módulo `importacao.h` / `importacao.c`, sem qualquer chamada a `printf` ou `scanf` dentro do TAD:
- **`Importador_CSV`**: Armazena dinamicamente dois vetores separados após a leitura do arquivo — um vetor de `Registro_CSV*` válidos e um vetor de strings contendo as mensagens de erro das linhas descartadas.
- **`Registro_CSV`**: Estrutura opaca que guarda o número da linha original (`numero_linha`), a data normalizada (`AAAA/MM/DD 00:00:00`), a descrição, o valor absoluto em centavos (`unsigned long long`) e o indicador de direção (`eh_saida`).
- **Camada de Interface (`interface.c`)**: Consome os getters do TAD para exibir os avisos de linhas malformadas, perguntar ao usuário a estratégia de contrapartida e efetivar os lançamentos válidos.

---

## 2. Formato Aceito e Regras de Parsing
- **Layout esperado:** `data;descricao;valor` (delimitado estritamente por dois pontos e vírgulas `;`).
- **Cabeçalho opcional:** Se a primeira linha iniciar com `data;`, ela é ignorada automaticamente sem ser contabilizada como erro.
- **Datas:** Aceita `AAAA/MM/DD` ou `AAAA-MM-DD`, validando limites de ano (`1900`–`2100`), mês (`1`–`12`) e dias exatos do mês (incluindo anos bissextos).
- **Valores monetários:** Aceita ponto (`.`) ou vírgula (`,`) como separador decimal, com até duas casas decimais, convertendo diretamente para centavos inteiros (`unsigned long long`) para evitar erros de ponto flutuante. Valores iguais a zero são rejeitados.

---

## 3. Mapeamento Contábil e Partidas Dobradas
Cada registro válido do extrato gera um `Lancamento` com exatamente duas partidas (satisfazendo a Regra de Ouro: `Débitos == Créditos`):
- **Entradas (valor positivo no CSV):** Geram um **Débito** na conta bancária/caixa escolhida e um **Crédito** na conta de contrapartida.
- **Saídas (valor negativo no CSV):** Geram um **Crédito** na conta bancária/caixa escolhida e um **Débito** na conta de contrapartida.
- **Destinação temporal:** Se a data do registro for posterior à `data_atual` do sistema, o lançamento é enviado automaticamente para a fila de agendamentos (`Fila_Agendamentos`); caso contrário, é efetivado na coleção principal (`Colecao_Lancamentos`), atualiza os saldos e é registrado na pilha de histórico (`Historico_Operacoes`) para suportar Desfazer/Refazer.

---

## 4. Flexibilidade na Escolha da Contrapartida
Antes de processar os registros válidos, o usuário escolhe entre dois modos de operação:
1. **Contrapartida única:** Aplica a mesma conta de contrapartida para todas as linhas válidas do arquivo.
2. **Contrapartida individual:** Exibe data, descrição e valor de cada linha e solicita a conta correspondente (permitindo pular linhas específicas digitando `0`).

Em ambos os modos, o sistema impede o uso de contas inexistentes, contas agrupadoras (`SEM_VALOR`) ou da própria conta bancária como contrapartida.

---

## 5. Resiliência a Linhas Malformadas
Linhas vazias são ignoradas silenciosamente. Linhas com número incorreto de delimitadores `;`, datas inexistentes, descrições vazias (ou maiores que 99 caracteres) ou valores inválidos são registradas no vetor de erros do `Importador_CSV` com o número exato da linha no arquivo, reportadas ao usuário e puladas sem interromper a importação do restante do extrato.


## Atributos de Lançamento com Bits (`tipos`/`lancamentos.h`, `lancamentos.c`, `arquivo.c` e `interface.c`)

### (a) Estrutura de dados e operações utilizadas

Cada `Lancamento` guarda todos os seus atributos em **um único campo `unsigned int atributos`**. Cada atributo ocupa um bit, definido como macro em `lancamentos.h` com o operador de deslocamento `<<`:

| Atributo | Máscara | Valor |
| :--- | :--- | :---: |
| Conciliado | `ATTR_CONCILIADO (1u << 0)` | `0x01` |
| Estornado | `ATTR_ESTORNADO (1u << 1)` | `0x02` |
| Agendado | `ATTR_AGENDADO (1u << 2)` | `0x04` |
| Importado | `ATTR_IMPORTADO (1u << 3)` | `0x08` |
| Marcado para revisão | `ATTR_REVISAO (1u << 4)` | `0x10` |

O campo é privado ao TAD `Lancamento` e só é manipulado por funções que usam exclusivamente operadores bit-a-bit:

* `Lancamento_Adicionar_Atributo`: `atributos |= flag` (liga o bit).
* `Lancamento_Remover_Atributo`: `atributos &= ~flag` (desliga o bit).
* `Lancamento_Alternar_Atributo`: `atributos ^= flag` (inverte o bit).
* `Lancamento_Possui_Atributo`: `(atributos & flag) == flag` (todos os bits da máscara estão ligados).
* `Lancamento_Definir_Atributos` / `Lancamento_Obter_Atributos`: escrita e leitura da máscara completa (usadas na edição, para o lançamento novo herdar os atributos do antigo, e na persistência).
* `Lancamento_Formatar_Atributos`: percorre uma tabela `{flag, nome}` testando `atributos & flag` para montar o texto, por exemplo `"Importado | Revisao"`.

**Uso na interface:**

* **Marcar/desmarcar (`Menu_Marcar_Atributos`):** o usuário informa o ID de um lançamento (efetivado ou agendado) e vê a lista dos 5 atributos com `[x]` nos que estão ligados (`mascara & flag`). Escolher um número alterna o atributo com `Lancamento_Alternar_Atributo`.
* **Filtrar (`Menu_Filtrar_Por_Atributos`):** o usuário monta uma máscara de filtro alternando bits com `mascara ^= flag` e escolhe o modo de combinação:
  * **Modo "TODOS":** `Lancamento_Possui_Atributo(l, mascara)`, ou seja, `(attr & mascara) == mascara`.
  * **Modo "PELO MENOS UM":** `(attr & mascara) != 0u`.
  * Máscara vazia lista todos os lançamentos. O filtro percorre os efetivados e os agendados.
* **Atributos automáticos:** `ATTR_AGENDADO` é ligado quando o lançamento tem data futura e é desligado (`&= ~`) quando o agendamento é efetivado em `Menu_Avancar_Data`. `ATTR_IMPORTADO` é ligado em todo lançamento vindo do CSV.
* **Listagens:** todas as listagens exibem os atributos ativos por `Lancamento_Formatar_Atributos`.

**Persistência (dentro do arquivo binário):** o campo é gravado como um `uint32_t` (`flags`) no registro de cada lançamento, efetivado ou agendado.

* **Ao salvar:** `flags = atributos & MASCARA_ATRIBUTOS_VALIDOS`, onde `MASCARA_ATRIBUTOS_VALIDOS = ATTR_CONCILIADO | ATTR_ESTORNADO | ATTR_AGENDADO | ATTR_IMPORTADO | ATTR_REVISAO`.
* **Ao carregar:** se `(flags & ~MASCARA_ATRIBUTOS_VALIDOS) != 0u`, o arquivo é rejeitado como corrompido, pois há bits que o sistema desconhece. Se for válido, a máscara é restaurada com `Lancamento_Definir_Atributos`.

---

### (b) Por que essas escolhas atendem melhor aos requisitos que as alternativas consideradas

1. **Um único campo de bits vs. cinco campos `int`/`bool` separados:** com cinco campos, cada novo atributo mudaria a `struct`, o formato do arquivo e todo código que copia lançamentos. Com a máscara, os cinco atributos ocupam 5 de 32 bits de um único `unsigned int`, e as combinações ("importado e conciliado") viram uma única operação `&` em vez de vários `if`.
2. **Operações bit-a-bit em funções do TAD vs. espalhar `|`, `&` e `^` pelo código:** `interface.c` nunca toca o campo diretamente. Ele chama `Lancamento_Adicionar_Atributo` e as demais funções, então o encapsulamento do TAD opaco é mantido e a representação interna pode mudar sem afetar o resto do programa.
3. **Macros com `1u << n` vs. valores literais (`1, 2, 4, 8, 16`):** o deslocamento deixa explícito que cada atributo é "o bit n", evita erro de digitação em potências de 2 e usa `unsigned`, o que evita comportamento indefinido e extensão de sinal ao aplicar `~` e `<<`.
4. **Filtro com máscara e dois modos vs. um `if` por combinação possível:** com 5 atributos há 31 combinações não vazias, e a máscara cobre todas com o mesmo código. Os dois modos (`(attr & m) == m` e `(attr & m) != 0`) expressam "E" e "OU".
5. **`uint32_t` fixo no arquivo vs. gravar o `unsigned int` direto:** o tamanho de `unsigned int` depende da plataforma, e `uint32_t` mantém o formato idêntico em qualquer sistema. Como o dado já é um inteiro com os bits na posição certa, a persistência não precisa de conversão: o valor é gravado como está, só mascarado.
6. **Máscara de bits válidos no `salvar` e no `carregar` vs. confiar no arquivo:** se alguém editar o `minus.dat` e ligar o bit 20, a carga detecta o valor impossível e recusa o arquivo em vez de carregar um estado inconsistente. Além disso, a evolução do formato é segura: um bit novo exige atualizar `MASCARA_ATRIBUTOS_VALIDOS` e a versão do arquivo.
7. **Atributos preservados na edição e no desfazer/refazer:** `Menu_Editar_Lancamento` copia a máscara do lançamento antigo para o novo com `Lancamento_Definir_Atributos`, então editar um lançamento conciliado não apaga a conciliação.

---

### (c) Custo (tempo de execução e espaço) das operações principais

Considerando $M$ o total de lançamentos efetivados, $A$ o total de agendamentos pendentes e $K = 5$ o número (constante) de atributos:

* **Operações de bit (`Adicionar`, `Remover`, `Alternar`, `Possui`, `Definir`, `Obter`):** $\mathcal{O}(1)$ de tempo e espaço, pois cada uma é uma única operação bit-a-bit sobre uma palavra.
* **`Lancamento_Formatar_Atributos`:** $\mathcal{O}(K) = \mathcal{O}(1)$ de tempo, com $\mathcal{O}(1)$ de espaço auxiliar (escreve no buffer do chamador).
* **Espaço por lançamento:** 4 bytes (`unsigned int`) para os 5 atributos, contra cerca de 20 bytes com cinco `int`. No arquivo, 4 bytes (`uint32_t`) por lançamento.
* **Persistência dos flags:** $\mathcal{O}(1)$ por lançamento em `salvar_lancamento` e `carregar_lancamento`. A validação de bits desconhecidos é uma única operação `&`, então não altera o custo de $\mathcal{O}(P)$ por lançamento já descrito.
* **`Menu_Marcar_Atributos`:** a listagem custa $\mathcal{O}(M + A^2)$ (acesso sequencial com cache em $\mathcal{O}(1)$ nos efetivados e `Fila_Agendamentos_Obter_Indice` em $\mathcal{O}(A)$ nos agendados). A busca por ID custa $\mathcal{O}(M + A)$, e a alternância do atributo custa $\mathcal{O}(1)$.
* **`Menu_Filtrar_Por_Atributos`:** $\mathcal{O}(M + A^2)$ de tempo, com $\mathcal{O}(1)$ de espaço auxiliar. O teste de cada lançamento é $\mathcal{O}(1)$. O termo $A^2$ vem de `Fila_Agendamentos_Obter_Indice` e, como em `Arquivo_Salvar`, é aceitável por $A$ ser pequeno e por manter a fila opaca.

| Operação | Tempo | Espaço auxiliar |
| :--- | :---: | :---: |
| `Adicionar` / `Remover` / `Alternar` / `Possui` atributo | $\mathcal{O}(1)$ | $\mathcal{O}(1)$ |
| `Lancamento_Formatar_Atributos` | $\mathcal{O}(1)$ | $\mathcal{O}(1)$ |
| Gravar/ler `flags` no arquivo | $\mathcal{O}(1)$ | $\mathcal{O}(1)$ |
| `Menu_Marcar_Atributos` | $\mathcal{O}(M + A^2)$ | $\mathcal{O}(1)$ |
| `Menu_Filtrar_Por_Atributos` | $\mathcal{O}(M + A^2)$ | $\mathcal{O}(1)$ |
