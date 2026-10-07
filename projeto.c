#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>


typedef enum { SAIR, CONTINUAR } Estado_Programa;

typedef enum { SEM_VALOR, COM_VALOR } Tipo_Conta;

typedef enum { DEBITO, CREDITO } Tipo_Partida;


typedef struct Conta {
    long long valor_centavos;
    struct Conta **contas_filhas;
    Tipo_Conta tipo;
    int quantidade_filhas;
    int capacidade;
    char *nome;
    char *codigo_hierarquico;
} Conta;

typedef struct Partida {
    unsigned long long valor_centavos;
    Tipo_Partida tipo;
    char codigo_conta[64];
} Partida;

typedef struct Lancamento {
    Partida *partidas;
    int identificador;
    int quantidade_partidas;
    char *descricao;
    char data_hora[20];
} Lancamento;


void Limpar_Buffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
    }
}

void Limpar_Tela() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
    printf("\033[H\033[2J");
    fflush(stdout);
}

void Esperar(double segundos) {
    fflush(stdout);
    clock_t tempo_alvo = clock() + (segundos * CLOCKS_PER_SEC);
    while (clock() < tempo_alvo) {
    }
}

void Obter_Data_Hora_Atual(char *destino_string, size_t tamanho_maximo) {
    time_t tempo_segundos = time(NULL);
    struct tm *informacao_tempo = localtime(&tempo_segundos);
    strftime(destino_string, tamanho_maximo, "%d/%m/%Y %H:%M:%S", informacao_tempo);
}


int Ler_Valor_Centavos(unsigned long long *centavos_out) {
    long long reais = 0, centavos = 0;
    char buffer[64];

    printf("Valor (R$ ex: 120.00 ou 120,00): ");
    if (scanf(" %63s", buffer) != 1) return 0;
    Limpar_Buffer();

    char *ponto = strchr(buffer, ',');
    if (ponto) *ponto = '.';

    ponto = strchr(buffer, '.');
    if (ponto) {
        *ponto = '\0';
        reais = atoll(buffer);
        char *cent_str = ponto + 1;
        if (strlen(cent_str) == 1) centavos = (cent_str[0] - '0') * 10;
        else if (strlen(cent_str) >= 2) centavos = (cent_str[0] - '0') * 10 + (cent_str[1] - '0');
    } else {
        reais = atoll(buffer);
        centavos = 0;
    }

    if (reais < 0 || centavos < 0) return 0;
    *centavos_out = (unsigned long long) (reais * 100 + centavos);
    return 1;
}


long long Calcular_Saldo_Centavos(const Conta *conta) {
    if (conta == NULL) return 0;

    long long total = conta->valor_centavos;
    for (int i = 0; i < conta->quantidade_filhas; i++) {
        total += Calcular_Saldo_Centavos(conta->contas_filhas[i]);
    }
    return total;
}


Conta *Buscar_Conta(Conta *contas, int quantidade_contas, const char *codigo_hierarquico) {
    if (contas == NULL || codigo_hierarquico == NULL) return NULL;

    int capacidade_pilha = 100;
    int topo = 0;
    Conta **pilha = (Conta **) malloc(capacidade_pilha * sizeof(Conta *));
    if (pilha == NULL) return NULL;

    for (int indice = 0; indice < quantidade_contas; indice++) {
        pilha[topo++] = &contas[indice];
    }

    Conta *conta_encontrada = NULL;

    while (topo > 0) {
        Conta *conta_atual = pilha[--topo];

        if (conta_atual->codigo_hierarquico && strcmp(conta_atual->codigo_hierarquico, codigo_hierarquico) == 0) {
            conta_encontrada = conta_atual;
            break;
        }

        for (int indice = 0; indice < conta_atual->quantidade_filhas; indice++) {
            if (conta_atual->contas_filhas[indice] != NULL) {
                if (topo >= capacidade_pilha) {
                    capacidade_pilha *= 2;
                    Conta **ponteiro_temporario = (Conta **) realloc(pilha, capacidade_pilha * sizeof(Conta *));
                    if (ponteiro_temporario == NULL) {
                        free(pilha);
                        return NULL;
                    }
                    pilha = ponteiro_temporario;
                }
                pilha[topo++] = conta_atual->contas_filhas[indice];
            }
        }
    }

    free(pilha);
    return conta_encontrada;
}


int Regra_Ouro(const Partida *partidas, int quantidade_partidas) {
    unsigned long long total_debito = 0;
    unsigned long long total_credito = 0;

    for (int i = 0; i < quantidade_partidas; i++) {
        if (partidas[i].tipo == DEBITO) {
            total_debito += partidas[i].valor_centavos;
        } else {
            total_credito += partidas[i].valor_centavos;
        }
    }

    if (total_debito != total_credito) {
        printf("\n[ERRO] Lancamento desbalanceado!\n");
        printf("Total Debitos : R$ %.2f\n", total_debito / 100.0);
        printf("Total Creditos: R$ %.2f\n", total_credito / 100.0);

        long long diferenca = (long long) total_debito - (long long) total_credito;
        printf("Diferenca     : R$ %.2f\n", diferenca / 100.0);
        return 0;
    }
    return 1;
}


void Atualizar_Saldos_Lancamento(Conta *contas, int quantidade_contas, const Partida *partidas,
                                 int quantidade_partidas) {
    for (int indice = 0; indice < quantidade_partidas; indice++) {
        Conta *conta_encontrada = Buscar_Conta(contas, quantidade_contas, partidas[indice].codigo_conta);
        if (conta_encontrada == NULL) continue;

        char categoria_raiz = conta_encontrada->codigo_hierarquico[0];

        if (categoria_raiz == '1' || categoria_raiz == '4') {
            if (partidas[indice].tipo == DEBITO)
                conta_encontrada->valor_centavos += partidas[indice].valor_centavos;
            else
                conta_encontrada->valor_centavos -= partidas[indice].valor_centavos;
        } else {
            if (partidas[indice].tipo == CREDITO)
                conta_encontrada->valor_centavos += partidas[indice].valor_centavos;
            else
                conta_encontrada->valor_centavos -= partidas[indice].valor_centavos;
        }
    }
}


void Exibir_Contas_Hierarquia(const Conta *conta, int nivel_hierarquia) {
    if (conta == NULL) return;

    for (int indice = 0; indice < nivel_hierarquia; indice++) {
        printf("   ");
    }

    long long saldo_centavos = Calcular_Saldo_Centavos(conta);
    printf("%s - %s: R$ %.2f\n", conta->codigo_hierarquico, conta->nome, saldo_centavos / 100.0);

    for (int indice = 0; indice < conta->quantidade_filhas; indice++) {
        Exibir_Contas_Hierarquia(conta->contas_filhas[indice], nivel_hierarquia + 1);
    }
}


Conta *Alocar_Conta(const char *codigo_hierarquico, const char *nome, Tipo_Conta tipo) {
    Conta *nova_conta = (Conta *) malloc(sizeof(Conta));
    if (nova_conta == NULL) return NULL;

    nova_conta->valor_centavos = 0;
    nova_conta->contas_filhas = NULL;
    nova_conta->tipo = tipo;
    nova_conta->quantidade_filhas = 0;
    nova_conta->capacidade = 0;
    nova_conta->nome = strdup(nome);
    nova_conta->codigo_hierarquico = strdup(codigo_hierarquico);

    return nova_conta;
}


void Adicionar_Conta_Filha(Conta *pai, Conta *filha) {
    if (pai == NULL || filha == NULL) return;

    if (pai->quantidade_filhas == pai->capacidade) {
        int capacidade_nova = (pai->capacidade == 0) ? 2 : pai->capacidade * 2;
        Conta **ponteiro_temporario = (Conta **) realloc(pai->contas_filhas, capacidade_nova * sizeof(Conta *));
        if (ponteiro_temporario == NULL) return;
        pai->contas_filhas = ponteiro_temporario;
        pai->capacidade = capacidade_nova;
    }
    pai->contas_filhas[pai->quantidade_filhas] = filha;
    pai->quantidade_filhas++;
}


void Criar_Conta(Conta *contas, int quantidade_contas) {
    int opcao_selecionada = CONTINUAR;
    while (opcao_selecionada != SAIR) {
        Limpar_Tela();
        printf("================ CRIACAO DE CONTAS ================\n\n");
        printf("Categorias Principais:\n");
        printf("[1] Ativo\n");
        printf("[2] Passivo\n");
        printf("[3] Receita\n");
        printf("[4] Despesa\n");
        printf("[5] Patrimonio Liquido\n\n");
        printf("[0] Voltar para o menu principal\n\n");
        printf("Opcao: ");

        if (scanf("%d", &opcao_selecionada) != 1) {
            Limpar_Buffer();
            continue;
        }
        Limpar_Buffer();

        if (opcao_selecionada == 0) return;

        if (opcao_selecionada >= 1 && opcao_selecionada <= quantidade_contas) {
            Conta *raiz = &contas[opcao_selecionada - 1];

            Limpar_Tela();
            printf("--- Criar nova subconta em '%s (%s)' ---\n\n", raiz->nome, raiz->codigo_hierarquico);

            char codigo_subconta[64];
            printf("Informe o codigo hierarquico completo (ex: %s.1 ou %s.1.1): ",
                   raiz->codigo_hierarquico, raiz->codigo_hierarquico);
            scanf(" %63s", codigo_subconta);
            Limpar_Buffer();

            if (codigo_subconta[0] - '0' != opcao_selecionada) {
                printf("\n[ERRO] O codigo deve comecar com %d para a categoria '%s'.\n",
                       opcao_selecionada, raiz->nome);
                Esperar(2.5);
                continue;
            }

            if (Buscar_Conta(contas, quantidade_contas, codigo_subconta) != NULL) {
                printf("\n[ERRO] A conta com o codigo '%s' ja existe!\n", codigo_subconta);
                Esperar(2.5);
                continue;
            }

            char codigo_pai[64];
            strcpy(codigo_pai, codigo_subconta);
            char *ultimo_ponto = strrchr(codigo_pai, '.');

            if (ultimo_ponto == NULL) {
                printf("\n[ERRO] Formato invalido! Use pontos para hierarquia (ex: %d.1).\n", opcao_selecionada);
                Esperar(2.5);
                continue;
            }
            *ultimo_ponto = '\0';

            Conta *pai = Buscar_Conta(contas, quantidade_contas, codigo_pai);
            if (pai == NULL) {
                printf("\n[ERRO] O pai '%s' nao existe! Crie-o primeiro.\n", codigo_pai);
                Esperar(2.5);
                continue;
            }

            char nome_subconta[100];
            printf("Informe o nome da nova conta: ");
            scanf(" %[^\n]", nome_subconta);
            Limpar_Buffer();

            int opcao_tipo_conta;
            printf("\nQual o tipo da conta?\n");
            printf("[1] Sem Valor (Apenas agrupa subcontas)\n");
            printf("[2] Com Valor (Recebe lancamentos diretos)\n");
            printf("Escolha: ");
            scanf("%d", &opcao_tipo_conta);
            Limpar_Buffer();

            while (opcao_tipo_conta < 1 || opcao_tipo_conta > 2) {
                printf("Opcao invalida! Digite 1 ou 2: ");
                scanf("%d", &opcao_tipo_conta);
                Limpar_Buffer();
            }

            Tipo_Conta tipo_conta = (opcao_tipo_conta == 2) ? COM_VALOR : SEM_VALOR;

            Conta *nova_conta = Alocar_Conta(codigo_subconta, nome_subconta, tipo_conta);
            if (nova_conta != NULL) {
                Adicionar_Conta_Filha(pai, nova_conta);
                printf("\n[SUCESSO] Conta '%s - %s' adicionada sob o pai '%s'!\n",
                       nova_conta->codigo_hierarquico, nova_conta->nome, pai->nome);
            } else {
                printf("\n[ERRO] Falha ao alocar memoria.\n");
            }
            Esperar(2.0);
        } else {
            printf("\nOpcao invalida!\n");
            Esperar(1.5);
        }
    }
}


int Salvar_Lancamento(Lancamento **lancamentos, int *quantidade, int *capacidade, const char *data_hora,
                      const char *descricao, Partida *partidas, int quantidade_partidas) {
    if (*quantidade == *capacidade) {
        int nova_capacidade = (*capacidade == 0) ? 4 : (*capacidade) * 2;
        Lancamento *ponteiro_temporario = (Lancamento *) realloc(*lancamentos, nova_capacidade * sizeof(Lancamento));
        if (ponteiro_temporario == NULL) return 0;
        *lancamentos = ponteiro_temporario;
        *capacidade = nova_capacidade;
    }

    int indice_novo = *quantidade;
    (*lancamentos)[indice_novo].identificador = indice_novo + 1;
    strcpy((*lancamentos)[indice_novo].data_hora, data_hora);
    (*lancamentos)[indice_novo].descricao = strdup(descricao);
    (*lancamentos)[indice_novo].partidas = partidas;
    (*lancamentos)[indice_novo].quantidade_partidas = quantidade_partidas;
    (*quantidade)++;

    return 1;
}


void Listar_Lancamentos(const Lancamento *lancamentos, int quantidade) {
    Limpar_Tela();
    printf("================ HISTORICO DE LANCAMENTOS ================\n\n");

    if (quantidade == 0) {
        printf("Nenhum lancamento registrado ate o momento.\n");
    } else {
        for (int i = 0; i < quantidade; i++) {
            printf("ID: %d | Data: %s\n", lancamentos[i].identificador, lancamentos[i].data_hora);
            printf("Descricao: %s\n", lancamentos[i].descricao);
            printf("Partidas:\n");
            for (int j = 0; j < lancamentos[i].quantidade_partidas; j++) {
                printf("  - Conta: %s | Tipo: %s | Valor: R$ %.2f\n",
                       lancamentos[i].partidas[j].codigo_conta,
                       lancamentos[i].partidas[j].tipo == DEBITO ? "DEBITO" : "CREDITO",
                       lancamentos[i].partidas[j].valor_centavos / 100.0);
            }
            printf("----------------------------------------------------------\n");
        }
    }

    printf("\nDigite [0] e pressione Enter para voltar: ");
    int voltar = 1;
    while (voltar != 0) {
        if (scanf("%d", &voltar) != 1) voltar = 0;
        Limpar_Buffer();
    }
}


int Ler_Uma_Partida(Conta *contas, int quantidade_contas, Partida *partida_destino) {
    char codigo_conta[64];
    printf("Codigo da conta [0 para cancelar]: ");
    scanf(" %63s", codigo_conta);
    Limpar_Buffer();

    if (strcmp(codigo_conta, "0") == 0) return 0;

    Conta *conta_encontrada = Buscar_Conta(contas, quantidade_contas, codigo_conta);
    if (conta_encontrada == NULL) {
        printf("Conta com o codigo '%s' nao encontrada!\n", codigo_conta);
        return -1;
    }

    if (conta_encontrada->tipo == SEM_VALOR) {
        printf("Esta conta apenas agrupa subcontas e nao aceita lancamentos!\n");
        return -1;
    }

    int opcao_tipo_partida;
    printf("Tipo [1 para Debito | 2 para Credito]: ");
    scanf("%d", &opcao_tipo_partida);
    Limpar_Buffer();

    while (opcao_tipo_partida != 1 && opcao_tipo_partida != 2) {
        printf("Opcao invalida. Digite 1 para Debito ou 2 para Credito: ");
        scanf("%d", &opcao_tipo_partida);
        Limpar_Buffer();
    }

    unsigned long long centavos = 0;
    while (!Ler_Valor_Centavos(&centavos) || centavos == 0) {
        printf("Valor invalido! O valor deve ser maior que zero.\n");
    }

    strcpy(partida_destino->codigo_conta, codigo_conta);
    partida_destino->valor_centavos = centavos;
    partida_destino->tipo = (opcao_tipo_partida == 1) ? DEBITO : CREDITO;

    return 1;
}


Partida *Coletar_Partidas(Conta *contas, int quantidade_contas, int *quantidade_final) {
    int quantidade_partidas = 0;
    int capacidade_partidas = 0;
    Partida *partidas_temporarias = NULL;
    int adicionar_mais = 1;

    while (adicionar_mais) {
        printf("\n--- Partida %d ---\n", quantidade_partidas + 1);

        if (quantidade_partidas == capacidade_partidas) {
            capacidade_partidas = (capacidade_partidas == 0) ? 2 : capacidade_partidas * 2;
            Partida *ponteiro_temporario = (Partida *) realloc(partidas_temporarias,
                                                               capacidade_partidas * sizeof(Partida));
            if (ponteiro_temporario == NULL) {
                printf("Falha ao alocar memoria para partidas!\n");
                free(partidas_temporarias);
                *quantidade_final = 0;
                return NULL;
            }
            partidas_temporarias = ponteiro_temporario;
        }

        int resultado_leitura = Ler_Uma_Partida(contas, quantidade_contas,
                                                &partidas_temporarias[quantidade_partidas]);

        if (resultado_leitura == 1) {
            quantidade_partidas++;
            if (quantidade_partidas >= 2) {
                printf("\nDeseja adicionar outra partida? (1 para Sim | 0 para Nao): ");
                scanf("%d", &adicionar_mais);
                Limpar_Buffer();
            }
        } else if (resultado_leitura == 0) {
            printf("\nOperacao cancelada.\n");
            free(partidas_temporarias);
            *quantidade_final = 0;
            return NULL;
        } else {
            int tentar_novamente = 1;
            printf("\nDeseja tentar digitar esta partida novamente? (1 para Sim | 0 para Nao): ");
            scanf("%d", &tentar_novamente);
            Limpar_Buffer();

            if (tentar_novamente == 0) {
                free(partidas_temporarias);
                *quantidade_final = 0;
                return NULL;
            }
        }
    }

    *quantidade_final = quantidade_partidas;
    return partidas_temporarias;
}


void Registrar_Lancamentos(Conta *contas, int quantidade_contas, Lancamento **lancamentos, int *quantidade,
                           int *capacidade) {
    Limpar_Tela();
    printf("================ REGISTRO DE LANCAMENTO ================\n\n");

    char data_hora[20];
    Obter_Data_Hora_Atual(data_hora, sizeof(data_hora));
    printf("Data e Horario: %s\n\n", data_hora);

    char descricao[100];
    printf("Informe a descricao do lancamento [0 para cancelar]: ");
    if (scanf(" %[^\n]", descricao) != 1) {
        Limpar_Buffer();
        return;
    }
    Limpar_Buffer();

    if (strcmp(descricao, "0") == 0) {
        printf("\nOperacao cancelada. Voltando...\n");
        Esperar(1.0);
        return;
    }

    int quantidade_partidas = 0;
    Partida *partidas_temporarias = Coletar_Partidas(contas, quantidade_contas, &quantidade_partidas);

    if (partidas_temporarias == NULL || quantidade_partidas == 0) {
        printf("\nNenhuma partida registrada. Lancamento cancelado.\n");
        Esperar(2.0);
        return;
    }

    if (!Regra_Ouro(partidas_temporarias, quantidade_partidas)) {
        printf("\nOperacao cancelada por violacao da Regra de Ouro.\n");
        free(partidas_temporarias);
        Esperar(3.0);
        return;
    }

    if (Salvar_Lancamento(lancamentos, quantidade, capacidade, data_hora, descricao, partidas_temporarias,
                          quantidade_partidas)) {
        Atualizar_Saldos_Lancamento(contas, quantidade_contas, partidas_temporarias, quantidade_partidas);
        printf("\nLancamento registrado com sucesso em %s!\n", data_hora);
    } else {
        printf("\nFalha de memoria ao guardar o lancamento.\n");
        free(partidas_temporarias);
    }

    Esperar(2.0);
}


void Exibir_Saldo(Conta *contas, int quantidade_contas) {
    int opcao_selecionada = CONTINUAR;
    while (opcao_selecionada != SAIR) {
        Limpar_Tela();
        printf("================ CONSULTA DE SALDOS ================\n\n");
        printf("[1] Ativo\n");
        printf("[2] Passivo\n");
        printf("[3] Receita\n");
        printf("[4] Despesa\n");
        printf("[5] Patrimonio Liquido\n");
        printf("[6] Buscar Conta por Codigo Especifico (ex: 1.1.1)\n");
        printf("[7] Saldo Geral de Todas as Categorias\n\n");
        printf("[0] Voltar para o menu principal\n\n");
        printf("Opcao: ");

        if (scanf("%d", &opcao_selecionada) != 1) {
            Limpar_Buffer();
            continue;
        }
        Limpar_Buffer();

        if (opcao_selecionada == 0) return;

        if (opcao_selecionada >= 1 && opcao_selecionada <= 5) {
            Limpar_Tela();
            printf("================ SALDO: %s ================\n\n", contas[opcao_selecionada - 1].nome);
            Exibir_Contas_Hierarquia(&contas[opcao_selecionada - 1], 0);
        } else if (opcao_selecionada == 6) {
            Limpar_Tela();
            char codigo_busca[64];
            printf("Digite o codigo hierarquico da conta: ");
            scanf(" %63s", codigo_busca);
            Limpar_Buffer();

            Conta *encontrada = Buscar_Conta(contas, quantidade_contas, codigo_busca);
            if (encontrada != NULL) {
                printf("\n================ SALDO ENCONTRADO ================\n\n");
                Exibir_Contas_Hierarquia(encontrada, 0);
            } else {
                printf("\nConta com o codigo '%s' nao encontrada!\n", codigo_busca);
            }
        } else if (opcao_selecionada == 7) {
            Limpar_Tela();
            printf("================ SALDO GERAL DE CONTAS ================\n\n");

            long long saldo_geral_centavos = 0;
            for (int i = 0; i < quantidade_contas; i++) {
                Exibir_Contas_Hierarquia(&contas[i], 0);
                saldo_geral_centavos += Calcular_Saldo_Centavos(&contas[i]);
            }

            printf("\n========================================\n");
            printf("SALDO GERAL ACUMULADO: R$ %.2f\n", saldo_geral_centavos / 100.0);
            printf("========================================\n");
        } else {
            printf("\nOpcao invalida!\n");
            Esperar(1.5);
            continue;
        }

        printf("\nDigite [0] e pressione Enter para voltar: ");
        int opcao_voltar = 1;
        while (opcao_voltar != 0) {
            if (scanf("%d", &opcao_voltar) != 1) opcao_voltar = 0;
            Limpar_Buffer();
        }
    }
}


void Liberar_Contas(Conta *conta, int eh_conta_raiz) {
    if (conta == NULL) return;

    for (int indice = 0; indice < conta->quantidade_filhas; indice++)
        Liberar_Contas(conta->contas_filhas[indice], 0);

    if (conta->contas_filhas != NULL)
        free(conta->contas_filhas);

    if (!eh_conta_raiz) {
        free(conta->nome);
        free(conta->codigo_hierarquico);
        free(conta);
    }
}


void Liberar_Lancamentos(Lancamento *lancamentos, int quantidade) {
    if (lancamentos == NULL) return;
    for (int indice = 0; indice < quantidade; indice++) {
        free(lancamentos[indice].partidas);
        free(lancamentos[indice].descricao);
    }
    free(lancamentos);
}


int Menu(Conta *contas, Lancamento **lancamentos, int *quantidade, int *capacidade) {
    Limpar_Tela();
    printf("--------------------- MENU MINUS ---------------------\n");
    printf("[1] Criar contas\n");
    printf("[2] Registrar lancamentos\n");
    printf("[3] Listar lancamentos\n");
    printf("[4] Exibir saldo\n\n");
    printf("[0] Desligar o MINUS\n\n");
    printf("Opcao: ");

    char opcao_menu;
    if (scanf(" %c", &opcao_menu) != 1) {
        Limpar_Buffer();
        return CONTINUAR;
    }
    Limpar_Buffer();

    if (opcao_menu == '1') {
        Criar_Conta(contas, 5);
    } else if (opcao_menu == '2') {
        Registrar_Lancamentos(contas, 5, lancamentos, quantidade, capacidade);
    } else if (opcao_menu == '3') {
        Listar_Lancamentos(*lancamentos, *quantidade);
    } else if (opcao_menu == '4') {
        Exibir_Saldo(contas, 5);
    } else if (opcao_menu == '0') {
        printf("\nSaindo...\n");
        Esperar(1.0);
        return SAIR;
    } else {
        printf("Digito invalido! Por favor selecione uma das opcoes acima.\n");
        Esperar(2.0);
    }
    return CONTINUAR;
}


int main() {
    Conta contas_principais[5] = {
        {0, NULL, SEM_VALOR, 0, 0, "Ativo", "1"},
        {0, NULL, SEM_VALOR, 0, 0, "Passivo", "2"},
        {0, NULL, SEM_VALOR, 0, 0, "Receita", "3"},
        {0, NULL, SEM_VALOR, 0, 0, "Despesa", "4"},
        {0, NULL, SEM_VALOR, 0, 0, "Patrimonio Liquido", "5"}
    };

    Lancamento *todos_lancamentos = NULL;
    int quantidade_lancamentos = 0;
    int capacidade_lancamentos = 0;

    int programa_rodando = CONTINUAR;
    while (programa_rodando) {
        programa_rodando = Menu(contas_principais, &todos_lancamentos, &quantidade_lancamentos,
                                &capacidade_lancamentos);
    }

    for (int indice = 0; indice < 5; indice++)
        Liberar_Contas(&contas_principais[indice], 1);

    Liberar_Lancamentos(todos_lancamentos, quantidade_lancamentos);

    return 0;
}
