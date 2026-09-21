#include <stdio.h>
#include <stdlib.h>
#include <string.h>

    typedef enum {
        SEM_VALOR,
        COM_VALOR
    } TipoConta;

    typedef struct{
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
}

void CriarConta(Conta *contas, int n) {
    printf("\nPrepare-se para criar a(s) sua(s) conta(s)!\n\n");
    int r = 1;
    while (r != -1) {
        printf("Principais contas:\n");
        printf("[1] Ativo\n");
        printf("[2] Passivo\n");
        printf("[3] Receita\n");
        printf("[4] Despesa\n");
        printf("[5] Patrimonio liquido\n");
        printf("\n");
        printf("[0] para voltar para o menu\n\n");

        scanf("%d", &r);
        if (r < 0 || r > 5) {
            printf("Digito da entrada invalido, se pretende retomar, digite adequadamente, ou se deseja voltar para o menu, digite [0]\n\n");
        }
    }
}

void RegistrarLancamentos(Conta *contas, int n) {
    int r = 1;
    while (r != -1) {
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

        }

        if (r < 0 || r > 5) {
            printf("Digito da entrada invalido, se pretende retomar, digite adequadamente, ou se deseja voltar para o menu, digite [0]\n\n");
        }
    }
}

void ExibirSaldo(Conta *contas, int n) {
    int r = 1;
    while (r != -1) {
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
            Menu(contas);
        }

        if (r < 0 || r > 5) {
            printf("Digito da entrada invalido, se pretende retomar, digite adequadamente, ou se deseja voltar para o menu, digite [0]\n\n");
        }
    }
}

// int DescobrirMaiorProfundidade (Conta *conta, int n) {
//     int prof_maior = 1;
//     for (int i = 0; i < n; i++) {
//         if (conta[i].tipo == SEM_VALOR)
//             prof_maior += DescobrirProfundidade (conta[i].contas_filhas, conta[i].qtd_filhas) + 1;
//         else return 0;
//     }
// }

void Menu(Conta *contas) {
    printf("--------------------- MENU ---------------------\n");
    printf("Digite os numeros de acordo com o que voce quer:\n");
    printf("[1] Criar contas\n");
    printf("[2] Registrar lancamentos\n");
    printf("[3] Exibir saldo\n\n");
    printf("[9] Desligar o MINUS\n");
    char r; scanf ("%c", &r);
    if (r == '1') {
        CriarConta(contas, 5);
        LimparTela();
    }
    if (r == '2') {
        RegistrarLancamentos(contas, 5);
        LimparTela();
    }
    if (r == '3') {
        ExibirSaldo(contas, 5);
        LimparTela();
    }
}

int main() {
    Conta ativo = {
        0.0,
        NULL,
        SEM_VALOR,
        0,
        0,
        0,
        "Ativo"
    };

    Conta passivo = {
        0.0,
        NULL,
        SEM_VALOR,
        0,
        0,
        0,
        "Passivo"
    };

    Conta receita = {
        0.0,
        NULL,
        SEM_VALOR,
        0,
        0,
        0,
        "Receita"
    };

    Conta despesa = {
        0.0,
        NULL,
        SEM_VALOR,
        0,
        0,
        0,
        "Despesa"
    };

    Conta patrimonio_liquido = {
        0.0,
        NULL,
        SEM_VALOR,
        0,
        0,
        0,
        "Patrimonio liquido"
    };

    Conta todas[5] = {ativo, passivo, receita, despesa, patrimonio_liquido};
    

    printf("---------- Bem vindo ao MINUS ----------\n\n");
    Menu(todas);

    return 0;
}
