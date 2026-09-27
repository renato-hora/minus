#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum { SAIR, CONTINUAR } Estado;

typedef enum {
    SEM_VALOR,
    COM_VALOR
} TipoConta;

typedef struct Conta {
    double valor;
    struct Conta **contas_filhas;
    TipoConta tipo;
    int qtd_filhas;
    int capacidade;
    int profundidade;
    char *nome;
} Conta;

void LimparTela() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
    printf("\033[H\033[2J"); // Garante a limpeza na janela emulada do CLion
    fflush(stdout);
}

void CriarConta(Conta *contas, int n) {
    printf("\nPrepare-se para criar a(s) sua(s) conta(s)!\n\n");
    int r = -1;
    while (r != 0) {
        LimparTela();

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
            return;
        }

        if (r >= 1 && r <= n) {
            printf("\nOpcao selecionada: %s \n", contas[r - 1].nome);
        } else {
            printf(
                "Digito da entrada invalido, se pretende retomar, digite adequadamente, ou se deseja voltar para o menu, digite [0]\n\n");
        }
    }
}

void RegistrarLancamentos(Conta *contas, int n) {
    int r = -1;
    while (r != 0) {
        LimparTela();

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
            return;
        }

        if (r >= 1 && r <= n) {
            printf("\nOpcao selecionada: %s \n", contas[r - 1].nome);
        } else {
            printf(
                "Digito da entrada invalido, se pretende retomar, digite adequadamente, ou se deseja voltar para o menu, digite [0]\n\n");
        }
    }
}

void ExibirSaldo(Conta *contas, int n) {
    int r = -1;
    while (r != 0) {
        LimparTela();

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
            return;
        }

        if (r >= 1 && r <= n) {
            printf("\nOpcao selecionada: %s \n", contas[r - 1].nome);
        } else {
            printf(
                "Digito da entrada invalido, se pretende retomar, digite adequadamente, ou se deseja voltar para o menu, digite [0]\n\n");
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
        CriarConta(contas, 5);
    } else if (r == '2') {
        RegistrarLancamentos(contas, 5);
    } else if (r == '3') {
        ExibirSaldo(contas, 5);
    } else if (r == '9') {
        return SAIR;
    }
    return CONTINUAR;
}

int main() {
    Conta todas[5] = {
        {0.0, NULL, SEM_VALOR, 0, 0, 0, "Ativo"},
        {0.0, NULL, SEM_VALOR, 0, 0, 0, "Passivo"},
        {0.0, NULL, SEM_VALOR, 0, 0, 0, "Receita"},
        {0.0, NULL, SEM_VALOR, 0, 0, 0, "Despesa"},
        {0.0, NULL, SEM_VALOR, 0, 0, 0, "Patrimonio liquido"}
    };

    printf("---------- Bem vindo ao MINUS ----------\n\n");

    int rodando = 1;
    while (rodando) {
        rodando = Menu(todas);
    }

    return 0;
}
