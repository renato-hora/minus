#ifndef EXTRATO_H
#define EXTRATO_H

#include "lancamentos.h"
#include "contas.h"

typedef struct Extrato Extrato;

Extrato *Extrato_Criar(const Colecao_Lancamentos *colecao, const char *codigo_conta);

Extrato *Extrato_Criar_Periodo(const Colecao_Lancamentos *colecao,
                               const Conta *conta,
                               const char *data_inicial,
                               const char *data_final);

int Extrato_Quantidade(const Extrato *e);

const Lancamento *Extrato_Obter_Lancamento(const Extrato *e, int indice);

long long Extrato_Obter_Variacao_Conta(const Extrato *e, int indice);

long long Extrato_Obter_Saldo_Acumulado(const Extrato *e, int indice);

int Extrato_Avancar(Extrato *e);

int Extrato_Voltar(Extrato *e);

const Lancamento *Extrato_Atual(const Extrato *e);

void Extrato_Destruir(Extrato *e);

#endif
