#include <stdlib.h>
#include <string.h>
#include "busca.h"

typedef struct No_Hash {
    Conta *conta;
    struct No_Hash *proximo;
} No_Hash;

struct Tabela_Contas {
    No_Hash **gavetas;
    int capacidade;
    int quantidade;
};

static unsigned long tabela_hash(const char *chave, int capacidade) {
    unsigned long hash = 0;
    while (*chave) {
        hash = (hash * 31) + (unsigned char) (*chave);
        chave++;
    }
    return hash % capacidade;
}


Tabela_Contas *Tabela_Contas_Criar(int capacidade) {
    if (capacidade <= 0) {
        return NULL;
    }
    Tabela_Contas *tabela = (Tabela_Contas *) malloc(sizeof(struct Tabela_Contas));
    if (tabela == NULL) {
        return NULL;
    }
    tabela->gavetas = (No_Hash **) calloc((size_t) capacidade, sizeof(No_Hash *));
    if (tabela->gavetas == NULL) {
        free(tabela);
        return NULL;
    }
    tabela->capacidade = capacidade;
    tabela->quantidade = 0;
    return tabela;
}

void Tabela_Contas_Destruir(Tabela_Contas *tabela) {
    if (tabela == NULL) {
        return;
    }

    for (int i = 0; i < tabela->capacidade; i++) {
        No_Hash *atual = tabela->gavetas[i];
        while (atual != NULL) {
            No_Hash *proximo = atual->proximo;
            free(atual);
            atual = proximo;
        }
    }

    free(tabela->gavetas);
    free(tabela);
}

int Tabela_Contas_Inserir(Tabela_Contas *tabela, Conta *conta) {
    if (tabela == NULL || conta == NULL) {
        return 0;
    }

    const char *codigo = Conta_Obter_Codigo(conta);
    if (codigo == NULL) {
        return 0;
    }

    unsigned long indice = tabela_hash(codigo, tabela->capacidade);
    No_Hash *atual = tabela->gavetas[indice];
    while (atual != NULL) {
        if (strcmp(Conta_Obter_Codigo(atual->conta), codigo) == 0) {
            return 0;
        }
        atual = atual->proximo;
    }

    No_Hash *novo = (No_Hash *) malloc(sizeof(No_Hash));
    if (novo == NULL) {
        return 0;
    }
    novo->conta = conta;
    novo->proximo = tabela->gavetas[indice];
    tabela->gavetas[indice] = novo;
    tabela->quantidade++;
    return 1;
}

Conta *Tabela_Contas_Buscar(const Tabela_Contas *tabela, const char *codigo) {
    if (tabela == NULL || codigo == NULL) {
        return NULL;
    }

    unsigned long indice = tabela_hash(codigo, tabela->capacidade);
    No_Hash *atual = tabela->gavetas[indice];
    while (atual != NULL) {
        if (strcmp(Conta_Obter_Codigo(atual->conta), codigo) == 0) {
            return atual->conta;
        }
        atual = atual->proximo;
    }
    return NULL;
}
