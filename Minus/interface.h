#ifndef INTERFACE_H
#define INTERFACE_H

#include <stddef.h>

#include "tipos.h"

void Limpar_Buffer();

void Limpar_Tela();

void Esperar(double segundos);

int Ler_Valor_Centavos(unsigned long long *centavos_out);

void Obter_Data_Hora_Atual(char *destino_string, size_t tamanho_maximo);

int Menu(Conta *contas, Lancamento **lancamentos, int *quantidade, int *capacidade);

#endif
