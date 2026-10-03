#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef enum { SAIR, CONTINUAR } Estado_Programa;

typedef enum { SEM_VALOR, COM_VALOR } Tipo_Conta;

typedef enum { DEBITO, CREDITO } Tipo_Partida;


typedef struct Conta {
    double valor;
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


Conta *Buscar_Conta(Conta *contas, int quantidade_contas, const char *codigo_hierarquico);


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


int Regra_Ouro(const Partida *partidas, int quantidade_partidas) {
    unsigned long long total_debito = 0;
    unsigned long long total_credito = 0;

    for (int indice = 0; indice < quantidade_partidas; indice++) {
        if (partidas[indice].tipo == DEBITO) {
            total_debito += partidas[indice].valor_centavos;
        } else {
            total_credito += partidas[indice].valor_centavos;
        }
    }
    return total_debito == total_credito;
}


void Atualizar_Saldos_Lancamento(Conta *contas, int quantidade_contas, const Partida *partidas,
                                 int quantidade_partidas) {
    for (int indice = 0; indice < quantidade_partidas; indice++) {
        Conta *conta_encontrada = Buscar_Conta(contas, quantidade_contas, partidas[indice].codigo_conta);
        if (conta_encontrada == NULL) continue;

        char categoria_raiz = conta_encontrada->codigo_hierarquico[0];

        if (categoria_raiz == '1' || categoria_raiz == '4') {
            if (partidas[indice].tipo == DEBITO)
                conta_encontrada->valor += (partidas[indice].valor_centavos / 100.0);
            else
                conta_encontrada->valor -= (partidas[indice].valor_centavos / 100.0);
        } else {
            if (partidas[indice].tipo == CREDITO)
                conta_encontrada->valor += (partidas[indice].valor_centavos / 100.0);
            else
                conta_encontrada->valor -= (partidas[indice].valor_centavos / 100.0);
        }
    }
}


long long Negativo(long long numero) {
    return -numero;
}


double Calcular_Saldo(const Conta *conta) {
    if (conta == NULL) return 0.0;

    long long valor_centavos = (long long) (conta->valor * 100.0 + (conta->valor >= 0 ? 0.5 : -0.5));

    if (conta->codigo_hierarquico != NULL && conta->codigo_hierarquico[0] == '4') {
        valor_centavos = Negativo(valor_centavos);
    }

    double total = (double) valor_centavos / 100.0;

    for (int indice = 0; indice < conta->quantidade_filhas; indice++) {
        total += Calcular_Saldo(conta->contas_filhas[indice]);
    }

    return total;
}


void Exibir_Contas_Hierarquia(const Conta *conta, int nivel_hierarquia) {
    if (conta == NULL) return;

    for (int indice = 0; indice < nivel_hierarquia; indice++) {
        printf("   ");
    }
    double saldo_total = Calcular_Saldo(conta);
    printf("%s - %s: %.2f\n", conta->codigo_hierarquico, conta->nome, saldo_total);

    for (int indice = 0; indice < conta->quantidade_filhas; indice++) {
        Exibir_Contas_Hierarquia(conta->contas_filhas[indice], nivel_hierarquia + 1);
    }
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


int Salvar_Lancamento(Lancamento **lancamentos, int *quantidade, int *capacidade, const char *data_hora,
                      const char *descricao, Partida *partidas, int quantidade_partidas) {
    if (*quantidade == *capacidade) {
        int nova_capacidade;
        if (*capacidade == 0) {
            nova_capacidade = 4;
        } else {
            nova_capacidade = (*capacidade) * 2;
        }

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
        scanf("%d", &voltar);
        Limpar_Buffer();
    }
}


int Ler_Uma_Partida(Conta *contas, int quantidade_contas, Partida *partida_destino) {
    char codigo_conta[64];
    printf("Codigo da conta [0 para cancelar]: ");
    scanf(" %s", codigo_conta);
    Limpar_Buffer();

    if (strcmp(codigo_conta, "0") == 0) {
        return 0;
    }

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

    double valor_digitado;
    printf("Valor (R$): ");
    scanf("%lf", &valor_digitado);
    Limpar_Buffer();

    while (valor_digitado <= 0) {
        printf("O valor deve ser maior que zero: ");
        scanf("%lf", &valor_digitado);
        Limpar_Buffer();
    }

    strcpy(partida_destino->codigo_conta, codigo_conta);
    partida_destino->valor_centavos = (unsigned long long) (valor_digitado * 100.0 + 0.5);

    if (opcao_tipo_partida == 1) {
        partida_destino->tipo = DEBITO;
    } else {
        partida_destino->tipo = CREDITO;
    }

    return 1;
}


Partida *Coletar_Partidas(Conta *contas, int quantidade_contas, int opcao_categoria, int *quantidade_final) {
    int quantidade_partidas = 0;
    int capacidade_partidas = 0;
    Partida *partidas_temporarias = NULL;
    int adicionar_mais = 1;

    while (adicionar_mais) {
        printf("\n--- Partida %d ---\n", quantidade_partidas + 1);

        if (quantidade_partidas == capacidade_partidas) {
            if (capacidade_partidas == 0) {
                capacidade_partidas = 2;
            } else {
                capacidade_partidas = capacidade_partidas * 2;
            }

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
                printf("\nDeseja adicionar outra partida? 1 para Sim | 0 para Nao: ");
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
            printf("\nDeseja tentar digitar esta partida novamente? 1 para Sim | 0 para Nao: ");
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

Conta *Alocar_Conta(const char *codigo_hierarquico, const char *nome, Tipo_Conta tipo) {
    Conta *nova_conta = (Conta *) malloc(sizeof(Conta));
    if (nova_conta == NULL) return NULL;

    nova_conta->valor = 0.0;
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
        int capacidade_nova;
        if (pai->capacidade == 0) {
            capacidade_nova = 2;
        } else {
            capacidade_nova = pai->capacidade * 2;
        }

        Conta **ponteiro_temporario = (Conta **) realloc(pai->contas_filhas, capacidade_nova * sizeof(Conta *));
        if (ponteiro_temporario == NULL) return;
        pai->contas_filhas = ponteiro_temporario;
        pai->capacidade = capacidade_nova;
    }
    pai->contas_filhas[pai->quantidade_filhas] = filha;
    pai->quantidade_filhas++;
}


void Criar_Conta(Conta *contas, int quantidade_contas) {
    printf("\nPrepare-se para criar a(s) sua(s) conta(s)!\n\n");
    int opcao_selecionada = CONTINUAR;
    while (opcao_selecionada != SAIR) {
        Limpar_Tela();
        printf("Entrando na criacao de contas...");
        Esperar(1.5);
        Limpar_Tela();

        printf("Principais contas:\n");
        printf("[1] Ativo\n");
        printf("[2] Passivo\n");
        printf("[3] Receita\n");
        printf("[4] Despesa\n");
        printf("[5] Patrimonio liquido\n");
        printf("\n");
        printf("[0] para voltar para o menu\n\n");

        scanf("%d", &opcao_selecionada);
        Limpar_Buffer();

        if (opcao_selecionada == 0) {
            Limpar_Tela();
            printf("Voltando...");
            Esperar(1.5);
            return;
        }

        if (opcao_selecionada >= 1 && opcao_selecionada <= quantidade_contas) {
            printf("\nOpcao selecionada: %s \n", contas[opcao_selecionada - 1].nome);
            Esperar(1.0);

            printf("\n--- Criar nova subconta em '%s' ---\n", contas[opcao_selecionada - 1].nome);

            char codigo_sugerido[64];
            snprintf(codigo_sugerido, sizeof(codigo_sugerido), "%s.%d",
                     contas[opcao_selecionada - 1].codigo_hierarquico,
                     contas[opcao_selecionada - 1].quantidade_filhas + 1);

            char codigo_subconta[64];
            printf("Informe o codigo hierarquico (sugerido: %s): ", codigo_sugerido);
            scanf(" %s", codigo_subconta);
            Limpar_Buffer();

            if (codigo_subconta[0] - '0' != opcao_selecionada) {
                printf("\nO codigo deve comecar com %d para a categoria '%s'.\n", opcao_selecionada,
                       contas[opcao_selecionada - 1].nome);
                Esperar(3.0);
                continue;
            }

            if (Buscar_Conta(contas, quantidade_contas, codigo_subconta) != NULL) {
                printf("\nA conta com o codigo '%s' ja existe! Operacao cancelada.\n", codigo_subconta);
                Esperar(3.0);
                continue;
            }

            char codigo_pai[64];
            strcpy(codigo_pai, codigo_subconta);

            char *ultimo_ponto = strrchr(codigo_pai, '.');
            if (ultimo_ponto == NULL) {
                printf("\nFormato invalido! Use pontos para hierarquia (ex: %d.1).\n", opcao_selecionada);
                Esperar(3.0);
                continue;
            }

            *ultimo_ponto = '\0';

            Conta *pai = Buscar_Conta(contas, quantidade_contas, codigo_pai);
            if (pai == NULL) {
                printf("\nO codigo pai '%s' nao existe! Crie-o primeiro para depois criar a filha.\n",
                       codigo_pai);
                Esperar(3.0);
                continue;
            }

            const char *texto_sufixo = strrchr(codigo_subconta, '.') + 1;
            int sufixo = atoi(texto_sufixo);
            int sufixo_esperado = pai->quantidade_filhas + 1;

            if (sufixo <= 0 || sufixo > sufixo_esperado) {
                printf("\nO final do codigo ('%s') eh invalido!\n", texto_sufixo);
                printf("Para a conta pai '%s', o proximo numero sequencial deve ser '%d'.\n",
                       pai->codigo_hierarquico, sufixo_esperado);
                Esperar(3.5);
                continue;
            }

            char nome_subconta[100];
            printf("Informe o nome da nova conta: ");
            scanf(" %[^\n]", nome_subconta);
            Limpar_Buffer();

            int opcao_tipo_conta;
            printf(
                "Qual o tipo da conta?\n[1] Sem Valor (Apenas agrupa subcontas)\n[2] Com Valor (Recebe valores/lancamentos)\nEscolha: ");
            scanf("%d", &opcao_tipo_conta);
            Limpar_Buffer();

            while (opcao_tipo_conta < 1 || opcao_tipo_conta > 2) {
                printf("\nEntrada invalida para o tipo de conta\n");
                printf("\nTente novamente...\n\n");
                Esperar(2.0);

                printf(
                    "Qual o tipo da conta?\n[1] Sem Valor (Apenas agrupa subcontas)\n[2] Com Valor (Recebe valores/lancamentos)\nEscolha: ");
                scanf("%d", &opcao_tipo_conta);
                Limpar_Buffer();
            }

            Tipo_Conta tipo_conta;
            if (opcao_tipo_conta == 2) {
                tipo_conta = COM_VALOR;
            } else {
                tipo_conta = SEM_VALOR;
            }

            Conta *nova_conta = Alocar_Conta(codigo_subconta, nome_subconta, tipo_conta);
            if (nova_conta != NULL) {
                Adicionar_Conta_Filha(pai, nova_conta);
                printf("\nConta '%s - %s' adicionada com sucesso sob o pai '%s'!\n",
                       nova_conta->codigo_hierarquico, nova_conta->nome, pai->nome);
            } else {
                printf("\nFalha ao alocar memoria para a nova conta!\n");
            }

            Esperar(2.0);
        } else {
            printf(
                "Digito da entrada invalido, se pretende retomar, digite adequadamente, ou se deseja voltar para o menu, digite [0]\n\n");
            Esperar(1.5);
        }
    }
}


void Registrar_Lancamentos(Conta *contas, int quantidade_contas, Lancamento **lancamentos, int *quantidade,
                            int *capacidade) {
    int opcao_selecionada = CONTINUAR;
    while (opcao_selecionada != SAIR) {
        Limpar_Tela();
        printf("Entrando em registro de lancamento...");
        Esperar(1.5);
        Limpar_Tela();

        printf("\nEm qual conta quer fazer o seu lancamento?\n\n");
        printf("[1] Ativo\n");
        printf("[2] Passivo\n");
        printf("[3] Receita\n");
        printf("[4] Despesa\n");
        printf("[5] Patrimonio liquido\n");
        printf("\n");
        printf("[0] para voltar para o menu\n\n");

        scanf("%d", &opcao_selecionada);
        Limpar_Buffer();

        if (opcao_selecionada == 0) {
            Limpar_Tela();
            printf("Voltando...");
            Esperar(1.5);
            return;
        }

        if (opcao_selecionada >= 1 && opcao_selecionada <= 5 && opcao_selecionada <= quantidade_contas) {
            Limpar_Tela();
            printf("\nOpcao selecionada: %s \n", contas[opcao_selecionada - 1].nome);
            Esperar(1.0);

            Limpar_Tela();
            printf("================ REGISTRO DE LANCAMENTO ================\n\n");

            char data_hora[20];
            Obter_Data_Hora_Atual(data_hora, sizeof(data_hora));

            printf("Data e Horario do Registro: %s\n\n", data_hora);

            char descricao[100];
            printf("Informe a descricao [0 caso queira cancelar]: ");
            scanf(" %[^\n]", descricao);
            Limpar_Buffer();

            if (strcmp(descricao, "0") == 0) continue;

            int quantidade_partidas = 0;
            Partida *partidas_temporarias = Coletar_Partidas(contas, quantidade_contas, opcao_selecionada,
                                                             &quantidade_partidas);
            if (partidas_temporarias == NULL || quantidade_partidas == 0) continue;

            if (!Regra_Ouro(partidas_temporarias, quantidade_partidas)) {
                printf("\nLancamento desbalanceado! A soma dos debitos difere dos creditos.\n");
                printf("Operacao cancelada.\n");
                free(partidas_temporarias);
                Esperar(3.0);
                continue;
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
        } else {
            printf(
                "Digito da entrada invalido, se pretende retomar, digite adequadamente, ou se deseja voltar para o menu, digite [0]\n\n");
            Esperar(1.5);
        }
    }
}

void Exibir_Saldo(Conta *contas, int quantidade_contas) {
    int opcao_selecionada = CONTINUAR;
    while (opcao_selecionada != SAIR) {
        Limpar_Tela();
        printf("Entrando em Exibir saldo...");
        Esperar(1.5);
        Limpar_Tela();

        printf("\nQuer ver o saldo de qual conta?\n\n");
        printf("[1] Ativo\n");
        printf("[2] Passivo\n");
        printf("[3] Receita\n");
        printf("[4] Despesa\n");
        printf("[5] Patrimonio liquido\n");
        printf("[6] Saldo Geral\n");
        printf("\n");
        printf("[0] para voltar para o menu\n\n");

        scanf("%d", &opcao_selecionada);
        Limpar_Buffer();

        if (opcao_selecionada == 0) {
            Limpar_Tela();
            printf("Voltando...");
            Esperar(1.5);
            return;
        }

        if (opcao_selecionada >= 1 && opcao_selecionada <= quantidade_contas) {
            Limpar_Tela();
            printf("\nOpcao selecionada: %s \n\n", contas[opcao_selecionada - 1].nome);
            printf("================ SALDOS ================\n\n");

            Exibir_Contas_Hierarquia(&contas[opcao_selecionada - 1], 0);

            int opcao_voltar = CONTINUAR;
            printf("\n========================================\n");
            printf("Digite [0] e pressione Enter para voltar: ");

            while (opcao_voltar != SAIR) {
                scanf("%d", &opcao_voltar);
                Limpar_Buffer();
            }
        } else if (opcao_selecionada == 6) {
            Limpar_Tela();
            printf("\nOpcao selecionada: TODAS AS CONTAS\n\n");
            printf("================ SALDOS ================\n\n");

            double saldo_geral = 0.0;
            for (int i = 0; i < quantidade_contas; i++) {
                Exibir_Contas_Hierarquia(&contas[i], 0);
                saldo_geral += Calcular_Saldo(&contas[i]);
            }

            printf("\n========================================\n");
            printf("SALDO GERAL: R$ %.2f\n", saldo_geral);
            printf("========================================\n");

            int opcao_voltar = CONTINUAR;
            printf("Digite [0] e pressione Enter para voltar: ");

            while (opcao_voltar != SAIR) {
                scanf("%d", &opcao_voltar);
                Limpar_Buffer();
            }
        } else {
            printf(
                "Digito da entrada invalido, se pretende retomar, digite adequadamente, ou se deseja voltar para o menu, digite [0]\n\n");
            Esperar(1.5);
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
    printf("--------------------- MENU ---------------------\n");
    printf("[1] Criar contas\n");
    printf("[2] Registrar lancamentos\n");
    printf("[3] Listar lancamentos\n"); 
    printf("[4] Exibir saldo\n\n");
    printf("[0] Desligar o MINUS\n");

    char opcao_menu;
    scanf(" %c", &opcao_menu);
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
        Esperar(1.5);
        return SAIR;
    } else {
        printf("Digito invalido, por favor selecione uma das opcoes acima");
        Esperar(3);
    }
    Limpar_Tela();
    return CONTINUAR;
}


int main() {
    Conta contas_principais[5] = {
        {0.0, NULL, SEM_VALOR, 0, 0, "Ativo", "1"},
        {0.0, NULL, SEM_VALOR, 0, 0, "Passivo", "2"},
        {0.0, NULL, SEM_VALOR, 0, 0, "Receita", "3"},
        {0.0, NULL, SEM_VALOR, 0, 0, "Despesa", "4"},
        {0.0, NULL, SEM_VALOR, 0, 0, "Patrimonio liquido", "5"}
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
