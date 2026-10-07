#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "interface.h"
#include "contas.h"
#include "lancamentos.h"
#include "tipos.h"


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


void Obter_Data_Hora_Atual(char *destino_string, size_t tamanho_maximo) {
    time_t tempo_segundos = time(NULL);
    struct tm *informacao_tempo = localtime(&tempo_segundos);
    strftime(destino_string, tamanho_maximo, "%d/%m/%Y %H:%M:%S", informacao_tempo);
}
