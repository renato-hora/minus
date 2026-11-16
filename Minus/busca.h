#ifndef BUSCA_H
#define BUSCA_H

#include "contas.h"

typedef struct Tabela_Contas Tabela_Contas;

Tabela_Contas *Tabela_Contas_Criar(int capacidade);

void Tabela_Contas_Destruir(Tabela_Contas *tabela);

int Tabela_Contas_Inserir(Tabela_Contas *tabela, Conta *conta);

Conta *Tabela_Contas_Buscar(const Tabela_Contas *tabela, const char *codigo);

#endif
