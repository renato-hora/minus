#ifndef RELATORIO_INVESTIMENTOS_H
#define RELATORIO_INVESTIMENTOS_H

#include "contas.h"
#include "lancamentos.h"

typedef struct Relatorio_Investimentos Relatorio_Investimentos;

Relatorio_Investimentos *Relatorio_Investimentos_Gerar(const Conta *raiz_ativo,
                                                       const Conta *raiz_passivo,
                                                       const Conta *conta_filtro,
                                                       const Colecao_Lancamentos *colecao);

void Relatorio_Investimentos_Destruir(Relatorio_Investimentos *rel);

int Relatorio_Investimentos_Obter_Quantidade_Ativos(const Relatorio_Investimentos *rel);

const Conta *Relatorio_Investimentos_Obter_Ativo_Conta(const Relatorio_Investimentos *rel, int indice);

long long Relatorio_Investimentos_Obter_Ativo_Saldo(const Relatorio_Investimentos *rel, int indice);

double Relatorio_Investimentos_Obter_Ativo_Percentual(const Relatorio_Investimentos *rel, int indice);

long long Relatorio_Investimentos_Obter_Total_Ativos(const Relatorio_Investimentos *rel);

long long Relatorio_Investimentos_Obter_Total_Passivos(const Relatorio_Investimentos *rel);

long long Relatorio_Investimentos_Obter_Patrimonio_Liquido(const Relatorio_Investimentos *rel);

const Conta *Relatorio_Investimentos_Obter_Conta_Filtro(const Relatorio_Investimentos *rel);

int Relatorio_Investimentos_Obter_Quantidade_Carteira(const Relatorio_Investimentos *rel);

const Conta *Relatorio_Investimentos_Obter_Carteira_Conta(const Relatorio_Investimentos *rel, int indice);

long long Relatorio_Investimentos_Obter_Carteira_Capital_Investido(const Relatorio_Investimentos *rel, int indice);

long long Relatorio_Investimentos_Obter_Carteira_Valor_Atual(const Relatorio_Investimentos *rel, int indice);

long long Relatorio_Investimentos_Obter_Carteira_Rendimento(const Relatorio_Investimentos *rel, int indice);

double Relatorio_Investimentos_Obter_Carteira_Rentabilidade(const Relatorio_Investimentos *rel, int indice);

long long Relatorio_Investimentos_Obter_Total_Carteira_Saldo_Inicial(const Relatorio_Investimentos *rel);

long long Relatorio_Investimentos_Obter_Total_Carteira_Aportado(const Relatorio_Investimentos *rel);

long long Relatorio_Investimentos_Obter_Total_Carteira_Capital_Investido(const Relatorio_Investimentos *rel);

long long Relatorio_Investimentos_Obter_Total_Carteira_Valor_Atual(const Relatorio_Investimentos *rel);

long long Relatorio_Investimentos_Obter_Total_Carteira_Rendimento(const Relatorio_Investimentos *rel);

double Relatorio_Investimentos_Obter_Total_Carteira_Rentabilidade(const Relatorio_Investimentos *rel);

int Relatorio_Investimentos_Obter_Quantidade_Meses(const Relatorio_Investimentos *rel);

const char *Relatorio_Investimentos_Obter_Mes_Rotulo(const Relatorio_Investimentos *rel, int indice);

long long Relatorio_Investimentos_Obter_Mes_Receita(const Relatorio_Investimentos *rel, int indice);

long long Relatorio_Investimentos_Obter_Mes_Despesa(const Relatorio_Investimentos *rel, int indice);

long long Relatorio_Investimentos_Obter_Mes_Poupado(const Relatorio_Investimentos *rel, int indice);

long long Relatorio_Investimentos_Obter_Mes_Aportado(const Relatorio_Investimentos *rel, int indice);

long long Relatorio_Investimentos_Calcular_Meta_Mes(const Relatorio_Investimentos *rel, int indice,
                                                    double meta_percentual);

#endif
