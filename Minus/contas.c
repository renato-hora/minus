#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "contas.h"
#include "interface.h"


static long long Calcular_Saldo_Centavos(const Conta *conta);

static Conta *Alocar_Conta(const char *codigo_hierarquico, const char *nome, Tipo_Conta tipo);

static void Adicionar_Conta_Filha(Conta *pai, Conta *filha);

static void Exibir_Contas_Hierarquia(const Conta *conta, int nivel_hierarquia);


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


static long long Calcular_Saldo_Centavos(const Conta *conta) {
    if (conta == NULL) return 0;

    long long total = conta->valor_centavos;
    for (int i = 0; i < conta->quantidade_filhas; i++) {
        total += Calcular_Saldo_Centavos(conta->contas_filhas[i]);
    }
    return total;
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


static Conta *Alocar_Conta(const char *codigo_hierarquico, const char *nome, Tipo_Conta tipo) {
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


static void Adicionar_Conta_Filha(Conta *pai, Conta *filha) {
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


static void Exibir_Contas_Hierarquia(const Conta *conta, int nivel_hierarquia) {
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
