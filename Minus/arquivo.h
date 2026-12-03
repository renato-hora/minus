#ifndef ARQUIVO_H
#define ARQUIVO_H

#include "contas.h"
#include "busca.h"
#include "lancamentos.h"
#include "agendamentos.h"

#define ARQUIVO_OK 1
#define ARQUIVO_INEXISTENTE 0
#define ARQUIVO_ERRO -1

int Arquivo_Salvar(const char *caminho, Conta **categorias, int quantidade_categorias,
                   const Colecao_Lancamentos *colecao, const Fila_Agendamentos *agendamentos,
                   const char *data_atual);

int Arquivo_Carregar(const char *caminho, Conta **categorias, int quantidade_categorias,
                     Tabela_Contas *tabela, Colecao_Lancamentos *colecao,
                     Fila_Agendamentos *agendamentos, char *data_atual);

#endif
