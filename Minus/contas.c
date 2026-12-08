#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "contas.h"
#include "biblioteca.h"

struct Conta {
    long long valor_centavos;
    struct Conta **contas_filhas;
    int quantidade_filhas;
    int capacidade_filhas;
    Tipo_Conta tipo;
    char *codigo_hierarquico;
    char *nome;
};

Conta *Conta_Criar(const char *codigo, const char *nome, Tipo_Conta tipo) {
    if (!codigo || !nome) return NULL;
    Conta *nova = (Conta *) malloc(sizeof(struct Conta));
    if (!nova) return NULL;

    nova->codigo_hierarquico = dup_str(codigo);
    nova->nome = dup_str(nome);
    if (!nova->codigo_hierarquico || !nova->nome) {
        free(nova->codigo_hierarquico);
        free(nova->nome);
        free(nova);
        return NULL;
    }

    nova->tipo = tipo;
    nova->valor_centavos = 0;
    nova->contas_filhas = NULL;
    nova->quantidade_filhas = 0;
    nova->capacidade_filhas = 0;
    return nova;
}

void Conta_Destruir(Conta *conta) {
    if (!conta) return;
    for (int i = 0; i < conta->quantidade_filhas; i++) {
        Conta_Destruir(conta->contas_filhas[i]);
    }
    free(conta->contas_filhas);
    free(conta->nome);
    free(conta->codigo_hierarquico);
    free(conta);
}

int Conta_Adicionar_Filha(Conta *pai, Conta *filha) {
    if (!pai || !filha) return 0;
    if (pai->quantidade_filhas == pai->capacidade_filhas) {
        int nova_cap = (pai->capacidade_filhas == 0) ? 2 : pai->capacidade_filhas * 2;
        Conta **temp = (Conta **) realloc(pai->contas_filhas, nova_cap * sizeof(Conta *));
        if (!temp) return 0;
        pai->contas_filhas = temp;
        pai->capacidade_filhas = nova_cap;
    }
    pai->contas_filhas[pai->quantidade_filhas++] = filha;
    return 1;
}

Conta *Conta_Buscar_Subconta(Conta *raiz, const char *codigo_hierarquico) {
    if (!raiz || !codigo_hierarquico) return NULL;
    if (strcmp(raiz->codigo_hierarquico, codigo_hierarquico) == 0) return raiz;

    for (int i = 0; i < raiz->quantidade_filhas; i++) {
        Conta *encontrada = Conta_Buscar_Subconta(raiz->contas_filhas[i], codigo_hierarquico);
        if (encontrada) return encontrada;
    }
    return NULL;
}

long long Conta_Calcular_Saldo_Centavos(const Conta *conta) {
    if (!conta) return 0;
    long long total = conta->valor_centavos;
    for (int i = 0; i < conta->quantidade_filhas; i++) {
        total += Conta_Calcular_Saldo_Centavos(conta->contas_filhas[i]);
    }
    return total;
}

void Conta_Atualizar_Saldo(Conta *conta, long long valor_centavos, Tipo_Partida tipo) {
    if (!conta) return;
    char cat = conta->codigo_hierarquico[0];
    if (cat == '1' || cat == '4') {
        conta->valor_centavos += (tipo == DEBITO) ? valor_centavos : -valor_centavos;
    } else {
        conta->valor_centavos += (tipo == CREDITO) ? valor_centavos : -valor_centavos;
    }
}

void Conta_Exibir_Hierarquia(const Conta *conta, int nivel_hierarquia) {
    if (!conta) return;
    for (int i = 0; i < nivel_hierarquia; i++) printf("   ");
    long long saldo = Conta_Calcular_Saldo_Centavos(conta);
    printf("%s - %s: R$ %.2f\n", conta->codigo_hierarquico, conta->nome, saldo / 100.0);

    for (int i = 0; i < conta->quantidade_filhas; i++) {
        Conta_Exibir_Hierarquia(conta->contas_filhas[i], nivel_hierarquia + 1);
    }
}

const char *Conta_Obter_Codigo(const Conta *conta) { return conta ? conta->codigo_hierarquico : NULL; }
const char *Conta_Obter_Nome(const Conta *conta) { return conta ? conta->nome : NULL; }
Tipo_Conta Conta_Obter_Tipo(const Conta *conta) { return conta ? conta->tipo : SEM_VALOR; }
int Conta_Obter_Quantidade_Filhas(const Conta *conta) { return conta ? conta->quantidade_filhas : 0; }

Conta *Conta_Obter_Filha_Indice(const Conta *conta, int i) {
    return (conta && i >= 0 && i < conta->quantidade_filhas) ? conta->contas_filhas[i] : NULL;
}
