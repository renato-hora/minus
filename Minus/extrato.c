#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "extrato.h"

#define TAM_DATA 10

typedef struct No_Extrato {
    const Lancamento *lancamento;
    struct No_Extrato *anterior;
    struct No_Extrato *proximo;
} No_Extrato;

typedef struct {
    const Lancamento *lancamento;
    long long variacao_centavos;
    long long saldo_acumulado_centavos;
} Item_Periodo;

struct Extrato {
    No_Extrato *inicio;
    No_Extrato *fim;
    No_Extrato *atual;

    Item_Periodo *itens_periodo;
    int qtd_periodo;
};

static long long variacao_na_conta(const Lancamento *lancamento,
                                   const char *codigo_conta,
                                   int *tocou_out) {
    long long delta_bruto = 0;
    int tocou = 0;

    int qtd = Lancamento_Obter_Quantidade_Partidas(lancamento);
    for (int i = 0; i < qtd; i++) {
        Partida *p = Lancamento_Obter_Partida_Indice(lancamento, i);
        if (!p) continue;
        const char *cod = Partida_Obter_Codigo_Conta(p);
        if (cod && strcmp(cod, codigo_conta) == 0) {
            long long val = (long long) Partida_Obter_Valor_Centavos(p);
            delta_bruto += (Partida_Obter_Tipo(p) == DEBITO) ? val : -val;
            tocou = 1;
        }
    }

    if (tocou_out) *tocou_out = tocou;
    if (!tocou) return 0;

    /* Natureza devedora (1 Ativo, 4 Despesa) vs credora (2 Passivo, 3 Receita, 5 PL) */
    char cat = codigo_conta[0];
    if (cat == '1' || cat == '4') {
        return delta_bruto;
    }
    return -delta_bruto;
}

static int Movimentacao_Bancaria(const Lancamento *lancamento, const char *codigo_conta) {
    int tocou = 0;
    (void) variacao_na_conta(lancamento, codigo_conta, &tocou);
    return tocou;
}

static int comparar_itens_cronologico(const void *a, const void *b) {
    const Item_Periodo *ia = (const Item_Periodo *) a;
    const Item_Periodo *ib = (const Item_Periodo *) b;

    const char *da = Lancamento_Obter_Data_Hora(ia->lancamento);
    const char *db = Lancamento_Obter_Data_Hora(ib->lancamento);
    int cmp = strcmp(da ? da : "", db ? db : "");
    if (cmp != 0) return cmp;

    int ida = Lancamento_Obter_Id(ia->lancamento);
    int idb = Lancamento_Obter_Id(ib->lancamento);
    if (ida < idb) return -1;
    if (ida > idb) return 1;
    return 0;
}

Extrato *Extrato_Criar(const Colecao_Lancamentos *colecao, const char *codigo_conta) {
    if (!colecao || !codigo_conta) return NULL;

    Extrato *e = calloc(1, sizeof(Extrato));
    if (e == NULL) return NULL;

    int n = Colecao_Lancamentos_Obter_Quantidade(colecao);
    for (int i = 0; i < n; i++) {
        Lancamento *l = Colecao_Lancamentos_Obter_Indice(colecao, i);
        if (l && Movimentacao_Bancaria(l, codigo_conta)) {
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

Extrato *Extrato_Criar_Periodo(const Colecao_Lancamentos *colecao,
                               const Conta *conta,
                               const char *data_inicial,
                               const char *data_final) {
    if (!colecao || !conta || !data_inicial || !data_final) return NULL;
    if (strlen(data_inicial) < TAM_DATA || strlen(data_final) < TAM_DATA) return NULL;
    if (strncmp(data_inicial, data_final, TAM_DATA) > 0) return NULL;

    const char *codigo_conta = Conta_Obter_Codigo(conta);
    if (!codigo_conta) return NULL;

    Extrato *e = calloc(1, sizeof(Extrato));
    if (!e) return NULL;

    int total = Colecao_Lancamentos_Obter_Quantidade(colecao);
    int cap = 0;

    for (int i = 0; i < total; i++) {
        const Lancamento *l = Colecao_Lancamentos_Obter_Indice(colecao, i);
        if (!l) continue;

        const char *data = Lancamento_Obter_Data_Hora(l);
        if (!data || strlen(data) < TAM_DATA) continue;
        if (strncmp(data, data_inicial, TAM_DATA) < 0 || strncmp(data, data_final, TAM_DATA) > 0) {
            continue;
        }

        int tocou = 0;
        long long delta = variacao_na_conta(l, codigo_conta, &tocou);
        if (!tocou) continue;

        if (e->qtd_periodo == cap) {
            int nova_cap = (cap == 0) ? 8 : cap * 2;
            Item_Periodo *temp = realloc(e->itens_periodo, (size_t) nova_cap * sizeof(Item_Periodo));
            if (!temp) {
                Extrato_Destruir(e);
                return NULL;
            }
            e->itens_periodo = temp;
            cap = nova_cap;
        }

        e->itens_periodo[e->qtd_periodo].lancamento = l;
        e->itens_periodo[e->qtd_periodo].variacao_centavos = delta;
        e->itens_periodo[e->qtd_periodo].saldo_acumulado_centavos = 0;
        e->qtd_periodo++;
    }

    if (e->qtd_periodo > 1) {
        qsort(e->itens_periodo, (size_t) e->qtd_periodo, sizeof(Item_Periodo), comparar_itens_cronologico);
    }

    long long acumulado = 0;
    for (int i = 0; i < e->qtd_periodo; i++) {
        acumulado += e->itens_periodo[i].variacao_centavos;
        e->itens_periodo[i].saldo_acumulado_centavos = acumulado;
    }

    return e;
}

int Extrato_Quantidade(const Extrato *e) {
    return e ? e->qtd_periodo : 0;
}

const Lancamento *Extrato_Obter_Lancamento(const Extrato *e, int indice) {
    if (!e || indice < 0 || indice >= e->qtd_periodo) return NULL;
    return e->itens_periodo[indice].lancamento;
}

long long Extrato_Obter_Variacao_Conta(const Extrato *e, int indice) {
    if (!e || indice < 0 || indice >= e->qtd_periodo) return 0;
    return e->itens_periodo[indice].variacao_centavos;
}

long long Extrato_Obter_Saldo_Acumulado(const Extrato *e, int indice) {
    if (!e || indice < 0 || indice >= e->qtd_periodo) return 0;
    return e->itens_periodo[indice].saldo_acumulado_centavos;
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

    return e->atual->lancamento;
}

void Extrato_Destruir(Extrato *e) {
    if (e == NULL)
        return;

    No_Extrato *no = e->inicio;
    while (no != NULL) {
        No_Extrato *proximo = no->proximo;
        free(no);
        no = proximo;
    }
    free(e->itens_periodo);
    free(e);
}
