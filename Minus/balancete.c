#include <stdlib.h>
#include <string.h>
#include "balancete.h"
#include "ordenacao.h"

#define TAM_DATA 10

typedef struct {
    const Conta *conta;
    int nivel;
    int pai;
    unsigned long long debitos;
    unsigned long long creditos;
} Linha_Balancete;

typedef struct {
    const char *codigo;
    int indice;
} Entrada_Indice;

struct Balancete {
    Linha_Balancete *linhas;
    int quantidade;
    int capacidade;
    int partidas_ignoradas;
    unsigned long long total_debitos;
    unsigned long long total_creditos;
    unsigned long long total_devedores;
    unsigned long long total_credores;
};

static int comparar_entradas(const void *a, const void *b) {
    return strcmp(((const Entrada_Indice *) a)->codigo, ((const Entrada_Indice *) b)->codigo);
}

static int comparar_chave(const void *chave, const void *elemento) {
    return strcmp((const char *) chave, ((const Entrada_Indice *) elemento)->codigo);
}

static int adicionar_conta(Balancete *b, const Conta *conta, int nivel, int pai) {
    if (b->quantidade == b->capacidade) {
        int nova_cap = (b->capacidade == 0) ? 16 : b->capacidade * 2;
        Linha_Balancete *temp = (Linha_Balancete *) realloc(b->linhas, (size_t) nova_cap * sizeof(Linha_Balancete));
        if (!temp) return 0;
        b->linhas = temp;
        b->capacidade = nova_cap;
    }

    int meu_indice = b->quantidade++;
    b->linhas[meu_indice].conta = conta;
    b->linhas[meu_indice].nivel = nivel;
    b->linhas[meu_indice].pai = pai;
    b->linhas[meu_indice].debitos = 0ULL;
    b->linhas[meu_indice].creditos = 0ULL;

    int n = Conta_Obter_Quantidade_Filhas(conta);
    if (n == 0) return 1;

    Conta **filhas = (Conta **) malloc((size_t) n * sizeof(Conta *));
    if (!filhas) return 0;
    for (int i = 0; i < n; i++) {
        filhas[i] = Conta_Obter_Filha_Indice(conta, i);
    }
    qsort(filhas, (size_t) n, sizeof(Conta *), Ordenacao_Comparar_Contas);

    for (int i = 0; i < n; i++) {
        if (!adicionar_conta(b, filhas[i], nivel + 1, meu_indice)) {
            free(filhas);
            return 0;
        }
    }
    free(filhas);
    return 1;
}

void Balancete_Destruir(Balancete *b) {
    if (!b) return;
    free(b->linhas);
    free(b);
}

Balancete *Balancete_Gerar(Conta **categorias, int quantidade_categorias,
                           const Colecao_Lancamentos *colecao,
                           const char *data_inicial, const char *data_final) {
    if (!categorias || quantidade_categorias <= 0 || !colecao || !data_inicial || !data_final) return NULL;
    if (strlen(data_inicial) < TAM_DATA || strlen(data_final) < TAM_DATA) return NULL;
    if (strncmp(data_inicial, data_final, TAM_DATA) > 0) return NULL;

    Balancete *b = (Balancete *) calloc(1, sizeof(struct Balancete));
    if (!b) return NULL;

    for (int i = 0; i < quantidade_categorias; i++) {
        if (!categorias[i] || !adicionar_conta(b, categorias[i], 0, -1)) {
            Balancete_Destruir(b);
            return NULL;
        }
    }

    Entrada_Indice *indice = (Entrada_Indice *) malloc((size_t) b->quantidade * sizeof(Entrada_Indice));
    if (!indice) {
        Balancete_Destruir(b);
        return NULL;
    }
    for (int i = 0; i < b->quantidade; i++) {
        indice[i].codigo = Conta_Obter_Codigo(b->linhas[i].conta);
        indice[i].indice = i;
    }
    qsort(indice, (size_t) b->quantidade, sizeof(Entrada_Indice), comparar_entradas);

    int total = Colecao_Lancamentos_Obter_Quantidade(colecao);
    for (int i = 0; i < total; i++) {
        const Lancamento *l = Colecao_Lancamentos_Obter_Indice(colecao, i);
        if (!l) continue;
        const char *data = Lancamento_Obter_Data_Hora(l);
        if (strncmp(data, data_inicial, TAM_DATA) < 0 || strncmp(data, data_final, TAM_DATA) > 0) continue;

        for (int j = 0; j < Lancamento_Obter_Quantidade_Partidas(l); j++) {
            const Partida *p = Lancamento_Obter_Partida_Indice(l, j);
            if (!p) continue;
            Entrada_Indice *e = (Entrada_Indice *) bsearch(Partida_Obter_Codigo_Conta(p), indice,
                                                           (size_t) b->quantidade, sizeof(Entrada_Indice),
                                                           comparar_chave);
            if (!e || Conta_Obter_Tipo(b->linhas[e->indice].conta) != COM_VALOR) {
                b->partidas_ignoradas++;
                continue;
            }
            if (Partida_Obter_Tipo(p) == DEBITO) b->linhas[e->indice].debitos += Partida_Obter_Valor_Centavos(p);
            else b->linhas[e->indice].creditos += Partida_Obter_Valor_Centavos(p);
        }
    }
    free(indice);

    for (int i = 0; i < b->quantidade; i++) {
        if (Conta_Obter_Tipo(b->linhas[i].conta) != COM_VALOR) continue;
        unsigned long long d = b->linhas[i].debitos;
        unsigned long long c = b->linhas[i].creditos;
        b->total_debitos += d;
        b->total_creditos += c;
        if (d > c) b->total_devedores += d - c;
        else b->total_credores += c - d;
    }

    for (int i = b->quantidade - 1; i >= 0; i--) {
        int pai = b->linhas[i].pai;
        if (pai >= 0) {
            b->linhas[pai].debitos += b->linhas[i].debitos;
            b->linhas[pai].creditos += b->linhas[i].creditos;
        }
    }
    return b;
}

int Balancete_Obter_Quantidade_Linhas(const Balancete *b) { return b ? b->quantidade : 0; }

const Conta *Balancete_Obter_Conta(const Balancete *b, int i) {
    return (b && i >= 0 && i < b->quantidade) ? b->linhas[i].conta : NULL;
}

int Balancete_Obter_Nivel(const Balancete *b, int i) {
    return (b && i >= 0 && i < b->quantidade) ? b->linhas[i].nivel : 0;
}

unsigned long long Balancete_Obter_Debitos(const Balancete *b, int i) {
    return (b && i >= 0 && i < b->quantidade) ? b->linhas[i].debitos : 0ULL;
}

unsigned long long Balancete_Obter_Creditos(const Balancete *b, int i) {
    return (b && i >= 0 && i < b->quantidade) ? b->linhas[i].creditos : 0ULL;
}

unsigned long long Balancete_Obter_Saldo_Devedor(const Balancete *b, int i) {
    if (!b || i < 0 || i >= b->quantidade) return 0ULL;
    unsigned long long d = b->linhas[i].debitos, c = b->linhas[i].creditos;
    return d > c ? d - c : 0ULL;
}

unsigned long long Balancete_Obter_Saldo_Credor(const Balancete *b, int i) {
    if (!b || i < 0 || i >= b->quantidade) return 0ULL;
    unsigned long long d = b->linhas[i].debitos, c = b->linhas[i].creditos;
    return c > d ? c - d : 0ULL;
}

unsigned long long Balancete_Obter_Total_Debitos(const Balancete *b) { return b ? b->total_debitos : 0ULL; }
unsigned long long Balancete_Obter_Total_Creditos(const Balancete *b) { return b ? b->total_creditos : 0ULL; }
unsigned long long Balancete_Obter_Total_Saldos_Devedores(const Balancete *b) { return b ? b->total_devedores : 0ULL; }
unsigned long long Balancete_Obter_Total_Saldos_Credores(const Balancete *b) { return b ? b->total_credores : 0ULL; }
int Balancete_Obter_Partidas_Ignoradas(const Balancete *b) { return b ? b->partidas_ignoradas : 0; }

int Balancete_Fecha(const Balancete *b) {
    if (!b) return 0;
    return b->partidas_ignoradas == 0 &&
           b->total_debitos == b->total_creditos &&
           b->total_devedores == b->total_credores;
}
