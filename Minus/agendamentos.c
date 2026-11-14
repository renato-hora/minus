#include <stdlib.h>
#include <string.h>
#include "agendamentos.h"

typedef struct No_Agendamento {
    Lancamento *lancamento;
    struct No_Agendamento *proximo;
} No_Agendamento;

struct Fila_Agendamentos {
    No_Agendamento *inicio;
    int quantidade;
};

Fila_Agendamentos *Fila_Agendamentos_Criar(void) {
    Fila_Agendamentos *fila = (Fila_Agendamentos *) malloc(sizeof(Fila_Agendamentos));
    if (fila != NULL) {
        fila->inicio = NULL;
        fila->quantidade = 0;
    }
    return fila;
}

void Fila_Agendamentos_Destruir(Fila_Agendamentos *fila) {
    if (fila == NULL) {
        return;
    }
    No_Agendamento *atual = fila->inicio;
    while (atual != NULL) {
        No_Agendamento *proximo = atual->proximo;
        Lancamento_Destruir(atual->lancamento);
        free(atual);
        atual = proximo;
    }
    free(fila);
}

int Fila_Agendamentos_Enfileirar(Fila_Agendamentos *fila, Lancamento *lancamento) {
    if (fila == NULL || lancamento == NULL) {
        return 0;
    }

    No_Agendamento *novo = (No_Agendamento *) malloc(sizeof(No_Agendamento));
    if (novo == NULL) {
        return 0;
    }
    novo->lancamento = lancamento;
    novo->proximo = NULL;

    const char *nova_data = Lancamento_Obter_Data_Hora(lancamento);

    if (fila->inicio == NULL || strcmp(nova_data, Lancamento_Obter_Data_Hora(fila->inicio->lancamento)) < 0) {
        novo->proximo = fila->inicio;
        fila->inicio = novo;
        fila->quantidade++;
        return 1;
    }

    No_Agendamento *atual = fila->inicio;
    while (atual->proximo != NULL && strcmp(Lancamento_Obter_Data_Hora(atual->proximo->lancamento), nova_data) <= 0) {
        atual = atual->proximo;
    }
    novo->proximo = atual->proximo;
    atual->proximo = novo;
    fila->quantidade++;
    return 1;
}

Lancamento *Fila_Agendamentos_Desenfileirar(Fila_Agendamentos *fila) {
    if (fila == NULL || fila->inicio == NULL) {
        return NULL;
    }

    No_Agendamento *removido = fila->inicio;
    Lancamento *lancamento = removido->lancamento;

    fila->inicio = removido->proximo;
    fila->quantidade--;
    free(removido);

    return lancamento;
}

Lancamento *Fila_Agendamentos_Inicio(const Fila_Agendamentos *fila) {
    if (fila == NULL || fila->inicio == NULL) {
        return NULL;
    }
    return fila->inicio->lancamento;
}

int Fila_Agendamentos_Obter_Quantidade(const Fila_Agendamentos *fila) {
    if (fila == NULL) {
        return 0;
    }

    return fila->quantidade;
}

Lancamento *Fila_Agendamentos_Obter_Indice(const Fila_Agendamentos *fila, int indice) {
    if (fila == NULL || indice < 0 || indice >= fila->quantidade) {
        return NULL;
    }

    No_Agendamento *atual = fila->inicio;
    for (int i = 0; i < indice; i++) {
        atual = atual->proximo;
    }
    return atual->lancamento;
}
