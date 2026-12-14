#ifndef RELATORIO_DESPESAS_H
#define RELATORIO_DESPESAS_H

#include "contas.h"
#include "lancamentos.h"

int Relatorio_Exibir_Despesas_Por_Categoria(const Conta *raiz_despesa,
                                            const Colecao_Lancamentos *colecao,
                                            const char *data_inicial,
                                            const char *data_final);

#endif
