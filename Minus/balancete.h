#ifndef BALANCETE_H
#define BALANCETE_H

#include "contas.h"
#include "lancamentos.h"

typedef struct Balancete Balancete;

Balancete *Balancete_Gerar(Conta **categorias, int quantidade_categorias,
                           const Colecao_Lancamentos *colecao,
                           const char *data_inicial, const char *data_final);

void Balancete_Destruir(Balancete *b);

int Balancete_Obter_Quantidade_Linhas(const Balancete *b);

const Conta *Balancete_Obter_Conta(const Balancete *b, int indice);

int Balancete_Obter_Nivel(const Balancete *b, int indice);

unsigned long long Balancete_Obter_Debitos(const Balancete *b, int indice);

unsigned long long Balancete_Obter_Creditos(const Balancete *b, int indice);

unsigned long long Balancete_Obter_Saldo_Devedor(const Balancete *b, int indice);

unsigned long long Balancete_Obter_Saldo_Credor(const Balancete *b, int indice);

unsigned long long Balancete_Obter_Total_Debitos(const Balancete *b);

unsigned long long Balancete_Obter_Total_Creditos(const Balancete *b);

unsigned long long Balancete_Obter_Total_Saldos_Devedores(const Balancete *b);

unsigned long long Balancete_Obter_Total_Saldos_Credores(const Balancete *b);

int Balancete_Obter_Partidas_Ignoradas(const Balancete *b);

int Balancete_Fecha(const Balancete *b);

#endif
