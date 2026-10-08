#ifndef LANCAMENTOS_H
#define LANCAMENTOS_H

#include "tipos.h"

void Listar_Lancamentos(const Lancamento *lancamentos, int quantidade);

void Registrar_Lancamentos(Conta *contas, int quantidade_contas, Lancamento **lancamentos, int *quantidade,
                           int *capacidade);

void Liberar_Lancamentos(Lancamento *lancamentos, int quantidade);

#endif
