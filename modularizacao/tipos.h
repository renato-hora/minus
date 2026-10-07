#ifndef TIPOS_H
#define TIPOS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef enum { SAIR, CONTINUAR } Estado_Programa;

typedef enum { SEM_VALOR, COM_VALOR } Tipo_Conta;

typedef enum { DEBITO, CREDITO } Tipo_Partida;


typedef struct Conta {
    long long valor_centavos;
    struct Conta **contas_filhas;
    Tipo_Conta tipo;
    int quantidade_filhas;
    int capacidade;
    char *nome;
    char *codigo_hierarquico;
} Conta;

typedef struct Partida {
    unsigned long long valor_centavos;
    Tipo_Partida tipo;
    char codigo_conta[64];
} Partida;

typedef struct Lancamento {
    Partida *partidas;
    int identificador;
    int quantidade_partidas;
    char *descricao;
    char data_hora[20];
} Lancamento;

#endif
