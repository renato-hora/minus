#ifndef AGENDAMENTOS_H
#define AGENDAMENTOS_H

#include "lancamentos.h"

typedef struct Fila_Agendamentos Fila_Agendamentos;

Fila_Agendamentos *Fila_Agendamentos_Criar(void);

void Fila_Agendamentos_Destruir(Fila_Agendamentos *fila);

int Fila_Agendamentos_Enfileirar(Fila_Agendamentos *fila, Lancamento *lancamento);

Lancamento *Fila_Agendamentos_Desenfileirar(Fila_Agendamentos *fila);

Lancamento *Fila_Agendamentos_Inicio(const Fila_Agendamentos *fila);

int Fila_Agendamentos_Obter_Quantidade(const Fila_Agendamentos *fila);

Lancamento *Fila_Agendamentos_Obter_Indice(const Fila_Agendamentos *fila, int indice);

int Fila_Agendamentos_Buscar_Posicao_Por_Id(const Fila_Agendamentos *fila, int id);

Lancamento *Fila_Agendamentos_Remover_Da_Posicao(Fila_Agendamentos *fila, int posicao);

int Fila_Agendamentos_Remover_Lancamento(Fila_Agendamentos *fila, const Lancamento *lancamento);

#endif
