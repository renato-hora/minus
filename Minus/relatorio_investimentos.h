#ifndef RELATORIO_INVESTIMENTOS_H
#define RELATORIO_INVESTIMENTOS_H

#include "contas.h"
#include "lancamentos.h"

void Relatorio_Exibir_Distribuicao_Ativos(const Conta *raiz_ativo, const Conta *raiz_passivo);

void Relatorio_Exibir_Resumo_Geral_Mensal(const Conta *raiz_ativo, const Colecao_Lancamentos *colecao,
                                          long long meta_centavos, double meta_percentual);

void Relatorio_Exibir_Carteira_Investimentos(const Conta *conta_invest, const Colecao_Lancamentos *colecao,
                                             long long meta_centavos);

void Relatorio_Exibir_Aportes_Mensais(const char *codigo_invest, const Colecao_Lancamentos *colecao,
                                      double meta_percentual);

#endif
