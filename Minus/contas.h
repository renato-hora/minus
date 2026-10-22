#ifndef CONTAS_H
#define CONTAS_H

#include "tipos.h"


typedef struct Conta Conta;


Conta *Conta_Criar(const char *codigo, const char *nome, Tipo_Conta tipo);

void Conta_Destruir(Conta *conta);


int Conta_Adicionar_Filha(Conta *pai, Conta *filha);

Conta *Conta_Buscar_Subconta(Conta *raiz, const char *codigo_hierarquico);

void Conta_Atualizar_Saldo(Conta *conta, long long valor_centavos, Tipo_Partida tipo);


long long Conta_Calcular_Saldo_Centavos(const Conta *conta);

void Conta_Exibir_Hierarquia(const Conta *conta, int nivel_hierarquia);


const char *Conta_Obter_Codigo(const Conta *conta);

const char *Conta_Obter_Nome(const Conta *conta);

Tipo_Conta Conta_Obter_Tipo(const Conta *conta);

int Conta_Obter_Quantidade_Filhas(const Conta *conta);

Conta *Conta_Obter_Filha_Indice(const Conta *conta, int indice);


#endif
