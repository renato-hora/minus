#ifndef CONTAS_H
#define CONTAS_H

#include "tipos.h"

void Criar_Conta(Conta *contas, int quantidade_contas);
Conta *Buscar_Conta(Conta *contas, int quantidade_contas, const char *codigo_hierarquico);
void Exibir_Saldo(Conta *contas, int quantidade_contas);
void Liberar_Contas(Conta *conta, int eh_conta_raiz);
void Atualizar_Saldos_Lancamento(Conta *contas, int quantidade_contas, const Partida *partidas,
                                 int quantidade_partidas);

#endif
