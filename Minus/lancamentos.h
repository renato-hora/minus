#ifndef LANCAMENTOS_H
#define LANCAMENTOS_H

#include <stddef.h>
#include "contas.h"

#define ATTR_CONCILIADO  (1u << 0)
#define ATTR_ESTORNADO   (1u << 1)
#define ATTR_AGENDADO    (1u << 2)
#define ATTR_IMPORTADO   (1u << 3)
#define ATTR_REVISAO     (1u << 4)

typedef struct Partida Partida;
typedef struct Lancamento Lancamento;
typedef struct Colecao_Lancamentos Colecao_Lancamentos;

Partida *Partida_Criar(const char *codigo_conta, Tipo_Partida tipo, unsigned long long valor_centavos);

void Partida_Destruir(Partida *p);

Lancamento *Lancamento_Criar(int id, const char *data_hora, const char *descricao);

int Lancamento_Adicionar_Partida(Lancamento *l, Partida *p);

void Lancamento_Destruir(Lancamento *l);

int Lancamento_Validar_Regra_Ouro(const Lancamento *l);

void Lancamento_Definir_Atributos(Lancamento *l, unsigned int mascara);

void Lancamento_Adicionar_Atributo(Lancamento *l, unsigned int flag);

void Lancamento_Remover_Atributo(Lancamento *l, unsigned int flag);

void Lancamento_Alternar_Atributo(Lancamento *l, unsigned int flag);

int Lancamento_Possui_Atributo(const Lancamento *l, unsigned int flag);

unsigned int Lancamento_Obter_Atributos(const Lancamento *l);

void Lancamento_Formatar_Atributos(const Lancamento *l, char *destino, size_t tamanho);

Colecao_Lancamentos *Colecao_Lancamentos_Criar(void);

void Colecao_Lancamentos_Destruir(Colecao_Lancamentos *colecao);

int Colecao_Lancamentos_Adicionar(Colecao_Lancamentos *colecao, Lancamento *l);

int Colecao_Lancamentos_Obter_Quantidade(const Colecao_Lancamentos *colecao);

Lancamento *Colecao_Lancamentos_Obter_Indice(const Colecao_Lancamentos *colecao, int indice);

int Lancamento_Obter_Id(const Lancamento *l);

const char *Lancamento_Obter_Data_Hora(const Lancamento *l);

const char *Lancamento_Obter_Descricao(const Lancamento *l);

int Lancamento_Obter_Quantidade_Partidas(const Lancamento *l);

Partida *Lancamento_Obter_Partida_Indice(const Lancamento *l, int indice);

const char *Partida_Obter_Codigo_Conta(const Partida *p);

Tipo_Partida Partida_Obter_Tipo(const Partida *p);

unsigned long long Partida_Obter_Valor_Centavos(const Partida *p);

int Colecao_Lancamentos_Inserir_Na_Posicao(Colecao_Lancamentos *colecao, Lancamento *l, int posicao);

Lancamento *Colecao_Lancamentos_Remover_Da_Posicao(Colecao_Lancamentos *colecao, int posicao);

Lancamento *Colecao_Lancamentos_Substituir_Na_Posicao(Colecao_Lancamentos *colecao, int posicao, Lancamento *novo);

int Colecao_Lancamentos_Buscar_Posicao_Por_Id(const Colecao_Lancamentos *colecao, int id);

#endif
