#ifndef HISTORICO_H
#define HISTORICO_H

#include "contas.h"
#include "lancamentos.h"
#include "agendamentos.h"

typedef struct Historico_Operacoes Historico_Operacoes;

Historico_Operacoes *Historico_Operacoes_Criar(void);

void Historico_Operacoes_Destruir(Historico_Operacoes *historico);

void Historico_Operacoes_Registrar_Inclusao(Historico_Operacoes *historico, Lancamento *lancamento_criado,
                                            int posicao_colecao);

void Historico_Operacoes_Registrar_Edicao(Historico_Operacoes *historico, Lancamento *lancamento_anterior,
                                          Lancamento *lancamento_atualizado, int posicao_colecao);

void Historico_Operacoes_Registrar_Remocao(Historico_Operacoes *historico, Lancamento *lancamento_removido,
                                           int posicao_colecao);

void Historico_Operacoes_Registrar_Inclusao_Agendamento(Historico_Operacoes *historico,
                                                        Lancamento *lancamento_criado);

void Historico_Operacoes_Registrar_Edicao_Agendamento(Historico_Operacoes *historico,
                                                      Lancamento *lancamento_anterior,
                                                      Lancamento *lancamento_atualizado);

void Historico_Operacoes_Registrar_Remocao_Agendamento(Historico_Operacoes *historico,
                                                       Lancamento *lancamento_removido);

void Historico_Operacoes_Registrar_Efetivacao(Historico_Operacoes *historico, Lancamento *lancamento_efetivado,
                                              int posicao_colecao);

int Historico_Operacoes_Desfazer_Ultima(Historico_Operacoes *historico, Conta **categorias, int quantidade_categorias,
                                        Colecao_Lancamentos *colecao, Fila_Agendamentos *agendamentos);

int Historico_Operacoes_Refazer_Ultima(Historico_Operacoes *historico, Conta **categorias, int quantidade_categorias,
                                       Colecao_Lancamentos *colecao, Fila_Agendamentos *agendamentos);

#endif
