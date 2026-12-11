#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "relatorio_investimentos.h"

#define COR_RESET "\033[0m"
#define COR_VERDE "\033[32m"
#define COR_VERMELHO "\033[31m"
#define COR_AMARELO "\033[33m"
#define COR_CIANO "\033[36m"
#define COR_NEGRITO "\033[1m"

typedef struct {
    const Conta *conta;
    long long saldo_centavos;
} Item_Ativo;

typedef struct {
    char mes[8];
    long long receita_centavos;
    long long despesa_centavos;
    long long aportado_centavos;
} Resumo_Mensal;

static long long arredondar_centavos(double x) {
    return (x >= 0.0) ? (long long) (x + 0.5) : (long long) (x - 0.5);
}

static int codigo_pertence_subarvore(const char *codigo, const char *prefixo) {
    if (!codigo || !prefixo) return 0;
    size_t len = strlen(prefixo);
    if (strncmp(codigo, prefixo, len) != 0) return 0;
    return codigo[len] == '\0' || codigo[len] == '.';
}

static void imprimir_barra(double percentual, int largura, const char *cor) {
    double pct = percentual;
    if (pct < 0.0) pct = 0.0;
    if (pct > 100.0) pct = 100.0;

    int cheios = (int) ((pct / 100.0) * (double) largura + 0.5);
    if (cheios < 0) cheios = 0;
    if (cheios > largura) cheios = largura;
    if (cheios == largura && pct < 100.0 && largura > 0) cheios = largura - 1;

    printf("[%s", cor);
    for (int i = 0; i < cheios; i++) printf("#");
    printf("%s", COR_RESET);
    for (int i = cheios; i < largura; i++) printf("-");
    printf("]");
}

static int coletar_contas_folha(const Conta *conta, const Conta ***lista, int *qtd, int *cap) {
    if (!conta) return 1;
    if (Conta_Obter_Tipo(conta) == COM_VALOR) {
        if (*qtd == *cap) {
            int nova_cap = (*cap == 0) ? 8 : (*cap * 2);
            const Conta **temp = (const Conta **) realloc(*lista, (size_t) nova_cap * sizeof(const Conta *));
            if (!temp) return 0;
            *lista = temp;
            *cap = nova_cap;
        }
        (*lista)[(*qtd)++] = conta;
        return 1;
    }

    int n = Conta_Obter_Quantidade_Filhas(conta);
    for (int i = 0; i < n; i++) {
        if (!coletar_contas_folha(Conta_Obter_Filha_Indice(conta, i), lista, qtd, cap)) {
            return 0;
        }
    }
    return 1;
}

static int comparar_ativos_desc(const void *a, const void *b) {
    const Item_Ativo *ia = (const Item_Ativo *) a;
    const Item_Ativo *ib = (const Item_Ativo *) b;
    if (ia->saldo_centavos < ib->saldo_centavos) return 1;
    if (ia->saldo_centavos > ib->saldo_centavos) return -1;
    return strcmp(Conta_Obter_Codigo(ia->conta), Conta_Obter_Codigo(ib->conta));
}

void Relatorio_Exibir_Distribuicao_Ativos(const Conta *raiz_ativo, const Conta *raiz_passivo) {
    if (!raiz_ativo) return;

    const Conta **folhas = NULL;
    int qtd = 0;
    int cap = 0;
    if (!coletar_contas_folha(raiz_ativo, &folhas, &qtd, &cap)) {
        free(folhas);
        printf("[ERRO] Falha de memoria ao coletar ativos.\n");
        return;
    }

    printf("%s--- 1. ONDE ESTA MEU DINHEIRO (ATIVOS 1.*) ---%s\n", COR_CIANO, COR_RESET);
    if (qtd == 0) {
        printf("Nenhuma subconta de Ativo cadastrada.\n\n");
        free(folhas);
        return;
    }

    Item_Ativo *itens = (Item_Ativo *) malloc((size_t) qtd * sizeof(Item_Ativo));
    if (!itens) {
        free(folhas);
        printf("[ERRO] Falha de memoria ao montar distribuicao.\n");
        return;
    }

    long long soma_positivos = 0;
    for (int i = 0; i < qtd; i++) {
        itens[i].conta = folhas[i];
        itens[i].saldo_centavos = Conta_Calcular_Saldo_Centavos(folhas[i]);
        if (itens[i].saldo_centavos > 0) {
            soma_positivos += itens[i].saldo_centavos;
        }
    }

    qsort(itens, (size_t) qtd, sizeof(Item_Ativo), comparar_ativos_desc);

    for (int i = 0; i < qtd; i++) {
        double pct = 0.0;
        if (soma_positivos > 0 && itens[i].saldo_centavos > 0) {
            pct = ((double) itens[i].saldo_centavos * 100.0) / (double) soma_positivos;
        }
        const char *cor = (itens[i].saldo_centavos < 0) ? COR_VERMELHO : COR_CIANO;
        printf("%-6s %-18.18s ", Conta_Obter_Codigo(itens[i].conta), Conta_Obter_Nome(itens[i].conta));
        imprimir_barra(pct, 20, cor);
        printf(" %5.1f%%   R$ %10.2f\n", pct, (double) itens[i].saldo_centavos / 100.0);
    }

    long long total_ativos = Conta_Calcular_Saldo_Centavos(raiz_ativo);
    long long total_passivos = raiz_passivo ? Conta_Calcular_Saldo_Centavos(raiz_passivo) : 0;
    long long patrimonio_liq = total_ativos - total_passivos;

    printf("-----------------------------------------------------------------------------\n");
    printf("ATIVOS: R$ %.2f  |  PASSIVOS: R$ %.2f  |  %sPATRIMONIO LIQ: R$ %.2f%s\n\n",
           (double) total_ativos / 100.0,
           (double) total_passivos / 100.0,
           (patrimonio_liq >= 0) ? COR_VERDE : COR_VERMELHO,
           (double) patrimonio_liq / 100.0,
           COR_RESET);

    free(itens);
    free(folhas);
}

static void calcular_fluxo_conta_invest(const char *codigo_conta, const Colecao_Lancamentos *colecao,
                                        long long *aportado_out, long long *rendimento_out) {
    long long aportado = 0;
    long long rendimento = 0;
    int total = Colecao_Lancamentos_Obter_Quantidade(colecao);

    for (int i = 0; i < total; i++) {
        const Lancamento *l = Colecao_Lancamentos_Obter_Indice(colecao, i);
        if (!l) continue;

        int qtd_p = Lancamento_Obter_Quantidade_Partidas(l);
        long long delta = 0;
        int tocou = 0;
        int eh_resultado = 0;

        for (int j = 0; j < qtd_p; j++) {
            const Partida *p = Lancamento_Obter_Partida_Indice(l, j);
            if (!p) continue;
            const char *cod = Partida_Obter_Codigo_Conta(p);
            if (!cod) continue;

            if (strcmp(cod, codigo_conta) == 0) {
                long long val = (long long) Partida_Obter_Valor_Centavos(p);
                delta += (Partida_Obter_Tipo(p) == DEBITO) ? val : -val;
                tocou = 1;
            } else if (cod[0] == '3' || cod[0] == '4') {
                eh_resultado = 1;
            }
        }

        if (tocou) {
            if (eh_resultado) rendimento += delta;
            else aportado += delta;
        }
    }

    *aportado_out = aportado;
    *rendimento_out = rendimento;
}

void Relatorio_Exibir_Carteira_Investimentos(const Conta *conta_invest, const Colecao_Lancamentos *colecao,
                                             long long meta_centavos) {
    if (!conta_invest || !colecao) return;

    const Conta **folhas = NULL;
    int qtd = 0;
    int cap = 0;
    if (!coletar_contas_folha(conta_invest, &folhas, &qtd, &cap)) {
        free(folhas);
        printf("[ERRO] Falha de memoria ao analisar carteira.\n");
        return;
    }

    printf("%s--- 2. CARTEIRA DE INVESTIMENTOS (%s - %s) ---%s\n",
           COR_CIANO, Conta_Obter_Codigo(conta_invest), Conta_Obter_Nome(conta_invest), COR_RESET);

    if (qtd == 0) {
        printf("Nenhuma subconta que recebe valores dentro de '%s'.\n\n", Conta_Obter_Codigo(conta_invest));
        free(folhas);
        return;
    }

    printf("%-22s | %11s | %11s | %12s | %7s\n",
           "Conta", "Aportado", "Valor Atual", "Lucro/Perda", "Rentab.");
    printf("-----------------------+-------------+-------------+--------------+--------\n");

    long long total_aportado = 0;
    long long total_atual = 0;
    long long total_rendimento = 0;

    for (int i = 0; i < qtd; i++) {
        const char *cod = Conta_Obter_Codigo(folhas[i]);
        const char *nome = Conta_Obter_Nome(folhas[i]);
        long long aportado = 0;
        long long rendimento = 0;
        calcular_fluxo_conta_invest(cod, colecao, &aportado, &rendimento);
        long long atual = Conta_Calcular_Saldo_Centavos(folhas[i]);

        total_aportado += aportado;
        total_atual += atual;
        total_rendimento += rendimento;

        double rentab = (aportado > 0) ? (((double) rendimento * 100.0) / (double) aportado) : 0.0;
        const char *cor = (rendimento > 0) ? COR_VERDE : ((rendimento < 0) ? COR_VERMELHO : COR_RESET);

        char rotulo[32];
        snprintf(rotulo, sizeof(rotulo), "%s %s", cod, nome);

        printf("%-22.22s | R$ %8.2f | R$ %8.2f | %sR$ %+9.2f%s | %s%+6.1f%%%s\n",
               rotulo,
               (double) aportado / 100.0,
               (double) atual / 100.0,
               cor, (double) rendimento / 100.0, COR_RESET,
               cor, rentab, COR_RESET);
    }

    double rentab_total = (total_aportado > 0)
                              ? (((double) total_rendimento * 100.0) / (double) total_aportado)
                              : 0.0;
    const char *cor_tot = (total_rendimento > 0) ? COR_VERDE : ((total_rendimento < 0) ? COR_VERMELHO : COR_RESET);

    printf("-----------------------+-------------+-------------+--------------+--------\n");
    printf("%s%-22s%s | R$ %8.2f | R$ %8.2f | %sR$ %+9.2f%s | %s%+6.1f%%%s\n\n",
           COR_NEGRITO, "TOTAL CARTEIRA", COR_RESET,
           (double) total_aportado / 100.0,
           (double) total_atual / 100.0,
           cor_tot, (double) total_rendimento / 100.0, COR_RESET,
           cor_tot, rentab_total, COR_RESET);

    if (meta_centavos > 0) {
        double pct_meta = (total_atual > 0)
                              ? (((double) total_atual * 100.0) / (double) meta_centavos)
                              : 0.0;
        const char *cor_meta = (total_atual >= meta_centavos) ? COR_VERDE : COR_AMARELO;

        printf("Meta da Carteira       | ");
        imprimir_barra(pct_meta, 20, cor_meta);
        printf(" %5.1f%% | R$ %.2f / R$ %.2f\n",
               pct_meta, (double) total_atual / 100.0, (double) meta_centavos / 100.0);

        if (total_atual >= meta_centavos) {
            printf("                         %s[META ATINGIDA! Excedente: +R$ %.2f]%s\n\n",
                   COR_VERDE, (double) (total_atual - meta_centavos) / 100.0, COR_RESET);
        } else {
            printf("                         %sFaltam R$ %.2f  [EM ANDAMENTO]%s\n\n",
                   COR_AMARELO, (double) (meta_centavos - total_atual) / 100.0, COR_RESET);
        }
    }

    free(folhas);
}

static int buscar_ou_criar_mes(Resumo_Mensal **meses, int *qtd, int *cap, const char *mes_str) {
    for (int i = 0; i < *qtd; i++) {
        if (strcmp((*meses)[i].mes, mes_str) == 0) return i;
    }

    if (*qtd == *cap) {
        int nova_cap = (*cap == 0) ? 8 : (*cap * 2);
        Resumo_Mensal *temp = (Resumo_Mensal *) realloc(*meses, (size_t) nova_cap * sizeof(Resumo_Mensal));
        if (!temp) return -1;
        *meses = temp;
        *cap = nova_cap;
    }

    int idx = (*qtd)++;
    strncpy((*meses)[idx].mes, mes_str, 7);
    (*meses)[idx].mes[7] = '\0';
    (*meses)[idx].receita_centavos = 0;
    (*meses)[idx].despesa_centavos = 0;
    (*meses)[idx].aportado_centavos = 0;
    return idx;
}

void Relatorio_Exibir_Resumo_Geral_Mensal(const Conta *raiz_ativo, const Colecao_Lancamentos *colecao,
                                          long long meta_centavos, double meta_percentual) {
    if (!raiz_ativo || !colecao) return;

    if (meta_centavos > 0) {
        long long total_ativos = Conta_Calcular_Saldo_Centavos(raiz_ativo);
        double pct_meta = (total_ativos > 0)
                              ? (((double) total_ativos * 100.0) / (double) meta_centavos)
                              : 0.0;
        const char *cor_meta = (total_ativos >= meta_centavos) ? COR_VERDE : COR_AMARELO;

        printf("Meta de Ativos         | ");
        imprimir_barra(pct_meta, 20, cor_meta);
        printf(" %5.1f%% | R$ %.2f / R$ %.2f\n",
               pct_meta, (double) total_ativos / 100.0, (double) meta_centavos / 100.0);
        if (total_ativos >= meta_centavos) {
            printf("                         %s[META ATINGIDA! Excedente: +R$ %.2f]%s\n\n",
                   COR_VERDE, (double) (total_ativos - meta_centavos) / 100.0, COR_RESET);
        } else {
            printf("                         %sFaltam R$ %.2f  [EM ANDAMENTO]%s\n\n",
                   COR_AMARELO, (double) (meta_centavos - total_ativos) / 100.0, COR_RESET);
        }
    }

    Resumo_Mensal *meses = NULL;
    int qtd_meses = 0;
    int cap_meses = 0;
    int total = Colecao_Lancamentos_Obter_Quantidade(colecao);

    for (int i = 0; i < total; i++) {
        const Lancamento *l = Colecao_Lancamentos_Obter_Indice(colecao, i);
        if (!l) continue;
        const char *data = Lancamento_Obter_Data_Hora(l);
        if (!data || strlen(data) < 7) continue;

        char mes_str[8];
        strncpy(mes_str, data, 7);
        mes_str[7] = '\0';

        int idx = buscar_ou_criar_mes(&meses, &qtd_meses, &cap_meses, mes_str);
        if (idx < 0) {
            free(meses);
            printf("[ERRO] Falha de memoria ao agrupar meses.\n");
            return;
        }

        int qtd_p = Lancamento_Obter_Quantidade_Partidas(l);
        for (int j = 0; j < qtd_p; j++) {
            const Partida *p = Lancamento_Obter_Partida_Indice(l, j);
            if (!p) continue;
            const char *cod = Partida_Obter_Codigo_Conta(p);
            if (!cod) continue;
            long long val = (long long) Partida_Obter_Valor_Centavos(p);
            Tipo_Partida tp = Partida_Obter_Tipo(p);

            if (cod[0] == '3') {
                meses[idx].receita_centavos += (tp == CREDITO) ? val : -val;
            } else if (cod[0] == '4') {
                meses[idx].despesa_centavos += (tp == DEBITO) ? val : -val;
            }
        }
    }

    printf("%s--- 2. RESUMO MENSAL GERAL x META DE POUPANCA (%.1f%% DA RECEITA) ---%s\n",
           COR_CIANO, meta_percentual, COR_RESET);

    if (qtd_meses == 0) {
        printf("Nenhum lancamento registrado para analise mensal.\n\n");
        free(meses);
        return;
    }

    printf("%-7s | %11s | %11s | %12s | %-18s | %s\n",
           "Mes", "Receita", "Despesa", "Poupado", "Progresso", "Status (Taxa/Meta)");
    printf("--------+-------------+-------------+--------------+--------------------+-------------------\n");

    for (int i = 0; i < qtd_meses; i++) {
        long long rec = meses[i].receita_centavos;
        long long desp = meses[i].despesa_centavos;
        long long poup = rec - desp;
        long long meta_mes = (rec > 0) ? arredondar_centavos((double) rec * (meta_percentual / 100.0)) : 0;
        double pct_meta = (meta_mes > 0 && poup > 0) ? (((double) poup * 100.0) / (double) meta_mes) : 0.0;
        double pct_rec = (rec > 0) ? (((double) poup * 100.0) / (double) rec) : 0.0;

        int atingiu = (meta_mes > 0 && poup >= meta_mes);
        const char *cor = atingiu ? COR_VERDE : ((poup > 0) ? COR_AMARELO : COR_VERMELHO);

        printf("%-7s | R$ %8.2f | R$ %8.2f | %sR$ %+9.2f%s | ",
               meses[i].mes,
               (double) rec / 100.0,
               (double) desp / 100.0,
               (poup >= 0) ? COR_VERDE : COR_VERMELHO,
               (double) poup / 100.0,
               COR_RESET);
        imprimir_barra(pct_meta, 16, cor);
        printf(" | %s%s %4.1f%% / %4.1f%%%s\n",
               cor, atingiu ? "[OK]" : "[! ]", pct_rec, meta_percentual, COR_RESET);
    }

    printf("\n");
    free(meses);
}

void Relatorio_Exibir_Aportes_Mensais(const char *codigo_invest, const Colecao_Lancamentos *colecao,
                                      double meta_percentual) {
    if (!codigo_invest || !colecao) return;

    Resumo_Mensal *meses = NULL;
    int qtd_meses = 0;
    int cap_meses = 0;
    int total = Colecao_Lancamentos_Obter_Quantidade(colecao);

    for (int i = 0; i < total; i++) {
        const Lancamento *l = Colecao_Lancamentos_Obter_Indice(colecao, i);
        if (!l) continue;
        const char *data = Lancamento_Obter_Data_Hora(l);
        if (!data || strlen(data) < 7) continue;

        char mes_str[8];
        strncpy(mes_str, data, 7);
        mes_str[7] = '\0';

        int idx = buscar_ou_criar_mes(&meses, &qtd_meses, &cap_meses, mes_str);
        if (idx < 0) {
            free(meses);
            printf("[ERRO] Falha de memoria ao agrupar meses.\n");
            return;
        }

        int qtd_p = Lancamento_Obter_Quantidade_Partidas(l);
        int tem_pl_ou_resultado = 0;
        long long delta_invest = 0;

        for (int j = 0; j < qtd_p; j++) {
            const Partida *p = Lancamento_Obter_Partida_Indice(l, j);
            if (!p) continue;
            const char *cod = Partida_Obter_Codigo_Conta(p);
            if (!cod) continue;
            long long val = (long long) Partida_Obter_Valor_Centavos(p);
            Tipo_Partida tp = Partida_Obter_Tipo(p);

            if (cod[0] == '3') {
                meses[idx].receita_centavos += (tp == CREDITO) ? val : -val;
                tem_pl_ou_resultado = 1;
            } else if (cod[0] == '4' || cod[0] == '5') {
                tem_pl_ou_resultado = 1;
            }

            if (codigo_pertence_subarvore(cod, codigo_invest)) {
                delta_invest += (tp == DEBITO) ? val : -val;
            }
        }

        if (!tem_pl_ou_resultado) {
            meses[idx].aportado_centavos += delta_invest;
        }
    }

    printf("%s--- 3. APORTE MENSAL EM '%s' x META (%.1f%% DA RECEITA) ---%s\n",
           COR_CIANO, codigo_invest, meta_percentual, COR_RESET);

    if (qtd_meses == 0) {
        printf("Nenhum lancamento registrado para analise mensal.\n\n");
        free(meses);
        return;
    }

    printf("%-7s | %11s | %11s | %11s | %-18s | %s\n",
           "Mes", "Receita", "Aportado", "Meta", "Progresso", "Status (Taxa/Meta)");
    printf("--------+-------------+-------------+-------------+--------------------+-------------------\n");

    for (int i = 0; i < qtd_meses; i++) {
        long long rec = meses[i].receita_centavos;
        long long ap = meses[i].aportado_centavos;
        long long meta_mes = (rec > 0) ? arredondar_centavos((double) rec * (meta_percentual / 100.0)) : 0;
        double pct_meta = (meta_mes > 0 && ap > 0) ? (((double) ap * 100.0) / (double) meta_mes) : 0.0;
        double pct_rec = (rec > 0) ? (((double) ap * 100.0) / (double) rec) : 0.0;

        int atingiu = (meta_mes > 0 && ap >= meta_mes);
        const char *cor = atingiu ? COR_VERDE : ((ap > 0) ? COR_AMARELO : COR_VERMELHO);

        printf("%-7s | R$ %8.2f | R$ %8.2f | R$ %8.2f | ",
               meses[i].mes,
               (double) rec / 100.0,
               (double) ap / 100.0,
               (double) meta_mes / 100.0);
        imprimir_barra(pct_meta, 16, cor);
        printf(" | %s%s %4.1f%% / %4.1f%%%s\n",
               cor, atingiu ? "[OK]" : "[! ]", pct_rec, meta_percentual, COR_RESET);
    }

    printf("\n");
    free(meses);
}
