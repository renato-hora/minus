#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "ordenacao.h"

int Ordenacao_Comparar_Contas(const void *a, const void *b) {
    Conta *conta_a = *(Conta **) a;
    Conta *conta_b = *(Conta **) b;
    const char *cod_a = Conta_Obter_Codigo(conta_a);
    const char *cod_b = Conta_Obter_Codigo(conta_b);
    char *fim_a;
    char *fim_b;

    while (*cod_a != '\0' && *cod_b != '\0') {
        long num_a = strtol(cod_a, &fim_a, 10);
        long num_b = strtol(cod_b, &fim_b, 10);

        if (fim_a == cod_a || fim_b == cod_b)
            return strcmp(cod_a, cod_b);

        if (num_a < num_b)
            return -1;
        if (num_a > num_b)
            return 1;

        cod_a = fim_a;
        cod_b = fim_b;

        if (*cod_a == '.') cod_a++;
        if (*cod_b == '.') cod_b++;
    }

    if (*cod_a == '\0' && *cod_b == '\0') return 0;
    if (*cod_a == '\0') return -1;
    return 1;
}


void Ordenacao_Exibir_Hierarquia(const Conta *conta, int nivel_hierarquia) {
    if (conta == NULL)
        return;

    for (int i = 0; i < nivel_hierarquia; i++) printf("   ");
    printf("%s - %s: R$ %.2f\n", Conta_Obter_Codigo(conta), Conta_Obter_Nome(conta),
           Conta_Calcular_Saldo_Centavos(conta) / 100.0);

    int n = Conta_Obter_Quantidade_Filhas(conta);
    if (n == 0) return;

    Conta **filhas = (Conta **) malloc(n * sizeof(Conta *));
    if (filhas == NULL) return;

    for (int i = 0; i < n; i++) {
        filhas[i] = Conta_Obter_Filha_Indice(conta, i);
    }

    qsort(filhas, n, sizeof(Conta *), Ordenacao_Comparar_Contas);

    for (int i = 0; i < n; i++) {
        Ordenacao_Exibir_Hierarquia(filhas[i], nivel_hierarquia + 1);
    }

    free(filhas);
}
