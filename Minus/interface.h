#ifndef INTERFACE_H
#define INTERFACE_H
#include <stddef.h>
#include "contas.h"
#include "lancamentos.h"
#include "historico.h"

void Limpar_Buffer(void);

void Limpar_Tela(void);

void Esperar(double segundos);

int Ler_Valor_Centavos(unsigned long long *centavos_out);

void Obter_Data_Hora_Atual(char *destino_string, size_t tamanho_maximo);

int Menu_Principal(Conta **categorias, Colecao_Lancamentos *colecao, Historico_Operacoes *historico);

void Menu_Criar_Conta(Conta **categorias, int quantidade_categorias);

void Menu_Registrar_Lancamento(Conta **categorias, int quantidade_categorias, Colecao_Lancamentos *colecao, Historico_Operacoes *historico);

void Menu_Editar_Lancamento(Conta **categorias, int quantidade_categorias, Colecao_Lancamentos *colecao, Historico_Operacoes *historico);

void Menu_Remover_Lancamento(Conta **categorias, int quantidade_categorias, Colecao_Lancamentos *colecao, Historico_Operacoes *historico);

void Menu_Desfazer_Operacao(Conta **categorias, int quantidade_categorias, Colecao_Lancamentos *colecao, Historico_Operacoes *historico);

void Menu_Refazer_Operacao(Conta **categorias, int quantidade_categorias, Colecao_Lancamentos *colecao, Historico_Operacoes *historico);

void Menu_Listar_Lancamentos(const Colecao_Lancamentos *colecao);

void Menu_Exibir_Saldo(Conta **categorias, int quantidade_categorias);

int Colecao_Lancamentos_Inserir_Na_Posicao(Colecao_Lancamentos *colecao, Lancamento *l, int posicao);

Lancamento *Colecao_Lancamentos_Remover_Da_Posicao(Colecao_Lancamentos *colecao, int posicao);

Lancamento *Colecao_Lancamentos_Substituir_Na_Posicao(Colecao_Lancamentos *colecao, int posicao, Lancamento *novo);

int Colecao_Lancamentos_Buscar_Posicao_Por_Id(const Colecao_Lancamentos *colecao, int id);

#endif
