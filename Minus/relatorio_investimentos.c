#include <stdlib.h>
#include <string.h>
#include "relatorio_investimentos.h"

typedef struct {
    const Conta *conta;
    long long saldo_centavos;
    double percentual;
} Item_Ativo;

typedef struct {
    const Conta *conta;
    long long saldo_inicial_centavos;
    long long aportado_centavos;
    long long valor_atual_centavos;
    long long rendimento_centavos;
    double rentabilidade_pct;
} Item_Carteira;

typedef struct {
    char mes[8];
    long long receita_centavos;
    long long despesa_centavos;
    long long aportado_centavos;
} Resumo_Mensal;

typedef struct {
    long long saldo_inicial_centavos;
    long long aportado_centavos;
    long long rendimento_centavos;
} Fluxo_Classificado;

struct Relatorio_Investimentos {
    Item_Ativo *ativos;
    int qtd_ativos;
    long long total_ativos_centavos;
    long long total_passivos_centavos;
    long long patrimonio_liq_centavos;

    const Conta *conta_filtro;
    Item_Carteira *carteira;
    int qtd_carteira;
    long long total_carteira_saldo_inicial;
    long long total_carteira_aportado;
    long long total_carteira_valor_atual;
    long long total_carteira_rendimento;
    double total_carteira_rentabilidade;

    Resumo_Mensal *meses;
    int qtd_meses;
    int cap_meses;
};

static long long arredondar_centavos(double x) {
    return (x >= 0.0) ? (long long) (x + 0.5) : (long long) (x - 0.5);
}

static int codigo_pertence_subarvore(const char *codigo, const char *prefixo) {
    if (!codigo || !prefixo) return 0;
    size_t len = strlen(prefixo);
    if (strncmp(codigo, prefixo, len) != 0) return 0;
    return codigo[len] == '\0' || codigo[len] == '.';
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

static int buscar_ou_criar_mes(Relatorio_Investimentos *rel, const char *mes_str) {
    for (int i = rel->qtd_meses - 1; i >= 0; i--) {
        if (strcmp(rel->meses[i].mes, mes_str) == 0) return i;
    }

    if (rel->qtd_meses == rel->cap_meses) {
        int nova_cap = (rel->cap_meses == 0) ? 8 : (rel->cap_meses * 2);
        Resumo_Mensal *temp = (Resumo_Mensal *) realloc(rel->meses, (size_t) nova_cap * sizeof(Resumo_Mensal));
        if (!temp) return -1;
        rel->meses = temp;
        rel->cap_meses = nova_cap;
    }

    int idx = rel->qtd_meses++;
    strncpy(rel->meses[idx].mes, mes_str, 7);
    rel->meses[idx].mes[7] = '\0';
    rel->meses[idx].receita_centavos = 0;
    rel->meses[idx].despesa_centavos = 0;
    rel->meses[idx].aportado_centavos = 0;
    return idx;
}

static Fluxo_Classificado classificar_fluxo_lancamento(const Lancamento *l, const char *prefixo_alvo) {
    Fluxo_Classificado fluxo = {0, 0, 0};
    if (!l || !prefixo_alvo) return fluxo;

    int qtd_p = Lancamento_Obter_Quantidade_Partidas(l);
    long long delta_alvo = 0;

    for (int j = 0; j < qtd_p; j++) {
        const Partida *p = Lancamento_Obter_Partida_Indice(l, j);
        if (!p) continue;
        const char *cod = Partida_Obter_Codigo_Conta(p);
        if (!cod) continue;

        if (codigo_pertence_subarvore(cod, prefixo_alvo)) {
            long long val = (long long) Partida_Obter_Valor_Centavos(p);
            delta_alvo += (Partida_Obter_Tipo(p) == DEBITO) ? val : -val;
        }
    }

    if (delta_alvo == 0) return fluxo;

    Tipo_Partida lado_oposto = (delta_alvo > 0) ? CREDITO : DEBITO;
    long long op_res = 0;
    long long op_pl = 0;
    long long op_ap = 0;

    for (int j = 0; j < qtd_p; j++) {
        const Partida *p = Lancamento_Obter_Partida_Indice(l, j);
        if (!p || Partida_Obter_Tipo(p) != lado_oposto) continue;
        const char *cod = Partida_Obter_Codigo_Conta(p);
        if (!cod || codigo_pertence_subarvore(cod, prefixo_alvo)) continue;

        long long val = (long long) Partida_Obter_Valor_Centavos(p);
        if (cod[0] == '3' || cod[0] == '4') {
            op_res += val;
        } else if (cod[0] == '5') {
            op_pl += val;
        } else if (cod[0] == '1' || cod[0] == '2') {
            op_ap += val;
        }
    }

    long long total_op = op_res + op_pl + op_ap;
    if (total_op == 0) {
        fluxo.aportado_centavos = delta_alvo;
        return fluxo;
    }

    if (op_res == 0 && op_pl > 0) {
        fluxo.saldo_inicial_centavos = delta_alvo;
        return fluxo;
    }

    if (op_res == 0 && op_pl == 0) {
        fluxo.aportado_centavos = delta_alvo;
        return fluxo;
    }

    if (op_ap == 0 && op_pl == 0) {
        fluxo.rendimento_centavos = delta_alvo;
        return fluxo;
    }

    long long alvo = (delta_alvo > 0) ? delta_alvo : -delta_alvo;
    long long sinal = (delta_alvo > 0) ? 1 : -1;

    if (total_op == alvo) {
        fluxo.rendimento_centavos = sinal * op_res;
        fluxo.saldo_inicial_centavos = sinal * op_pl;
        fluxo.aportado_centavos = sinal * op_ap;
        return fluxo;
    }

    long long parte_res = arredondar_centavos(((double) alvo * (double) op_res) / (double) total_op);
    long long parte_pl = arredondar_centavos(((double) alvo * (double) op_pl) / (double) total_op);
    if (parte_res + parte_pl > alvo) parte_pl = alvo - parte_res;
    long long parte_ap = alvo - parte_res - parte_pl;

    fluxo.rendimento_centavos = sinal * parte_res;
    fluxo.saldo_inicial_centavos = sinal * parte_pl;
    fluxo.aportado_centavos = sinal * parte_ap;
    return fluxo;
}

static int preencher_distribuicao_ativos(Relatorio_Investimentos *rel,
                                         const Conta *raiz_ativo,
                                         const Conta *raiz_passivo) {
    const Conta **folhas = NULL;
    int qtd = 0;
    int cap = 0;
    if (!coletar_contas_folha(raiz_ativo, &folhas, &qtd, &cap)) {
        free(folhas);
        return 0;
    }

    if (qtd > 0) {
        rel->ativos = (Item_Ativo *) malloc((size_t) qtd * sizeof(Item_Ativo));
        if (!rel->ativos) {
            free(folhas);
            return 0;
        }
        rel->qtd_ativos = qtd;

        long long soma_positivos = 0;
        for (int i = 0; i < qtd; i++) {
            rel->ativos[i].conta = folhas[i];
            rel->ativos[i].saldo_centavos = Conta_Calcular_Saldo_Centavos(folhas[i]);
            rel->ativos[i].percentual = 0.0;
            if (rel->ativos[i].saldo_centavos > 0) {
                soma_positivos += rel->ativos[i].saldo_centavos;
            }
        }

        qsort(rel->ativos, (size_t) qtd, sizeof(Item_Ativo), comparar_ativos_desc);

        if (soma_positivos > 0) {
            for (int i = 0; i < qtd; i++) {
                if (rel->ativos[i].saldo_centavos > 0) {
                    rel->ativos[i].percentual =
                            ((double) rel->ativos[i].saldo_centavos * 100.0) / (double) soma_positivos;
                }
            }
        }
    }

    free(folhas);
    rel->total_ativos_centavos = Conta_Calcular_Saldo_Centavos(raiz_ativo);
    rel->total_passivos_centavos = raiz_passivo ? Conta_Calcular_Saldo_Centavos(raiz_passivo) : 0;
    rel->patrimonio_liq_centavos = rel->total_ativos_centavos - rel->total_passivos_centavos;
    return 1;
}

static int inicializar_carteira(Relatorio_Investimentos *rel, const Conta *conta_filtro) {
    const Conta **folhas = NULL;
    int qtd = 0;
    int cap = 0;
    if (!coletar_contas_folha(conta_filtro, &folhas, &qtd, &cap)) {
        free(folhas);
        return 0;
    }

    if (qtd > 0) {
        rel->carteira = (Item_Carteira *) calloc((size_t) qtd, sizeof(Item_Carteira));
        if (!rel->carteira) {
            free(folhas);
            return 0;
        }
        rel->qtd_carteira = qtd;
        for (int i = 0; i < qtd; i++) {
            rel->carteira[i].conta = folhas[i];
            rel->carteira[i].valor_atual_centavos = Conta_Calcular_Saldo_Centavos(folhas[i]);
        }
    }

    free(folhas);
    return 1;
}

static int processar_lancamentos(Relatorio_Investimentos *rel, const Colecao_Lancamentos *colecao) {
    const char *cod_filtro = rel->conta_filtro ? Conta_Obter_Codigo(rel->conta_filtro) : NULL;
    int total = Colecao_Lancamentos_Obter_Quantidade(colecao);

    for (int i = 0; i < total; i++) {
        const Lancamento *l = Colecao_Lancamentos_Obter_Indice(colecao, i);
        if (!l) continue;

        if (rel->conta_filtro != NULL) {
            for (int k = 0; k < rel->qtd_carteira; k++) {
                const char *cod_folha = Conta_Obter_Codigo(rel->carteira[k].conta);
                Fluxo_Classificado fl = classificar_fluxo_lancamento(l, cod_folha);
                rel->carteira[k].saldo_inicial_centavos += fl.saldo_inicial_centavos;
                rel->carteira[k].aportado_centavos += fl.aportado_centavos;
                rel->carteira[k].rendimento_centavos += fl.rendimento_centavos;
            }
        }

        const char *data = Lancamento_Obter_Data_Hora(l);
        if (!data || strlen(data) < 7) continue;

        char mes_str[8];
        strncpy(mes_str, data, 7);
        mes_str[7] = '\0';

        int idx_mes = buscar_ou_criar_mes(rel, mes_str);
        if (idx_mes < 0) return 0;

        int qtd_p = Lancamento_Obter_Quantidade_Partidas(l);
        for (int j = 0; j < qtd_p; j++) {
            const Partida *p = Lancamento_Obter_Partida_Indice(l, j);
            if (!p) continue;
            const char *cod = Partida_Obter_Codigo_Conta(p);
            if (!cod) continue;

            long long val = (long long) Partida_Obter_Valor_Centavos(p);
            Tipo_Partida tp = Partida_Obter_Tipo(p);

            if (cod[0] == '3') {
                rel->meses[idx_mes].receita_centavos += (tp == CREDITO) ? val : -val;
            } else if (cod[0] == '4') {
                rel->meses[idx_mes].despesa_centavos += (tp == DEBITO) ? val : -val;
            }
        }

        if (cod_filtro != NULL) {
            Fluxo_Classificado fl_sub = classificar_fluxo_lancamento(l, cod_filtro);
            rel->meses[idx_mes].aportado_centavos += fl_sub.aportado_centavos;
        }
    }

    for (int k = 0; k < rel->qtd_carteira; k++) {
        Item_Carteira *it = &rel->carteira[k];
        long long capital = it->saldo_inicial_centavos + it->aportado_centavos;
        it->rentabilidade_pct = (capital > 0)
                                    ? (((double) it->rendimento_centavos * 100.0) / (double) capital)
                                    : 0.0;

        rel->total_carteira_saldo_inicial += it->saldo_inicial_centavos;
        rel->total_carteira_aportado += it->aportado_centavos;
        rel->total_carteira_valor_atual += it->valor_atual_centavos;
        rel->total_carteira_rendimento += it->rendimento_centavos;
    }

    long long capital_total = rel->total_carteira_saldo_inicial + rel->total_carteira_aportado;
    rel->total_carteira_rentabilidade = (capital_total > 0)
                                            ? (((double) rel->total_carteira_rendimento * 100.0) /
                                               (double) capital_total)
                                            : 0.0;

    return 1;
}

Relatorio_Investimentos *Relatorio_Investimentos_Gerar(const Conta *raiz_ativo,
                                                       const Conta *raiz_passivo,
                                                       const Conta *conta_filtro,
                                                       const Colecao_Lancamentos *colecao) {
    if (!raiz_ativo || !colecao) return NULL;

    Relatorio_Investimentos *rel = (Relatorio_Investimentos *) calloc(1, sizeof(struct Relatorio_Investimentos));
    if (!rel) return NULL;

    rel->conta_filtro = conta_filtro;

    if (!preencher_distribuicao_ativos(rel, raiz_ativo, raiz_passivo)) {
        Relatorio_Investimentos_Destruir(rel);
        return NULL;
    }

    if (conta_filtro != NULL && !inicializar_carteira(rel, conta_filtro)) {
        Relatorio_Investimentos_Destruir(rel);
        return NULL;
    }

    if (!processar_lancamentos(rel, colecao)) {
        Relatorio_Investimentos_Destruir(rel);
        return NULL;
    }

    return rel;
}

void Relatorio_Investimentos_Destruir(Relatorio_Investimentos *rel) {
    if (!rel) return;
    free(rel->ativos);
    free(rel->carteira);
    free(rel->meses);
    free(rel);
}

int Relatorio_Investimentos_Obter_Quantidade_Ativos(const Relatorio_Investimentos *rel) {
    return rel ? rel->qtd_ativos : 0;
}

const Conta *Relatorio_Investimentos_Obter_Ativo_Conta(const Relatorio_Investimentos *rel, int indice) {
    if (!rel || indice < 0 || indice >= rel->qtd_ativos) return NULL;
    return rel->ativos[indice].conta;
}

long long Relatorio_Investimentos_Obter_Ativo_Saldo(const Relatorio_Investimentos *rel, int indice) {
    if (!rel || indice < 0 || indice >= rel->qtd_ativos) return 0;
    return rel->ativos[indice].saldo_centavos;
}

double Relatorio_Investimentos_Obter_Ativo_Percentual(const Relatorio_Investimentos *rel, int indice) {
    if (!rel || indice < 0 || indice >= rel->qtd_ativos) return 0.0;
    return rel->ativos[indice].percentual;
}

long long Relatorio_Investimentos_Obter_Total_Ativos(const Relatorio_Investimentos *rel) {
    return rel ? rel->total_ativos_centavos : 0;
}

long long Relatorio_Investimentos_Obter_Total_Passivos(const Relatorio_Investimentos *rel) {
    return rel ? rel->total_passivos_centavos : 0;
}

long long Relatorio_Investimentos_Obter_Patrimonio_Liquido(const Relatorio_Investimentos *rel) {
    return rel ? rel->patrimonio_liq_centavos : 0;
}

const Conta *Relatorio_Investimentos_Obter_Conta_Filtro(const Relatorio_Investimentos *rel) {
    return rel ? rel->conta_filtro : NULL;
}

int Relatorio_Investimentos_Obter_Quantidade_Carteira(const Relatorio_Investimentos *rel) {
    return rel ? rel->qtd_carteira : 0;
}

const Conta *Relatorio_Investimentos_Obter_Carteira_Conta(const Relatorio_Investimentos *rel, int indice) {
    if (!rel || indice < 0 || indice >= rel->qtd_carteira) return NULL;
    return rel->carteira[indice].conta;
}

long long Relatorio_Investimentos_Obter_Carteira_Capital_Investido(const Relatorio_Investimentos *rel, int indice) {
    if (!rel || indice < 0 || indice >= rel->qtd_carteira) return 0;
    return rel->carteira[indice].saldo_inicial_centavos + rel->carteira[indice].aportado_centavos;
}

long long Relatorio_Investimentos_Obter_Carteira_Valor_Atual(const Relatorio_Investimentos *rel, int indice) {
    if (!rel || indice < 0 || indice >= rel->qtd_carteira) return 0;
    return rel->carteira[indice].valor_atual_centavos;
}

long long Relatorio_Investimentos_Obter_Carteira_Rendimento(const Relatorio_Investimentos *rel, int indice) {
    if (!rel || indice < 0 || indice >= rel->qtd_carteira) return 0;
    return rel->carteira[indice].rendimento_centavos;
}

double Relatorio_Investimentos_Obter_Carteira_Rentabilidade(const Relatorio_Investimentos *rel, int indice) {
    if (!rel || indice < 0 || indice >= rel->qtd_carteira) return 0.0;
    return rel->carteira[indice].rentabilidade_pct;
}

long long Relatorio_Investimentos_Obter_Total_Carteira_Saldo_Inicial(const Relatorio_Investimentos *rel) {
    return rel ? rel->total_carteira_saldo_inicial : 0;
}

long long Relatorio_Investimentos_Obter_Total_Carteira_Aportado(const Relatorio_Investimentos *rel) {
    return rel ? rel->total_carteira_aportado : 0;
}

long long Relatorio_Investimentos_Obter_Total_Carteira_Capital_Investido(const Relatorio_Investimentos *rel) {
    return rel ? (rel->total_carteira_saldo_inicial + rel->total_carteira_aportado) : 0;
}

long long Relatorio_Investimentos_Obter_Total_Carteira_Valor_Atual(const Relatorio_Investimentos *rel) {
    return rel ? rel->total_carteira_valor_atual : 0;
}

long long Relatorio_Investimentos_Obter_Total_Carteira_Rendimento(const Relatorio_Investimentos *rel) {
    return rel ? rel->total_carteira_rendimento : 0;
}

double Relatorio_Investimentos_Obter_Total_Carteira_Rentabilidade(const Relatorio_Investimentos *rel) {
    return rel ? rel->total_carteira_rentabilidade : 0.0;
}

int Relatorio_Investimentos_Obter_Quantidade_Meses(const Relatorio_Investimentos *rel) {
    return rel ? rel->qtd_meses : 0;
}

const char *Relatorio_Investimentos_Obter_Mes_Rotulo(const Relatorio_Investimentos *rel, int indice) {
    if (!rel || indice < 0 || indice >= rel->qtd_meses) return NULL;
    return rel->meses[indice].mes;
}

long long Relatorio_Investimentos_Obter_Mes_Receita(const Relatorio_Investimentos *rel, int indice) {
    if (!rel || indice < 0 || indice >= rel->qtd_meses) return 0;
    return rel->meses[indice].receita_centavos;
}

long long Relatorio_Investimentos_Obter_Mes_Despesa(const Relatorio_Investimentos *rel, int indice) {
    if (!rel || indice < 0 || indice >= rel->qtd_meses) return 0;
    return rel->meses[indice].despesa_centavos;
}

long long Relatorio_Investimentos_Obter_Mes_Poupado(const Relatorio_Investimentos *rel, int indice) {
    if (!rel || indice < 0 || indice >= rel->qtd_meses) return 0;
    return rel->meses[indice].receita_centavos - rel->meses[indice].despesa_centavos;
}

long long Relatorio_Investimentos_Obter_Mes_Aportado(const Relatorio_Investimentos *rel, int indice) {
    if (!rel || indice < 0 || indice >= rel->qtd_meses) return 0;
    return rel->meses[indice].aportado_centavos;
}

long long Relatorio_Investimentos_Calcular_Meta_Mes(const Relatorio_Investimentos *rel, int indice,
                                                    double meta_percentual) {
    if (!rel || indice < 0 || indice >= rel->qtd_meses || meta_percentual <= 0.0) return 0;
    long long rec = rel->meses[indice].receita_centavos;
    if (rec <= 0) return 0;
    return arredondar_centavos((double) rec * (meta_percentual / 100.0));
}
