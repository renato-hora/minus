#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "extrato.h"

typedef struct No_Extrato {
    const Lancamento *lancamento;
    struct No_Extrato *anterior;
    struct No_Extrato *proximo;
} No_Extrato;

struct Extrato {
    No_Extrato *inicio;
    No_Extrato *fim;
    No_Extrato *atual;
};

static int Movimentacao_Bancaria(const Lancamento *lancamento, const char *codigo_conta) {
    for (int i = 0; i < Lancamento_Obter_Quantidade_Partidas(lancamento); i++) {

        Partida *p = Lancamento_Obter_Partida_Indice (lancamento, i);
        if (strcmp(Partida_Obter_Codigo_Conta(p), codigo_conta) == 0)
            return 1;
    
    }
    return 0;
}

Extrato *Extrato_Criar(const Colecao_Lancamentos *colecao, const char *codigo_conta) {
    Extrato *e = malloc(sizeof(Extrato));

    if (e == NULL)
        return NULL;

    e->inicio = NULL;
    e->fim = NULL;
    e->atual = NULL;

    int n = Colecao_Lancamentos_Obter_Quantidade(colecao);

    for (int i = 0; i < n; i++) {
        Lancamento *l = Colecao_Lancamentos_Obter_Indice(colecao, i);

        if (Movimentacao_Bancaria(l, codigo_conta)) {
            No_Extrato *no = malloc(sizeof(No_Extrato));

            if (no == NULL) {
                Extrato_Destruir(e);
                return NULL;
            }

            no->lancamento = l;
            no->proximo = NULL;
            no->anterior = e->fim;

            if (e->fim != NULL) {
                e->fim->proximo = no;
            } else {
                e->inicio = no;
            }
            e->fim = no;
        }

    }
    
    e->atual = e->fim;

    return e;
}

int Extrato_Avancar(Extrato *e) {
    if (e == NULL || e->atual == NULL || e->atual->proximo == NULL) 
        return 0;
    
    e->atual = e->atual->proximo;
    return 1;
}

int Extrato_Voltar(Extrato *e) {
    if (e == NULL || e->atual == NULL || e->atual->anterior == NULL) 
        return 0;
    
    e->atual = e->atual->anterior;
    return 1;

}

const Lancamento *Extrato_Atual(const Extrato *e) {
    if (e == NULL || e->atual == NULL)
        return NULL;

    else
        return e->atual->lancamento;

}

void Extrato_Destruir(Extrato *e) {
    if (e == NULL)
        return;

    No_Extrato *no = e->inicio;

    while (no != NULL) {
        No_Extrato *proximo = no->proximo;

        free (no);
        no = proximo;
    }
    free(e);
}
