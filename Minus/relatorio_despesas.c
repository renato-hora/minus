#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "relatorio_despesas.h"

#define TAM_DATA 10
#define LARGURA_BARRA 30
#define BARRA_CHEIA "="
#define BARRA_VAZIA "."

#define LARG_COD 6
#define LARG_NOME 26
#define LARG_TOTAL 14
#define LARG_PCT 7
#define LARG_TABELA (LARG_COD + 1 + LARG_NOME + 1 + LARG_TOTAL + 1 + LARG_PCT + 2 + LARGURA_BARRA + 2)

typedef struct {
    const char *codigo;
    const char *nome;
    long long total_centavos;
} Item_Categoria;

static int codigo_pertence_subarvore(const char *codigo, const char *prefixo) {
    if (!codigo || !prefixo) return 0;
    size_t len = strlen(prefixo);
    if (strncmp(codigo, prefixo, len) != 0) return 0;
    return codigo[len] == '\0' || codigo[len] == '.';
}

static int comparar_categorias_desc(const void *a, const void *b) {
    const Item_Categoria *ia = (const Item_Categoria *) a;
    const Item_Categoria *ib = (const Item_Categoria *) b;
    if (ia->total_centavos < ib->total_centavos) return 1;
    if (ia->total_centavos > ib->total_centavos) return -1;
    return strcmp(ia->codigo, ib->codigo);
}

static void imprimir_barra(double percentual) {
    double pct = percentual;
    if (pct < 0.0) pct = 0.0;
    if (pct > 100.0) pct = 100.0;

    int cheios = (int) ((pct / 100.0) * (double) LARGURA_BARRA + 0.5);
    if (cheios < 0) cheios = 0;
    if (cheios > LARGURA_BARRA) cheios = LARGURA_BARRA;
    if (cheios == 0 && pct > 0.0) cheios = 1;
    if (cheios == LARGURA_BARRA && pct < 100.0) cheios = LARGURA_BARRA - 1;

    printf("[");
    for (int i = 0; i < cheios; i++) printf("%s", BARRA_CHEIA);
    for (int i = cheios; i < LARGURA_BARRA; i++) printf("%s", BARRA_VAZIA);
    printf("]");
}

static void imprimir_separador(void) {
    for (int i = 0; i < LARG_TABELA; i++) putchar('-');
    putchar('\n');
}

static void imprimir_linha(const Item_Categoria *item, long long base_centavos, int destaque) {
    double pct = (double) item->total_centavos * 100.0 / (double) base_centavos;
    printf("%-*s %-*.*s %*.2f %*.1f%%  ",
           LARG_COD, item->codigo,
           LARG_NOME, LARG_NOME, item->nome,
           LARG_TOTAL, (double) item->total_centavos / 100.0,
           LARG_PCT - 1, pct);
    imprimir_barra(pct);
    if (destaque) printf(" <- maior gasto");
    putchar('\n');
}

/*
 * Soma, por categoria, as partidas dos lancamentos dentro do periodo.
 * O vetor itens tem qtd posicoes de categorias + 1 posicao final ("Sem categoria"),
 * que recebe partidas lancadas direto na conta raiz de Despesa.
 */
static void acumular_totais(Item_Categoria *itens, int qtd, const char *codigo_raiz,
                            const Colecao_Lancamentos *colecao,
                            const char *data_inicial, const char *data_final) {
    int total_lanc = Colecao_Lancamentos_Obter_Quantidade(colecao);
    for (int i = 0; i < total_lanc; i++) {
        const Lancamento *l = Colecao_Lancamentos_Obter_Indice(colecao, i);
        if (!l) continue;
        const char *data = Lancamento_Obter_Data_Hora(l);
        if (strncmp(data, data_inicial, TAM_DATA) < 0 || strncmp(data, data_final, TAM_DATA) > 0) continue;

        int qtd_p = Lancamento_Obter_Quantidade_Partidas(l);
        for (int j = 0; j < qtd_p; j++) {
            const Partida *p = Lancamento_Obter_Partida_Indice(l, j);
            if (!p) continue;
            const char *cod = Partida_Obter_Codigo_Conta(p);
            if (!cod) continue;

            long long val = (long long) Partida_Obter_Valor_Centavos(p);
            if (Partida_Obter_Tipo(p) != DEBITO) val = -val;

            int achou = 0;
            for (int k = 0; k < qtd; k++) {
                if (codigo_pertence_subarvore(cod, itens[k].codigo)) {
                    itens[k].total_centavos += val;
                    achou = 1;
                    break;
                }
            }
            if (!achou && strcmp(cod, codigo_raiz) == 0) itens[qtd].total_centavos += val;
        }
    }
}

int Relatorio_Exibir_Despesas_Por_Categoria(const Conta *raiz_despesa,
                                            const Colecao_Lancamentos *colecao,
                                            const char *data_inicial,
                                            const char *data_final) {
    if (!raiz_despesa || !colecao || !data_inicial || !data_final) return 0;
    if (strlen(data_inicial) < TAM_DATA || strlen(data_final) < TAM_DATA) return 0;

    int qtd = Conta_Obter_Quantidade_Filhas(raiz_despesa);
    if (qtd <= 0) {
        printf("Nenhuma categoria de despesa cadastrada.\n");
        return 1;
    }

    const char *codigo_raiz = Conta_Obter_Codigo(raiz_despesa);
    int n_itens = qtd + 1;
    Item_Categoria *itens = (Item_Categoria *) malloc((size_t) n_itens * sizeof(Item_Categoria));
    if (!itens) return 0;
    for (int i = 0; i < qtd; i++) {
        const Conta *filha = Conta_Obter_Filha_Indice(raiz_despesa, i);
        itens[i].codigo = Conta_Obter_Codigo(filha);
        itens[i].nome = Conta_Obter_Nome(filha);
        itens[i].total_centavos = 0;
    }
    itens[qtd].codigo = codigo_raiz;
    itens[qtd].nome = "Sem categoria";
    itens[qtd].total_centavos = 0;

    acumular_totais(itens, qtd, codigo_raiz, colecao, data_inicial, data_final);

    /* bruto: soma das categorias com gasto; ajustes: categorias negativas (estorno maior que o gasto) */
    long long bruto = 0, ajustes = 0;
    for (int i = 0; i < n_itens; i++) {
        if (itens[i].total_centavos > 0) bruto += itens[i].total_centavos;
        else ajustes += itens[i].total_centavos;
    }

    if (bruto <= 0) {
        printf("Nenhuma despesa registrada no periodo informado.\n");
        free(itens);
        return 1;
    }

    qsort(itens, (size_t) n_itens, sizeof(Item_Categoria), comparar_categorias_desc);

    printf("%-*s %-*s %*s %*s  %s\n", LARG_COD, "Cod.", LARG_NOME, "Categoria",
           LARG_TOTAL, "Total (R$)", LARG_PCT, "%", "Participacao");
    imprimir_separador();

    int primeira = 1;
    for (int i = 0; i < n_itens; i++) {
        if (itens[i].total_centavos <= 0) continue;
        imprimir_linha(&itens[i], bruto, primeira);
        primeira = 0;
    }

    imprimir_separador();
    if (ajustes != 0) {
        printf("%-*s %*.2f\n", LARG_COD + 1 + LARG_NOME, "Estornos/ajustes", LARG_TOTAL, (double) ajustes / 100.0);
    }
    printf("%-*s %*.2f\n", LARG_COD + 1 + LARG_NOME, "TOTAL DE DESPESAS", LARG_TOTAL,
           (double) (bruto + ajustes) / 100.0);

    free(itens);
    return 1;
}
