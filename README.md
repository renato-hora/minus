# MINUS — Sistema de Contabilidade Pessoal por Partidas Dobradas

Projeto desenvolvido para a disciplina **Programação C (COMP0512)** — Turma **T02** (2026.2).

**Professor:** André Yoshiaki Kashiwabara  
**Integrantes:**
- Alice Mariane Santos das Neves
- Ian Jonas Souza Silveira do Nascimento
- Mateus Silva Rabêlo Brito
- Renato de Santana Hora

---

## Compilação e Execução (Linux / GCC)

O projeto usa apenas a biblioteca padrão da linguagem C (padrão **C11**), compilando sem avisos com `-Wall -Wextra -std=c11`:

```bash
cd Minus
make
./minus
```

Para remover o executável compilado:

```bash
cd Minus
make clean
```

Para verificar memória com Valgrind (Linux):

```bash
cd Minus
valgrind --leak-check=full ./minus
```

---

## Funcionalidades Implementadas

- **Plano de contas hierárquico** (`contas.c`, `ordenacao.c`, `busca.c`): criação de subcontas a partir das 5 categorias principais (`Ativo`, `Passivo`, `Receita`, `Despesa`, `Patrimônio líquido`), busca em $\mathcal{O}(1)$ via Tabela Hash e exibição ordenada numericamente com saldos recursivos em centavos inteiros.
- **Lançamentos e histórico cronológico** (`lancamentos.c`, `historico.c`): validação da Regra de Ouro (débitos = créditos), inserção cronológica inclusive retroativa em lista duplamente encadeada com cache de cursor, edição, remoção e **Desfazer / Refazer** (duas pilhas).
- **Lançamentos agendados** (`agendamentos.c`): fila ordenada por data e avanço de data simulado (`[10] Avancar data atual`), efetivando automaticamente agendamentos vencidos.
- **Extrato navegável por conta** (`extrato.c`): navegação passo a passo (anterior/próximo) nos lançamentos de uma conta específica.
- **Persistência em arquivo binário** (`arquivo.c`): carregamento automático ao abrir o programa e salvamento automático ao encerrar (`[0] Desligar o MINUS`) no arquivo `minus.dat` (número mágico `MNS`, versão `1`, tipos fixos `<stdint.h>` e rejeição segura de arquivos corrompidos ou truncados).
- **Importação de extrato CSV** (`importacaoCSV.c`): leitura de arquivos texto no formato `data;descricao;valor` (com data `AAAA/MM/DD` ou `AAAA-MM-DD`), permitindo escolher contrapartida única ou linha a linha e reportando/pulando linhas malformadas.
- **Atributos com operadores bit-a-bit** (`lancamentos.c`, `interface.c`): marcação/desmarcação (`[13]`) e filtro combinado (`[14]`, suportando *deve ter* `[+]` e *não deve ter* `[-]`) para os atributos `Conciliado`, `Estornado`, `Agendado`, `Importado` e `Revisao`, persistidos no arquivo binário.
- **Relatórios da Fase 4:**
  - **`[15] Balancete de verificação`** (`balancete.c`): lista todas as contas (com agregação hierárquica nas agrupadoras) com débitos, créditos, saldo devedor e saldo credor em todo o período ou em um intervalo de datas, comprovando o fechamento das partidas dobradas.
  - **`[16] Relatório de metas e investimentos`** (`relatorio_investimentos.c`): painel interativo com distribuição de ativos em gráfico de barras ASCII, acompanhamento de carteira (capital investido, valor atual, lucro/perda e rentabilidade) e evolução mensal comparada a metas configuráveis de valor (R$) e poupança/aporte (% da receita).
  - **`[17] Extrato por período`** (`extrato.c`): movimentações de uma conta entre duas datas em ordem cronológica, com variação por lançamento e saldo acumulado linha a linha.
  - **`[18] Despesas por categoria`** (`relatorio_despesas.c`): ranking de despesas agrupadas por categoria no período escolhido, com percentual de participação e gráfico de barras ASCII.

---

## Como Usar a Importação de Extrato CSV

1. Prepare um arquivo `.csv` com 3 colunas separadas por `;` no formato `data;descricao;valor` (data em `AAAA/MM/DD` ou `AAAA-MM-DD`; valores negativos representam saídas e positivos representam entradas):

```csv
data;descricao;valor
2026/11/02;Padaria Pao Quente;-24.50
2026/11/05;Salario Mensal;5800.00
```

2. No programa, crie antes a conta do extrato (ex.: `1.1` Banco, tipo `Recebe Valores`) e as contas de contrapartida (ex.: `4.1` Despesas, `3.1` Receitas).
3. Escolha a opção **`[12] Importar extrato CSV`** e informe o nome do arquivo (se estiver na mesma pasta do executável) ou o caminho completo até ele.
4. Informe a conta do extrato e escolha se deseja aplicar uma contrapartida única para todas as linhas ou definir conta por linha. Linhas malformadas são reportadas e puladas automaticamente, e os lançamentos importados recebem o atributo `Importado`.

---

## Persistência em Arquivo Binário (`minus.dat`)

- **Salvamento:** ocorre automaticamente ao encerrar o programa pela opção **`[0] Desligar o MINUS`** (evite fechar a janela do terminal diretamente para não pular o salvamento).
- **Carregamento:** ao abrir o programa, o arquivo `minus.dat` da pasta atual é recarregado automaticamente (contas, saldos, lançamentos, atributos, agendamentos e data atual).
- **Detecção de corrupção:** se o arquivo estiver truncado, alterado ou com cabeçalho/versão incompatível, o sistema exibe uma mensagem de erro clara e inicia limpo sem travar.

---

## Atributos e Filtros (`[13]` e `[14]`)

- Na opção **`[13] Marcar/desmarcar atributos`**, escolha o ID de um lançamento e alterne qualquer um dos 5 atributos (`Conciliado`, `Estornado`, `Agendado`, `Importado`, `Revisao`).
- Na opção **`[14] Filtrar por atributos`**, cada atributo alterna entre 3 estados: **`[+]`** (*deve ter*), **`[-]`** (*não deve ter*) e **`[ ]`** (*ignorar*). Por exemplo, para listar *"importados e não conciliados"*, marque `[+] Importado` e `[-] Conciliado` e aplique o filtro.

---

## Massa de Dados de Demonstração (4 Meses)

O repositório inclui dois arquivos prontos dentro de `Minus/` para testes e demonstração ao vivo:

### 1. Base completa de 4 meses (`Minus/dados_demo.dat`)
Contém um cenário realista de **Setembro a Dezembro de 2026** com 32 subcontas (até 3 níveis hierárquicos, incluindo `4.1` a `4.10` e `1.4 Investimentos`), 74 lançamentos efetivados (incluindo múltiplas partidas, estorno, aportes/rendimentos e todos os 5 atributos de bits) e 4 agendamentos futuros.

Para executar o sistema com essa base carregada:

**Linux / macOS:**
```bash
cd Minus
cp dados_demo.dat minus.dat
make
./minus
```

**Windows (PowerShell):**
```powershell
cd Minus
Copy-Item dados_demo.dat minus.dat -Force
```
*(No CLion, copie `Minus/dados_demo.dat` para `Minus/cmake-build-debug/minus.dat` antes de executar.)*

### 2. Extrato CSV de demonstração (`Minus/extrato_demo.csv`)
Contém 7 movimentações válidas (incluindo formatos `/` e `-`, vírgula/ponto decimal, entrada positiva, saídas negativas e 1 lançamento futuro) e 3 linhas propositalmente inválidas para testar o tratamento de erros.

Com o programa aberto (após carregar `dados_demo.dat`), escolha **`[12] Importar extrato CSV`**, informe `extrato_demo.csv` e use uma conta existente (ex.: `1.1.2` Nubank) como conta bancária.

---

## Documentação Técnica

As escolhas de estruturas de dados, layout do arquivo binário e análises de complexidade estão documentadas em [DECISOES.md](DECISOES.md).
