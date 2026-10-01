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


void Exibir_Contas_Hierarquia();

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
    int r = -1;
    while (r != 0) {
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
        } else {
            printf(
                "Digito da entrada invalido, se pretende retomar, digite adequadamente, ou se deseja voltar para o menu, digite [0]\n\n");
        }
    }
}


void Registrar_Lancamentos(Conta *contas, int n) {
    int r = -1;
    while (r != 0) {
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
    int r = -1;
    while (r != 0) {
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
            printf("\nOpcao selecionada: %s \n", contas[r - 1].nome);
            Esperar(1.0);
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
    printf("[9] Desligar o MINUS\n");

    char r;
    scanf(" %c", &r);

    if (r == '1') {
        Criar_Conta(contas, 5);
    } else if (r == '2') {
        Registrar_Lancamentos(contas, 5);
    } else if (r == '3') {
        Exibir_Saldo(contas, 5);
    } else if (r == '9') {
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

    int rodando = 1;
    while (rodando) {
        rodando = Menu(todas);
    }

    return 0;
}
