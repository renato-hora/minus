#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "lancamentos.h"
#include "contas.h"
#include "interface.h"
#include "tipos.h"

static int Regra_Ouro(const Partida *partidas, int quantidade_partidas);
static int Salvar_Lancamento(Lancamento **lancamentos, int *quantidade, int *capacidade, const char *data_hora,
                      const char *descricao, Partida *partidas, int quantidade_partidas);
static int Ler_Uma_Partida(Conta *contas, int quantidade_contas, Partida *partida_destino);
static Partida *Coletar_Partidas(Conta *contas, int quantidade_contas, int *quantidade_final);

static int Regra_Ouro(const Partida *partidas, int quantidade_partidas) {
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


static int Salvar_Lancamento(Lancamento **lancamentos, int *quantidade, int *capacidade, const char *data_hora,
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


static int Ler_Uma_Partida(Conta *contas, int quantidade_contas, Partida *partida_destino) {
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


static Partida *Coletar_Partidas(Conta *contas, int quantidade_contas, int *quantidade_final) {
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


void Liberar_Lancamentos(Lancamento *lancamentos, int quantidade) {
    if (lancamentos == NULL) return;
    for (int indice = 0; indice < quantidade; indice++) {
        free(lancamentos[indice].partidas);
        free(lancamentos[indice].descricao);
    }
    free(lancamentos);
}

