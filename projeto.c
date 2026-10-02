#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>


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


typedef enum { SAIR, CONTINUAR } Estado_Programa;


typedef enum { SEM_VALOR, COM_VALOR } Tipo_Conta;


typedef enum { CATEGORIA_INVALIDA, ATIVO, PASSIVO, RECEITA, DESPESA, PATRIMONIO_LIQUIDO } Categoria_Conta;


typedef struct Conta {
    double valor;
    struct Conta **contas_filhas;
    Tipo_Conta tipo;
    int quantidade_filhas;
    int capacidade;
    char *nome;
    char *codigo_hierarquico;
} Conta;


double Calcular_Saldo(const Conta *conta) {
    if (conta == NULL) return 0.0;

    double total = conta->valor;
    for (int i = 0; i < conta->quantidade_filhas; i++) {
        total += Calcular_Saldo(conta->contas_filhas[i]);
    }
    return total;
}


void Exibir_Contas_Hierarquia(const Conta *conta, int nivel) {
    if (conta == NULL) return;

    for (int i = 0; i < nivel; i++) {
        printf("   ");
    }
    double saldo_total = Calcular_Saldo(conta);
    printf("%s - %s: %.2f\n", conta->codigo_hierarquico, conta->nome, saldo_total);

    for (int i = 0; i < conta->quantidade_filhas; i++) {
        Exibir_Contas_Hierarquia(conta->contas_filhas[i], nivel + 1);
    }
}


int Existe_Codigo(const Conta *contas, int n, const char *codigo) {
    if (contas == NULL || codigo == NULL) return 0;

    int capacidade_pilha = 100;
    int topo = 0;
    const Conta **pilha = (const Conta **) malloc(capacidade_pilha * sizeof(const Conta *));
    if (pilha == NULL) return 0;

    for (int i = 0; i < n; i++) {
        pilha[topo++] = &contas[i];
    }

    int encontrado = 0;

    while (topo > 0) {
        const Conta *atual = pilha[--topo];

        if (atual->codigo_hierarquico && strcmp(atual->codigo_hierarquico, codigo) == 0) {
            encontrado = 1;
            break;
        }

        for (int i = 0; i < atual->quantidade_filhas; i++) {
            if (atual->contas_filhas[i] != NULL) {
                if (topo >= capacidade_pilha) {
                    capacidade_pilha *= 2;
                    const Conta **temp = (const Conta **) realloc(pilha, capacidade_pilha * sizeof(const Conta *));
                    if (temp == NULL) {
                        free(pilha);
                        return 0;
                    }
                    pilha = temp;
                }
                pilha[topo++] = atual->contas_filhas[i];
            }
        }
    }

    free(pilha);
    return encontrado;
}


Conta *Alocar_Conta(const char *codigo_hierarquico, const char *nome, Tipo_Conta tipo) {
    Conta *nova = (Conta *) malloc(sizeof(Conta));
    if (nova == NULL) return NULL;

    nova->valor = 0.0;
    nova->contas_filhas = NULL;
    nova->tipo = tipo;
    nova->quantidade_filhas = 0;
    nova->capacidade = 0;
    nova->nome = strdup(nome);
    nova->codigo_hierarquico = strdup(codigo_hierarquico);

    return nova;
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
        Conta **temp = (Conta **) realloc(pai->contas_filhas, capacidade_nova * sizeof(Conta *));
        if (temp == NULL) return;
        pai->contas_filhas = temp;
        pai->capacidade = capacidade_nova;
    }
    pai->contas_filhas[pai->quantidade_filhas] = filha;
    pai->quantidade_filhas++;
}


void Criar_Conta(Conta *contas, int n) {
    printf("\nPrepare-se para criar a(s) sua(s) conta(s)!\n\n");
    int r = CONTINUAR;
    while (r != SAIR) {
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

        scanf("%d", &r);

        if (r == 0) {
            Limpar_Tela();
            printf("Voltando...");
            Esperar(1.5);
            return;
        }

        if (r >= 1 && r <= n) {
            printf("\nOpcao selecionada: %s \n", contas[r - 1].nome);
            Esperar(1.0);
            char nome_sub[100];
            char cod_sub[64];
            double valor_inicial = 0.0;

            printf("\n--- Criar nova subconta em '%s' ---\n", contas[r - 1].nome);

            char cod_sugerido[64];
            snprintf(cod_sugerido, sizeof(cod_sugerido), "%s.%d", contas[r - 1].codigo_hierarquico,
                     contas[r - 1].quantidade_filhas + 1);

            printf("Informe o codigo hierarquico (sugerido: %s): ", cod_sugerido);
            scanf(" %s", cod_sub);

            if (Existe_Codigo(contas, n, cod_sub)) {
                printf("\n[ERRO] A conta com o codigo '%s' ja existe! Operacao cancelada.\n", cod_sub);
                Esperar(2.0);
                continue;
            }

            printf("Informe o nome da nova conta: ");
            scanf(" %s", nome_sub);

            printf("Informe o valor inicial da conta: ");
            if (scanf("%lf", &valor_inicial) != 1) {
                valor_inicial = 0.0;
            }

            Conta *nova_conta = Alocar_Conta(cod_sub, nome_sub, COM_VALOR);
            if (nova_conta != NULL) {
                nova_conta->valor = valor_inicial;
                Adicionar_Conta_Filha(&contas[r - 1], nova_conta);
                printf("\n[SUCESSO] Conta '%s - %s' adicionada com sucesso!\n", nova_conta->codigo_hierarquico,
                       nova_conta->nome);
            } else {
                printf("\n[ERRO] Falha ao alocar memoria para a nova conta!\n");
            }

            Esperar(2.0);
        } else {
            printf(
                "Digito da entrada invalido, se pretende retomar, digite adequadamente, ou se deseja voltar para o menu, digite [0]\n\n");
        }
    }
}


void Registrar_Lancamentos(Conta *contas, int n) {
    int r = CONTINUAR;
    while (r != SAIR) {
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

        scanf("%d", &r);

        if (r == 0) {
            Limpar_Tela();
            printf("Voltando...");
            Esperar(1.5);
            return;
        }

        if (r >= 1 && r <= n) {
            printf("\nOpcao selecionada: %s \n", contas[r - 1].nome);
            Esperar(1.0);
        } else {
            printf(
                "Digito da entrada invalido, se pretende retomar, digite adequadamente, ou se deseja voltar para o menu, digite [0]\n\n");
        }
    }
}


void Exibir_Saldo(Conta *contas, int n) {
    int r = CONTINUAR;
    while (r != SAIR) {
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
        printf("\n");
        printf("[0] para voltar para o menu\n\n");

        scanf("%d", &r);

        if (r == 0) {
            Limpar_Tela();
            printf("Voltando...");
            Esperar(1.5);
            return;
        }

        if (r >= 1 && r <= n) {
            Limpar_Tela();
            printf("\nOpcao selecionada: %s \n\n", contas[r - 1].nome);
            printf("================ SALDOS ================\n\n");

            Exibir_Contas_Hierarquia(&contas[r - 1], 0);

            int opcao_voltar = CONTINUAR;
            printf("\n========================================\n");
            printf("Digite [0] e pressione Enter para voltar: ");

            while (opcao_voltar != SAIR) {
                scanf("%d", &opcao_voltar);
            }
        } else {
            printf(
                "Digito da entrada invalido, se pretende retomar, digite adequadamente, ou se deseja voltar para o menu, digite [0]\n\n");
            Esperar(1.5);
        }
    }
}


int Menu(Conta *contas) {
    printf("--------------------- MENU ---------------------\n");
    printf("Digite os numeros de acordo com o que voce quer:\n");
    printf("[1] Criar contas\n");
    printf("[2] Registrar lancamentos\n");
    printf("[3] Exibir saldo\n\n");
    printf("[0] Desligar o MINUS\n");

    char r;
    scanf(" %c", &r);

    if (r == '1') {
        Criar_Conta(contas, 5);
    } else if (r == '2') {
        Registrar_Lancamentos(contas, 5);
    } else if (r == '3') {
        Exibir_Saldo(contas, 5);
    } else if (r == '0') {
        printf("\nSaindo...");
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
    Conta todas[5] = {
        {0.0, NULL, SEM_VALOR, 0, 0, "Ativo", "1"},
        {0.0, NULL, SEM_VALOR, 0, 0, "Passivo", "2"},
        {0.0, NULL, SEM_VALOR, 0, 0, "Receita", "3"},
        {0.0, NULL, SEM_VALOR, 0, 0, "Despesa", "4"},
        {0.0, NULL, SEM_VALOR, 0, 0, "Patrimonio liquido", "5"}
    };

    int rodando = CONTINUAR;
    while (rodando) {
        rodando = Menu(todas);
    }

    return 0;
}
