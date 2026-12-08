#ifndef EXTRATO_H
#define EXTRATO_H

#include "lancamentos.h"

typedef struct Extrato Extrato;

Extrato *Extrato_Criar(const Colecao_Lancamentos *colecao, const char *codigo_conta);

int Extrato_Avancar(Extrato *e);

int Extrato_Voltar(Extrato *e);

const Lancamento *Extrato_Atual(const Extrato *e);

void Extrato_Destruir(Extrato *e);

#endif
