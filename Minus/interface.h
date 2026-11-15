#ifndef INTERFACE_H
#define INTERFACE_H
#include <stddef.h>
#include "contas.h"
#include "lancamentos.h"
#include "historico.h"
#include "agendamentos.h"

void Limpar_Buffer(void);

void Limpar_Tela(void);

void Esperar(double segundos);

int Ler_Valor_Centavos(unsigned long long *centavos_out);

void Obter_Data_Hora_Atual(char *destino_string, size_t tamanho_maximo);

int Ler_Data(char *destino, size_t tamanho);

int Menu_Principal(Conta **categorias, Colecao_Lancamentos *colecao, Historico_Operacoes *historico,
                   Fila_Agendamentos *agendamentos, char *data_atual);

void Menu_Criar_Conta(Conta **categorias, int quantidade_categorias);

void Menu_Registrar_Lancamento(Conta **categorias, int quantidade_categorias, Colecao_Lancamentos *colecao,
                               Historico_Operacoes *historico, Fila_Agendamentos *agendamentos,
                               const char *data_atual);

void Menu_Editar_Lancamento(Conta **categorias, int quantidade_categorias, Colecao_Lancamentos *colecao,
                            Historico_Operacoes *historico, Fila_Agendamentos *agendamentos);

void Menu_Remover_Lancamento(Conta **categorias, int quantidade_categorias, Colecao_Lancamentos *colecao,
                             Historico_Operacoes *historico, Fila_Agendamentos *agendamentos);

void Menu_Desfazer_Operacao(Conta **categorias, int quantidade_categorias, Colecao_Lancamentos *colecao,
                            Historico_Operacoes *historico, Fila_Agendamentos *agendamentos);

void Menu_Refazer_Operacao(Conta **categorias, int quantidade_categorias, Colecao_Lancamentos *colecao,
                           Historico_Operacoes *historico, Fila_Agendamentos *agendamentos);

void Menu_Listar_Lancamentos(const Colecao_Lancamentos *colecao);

void Menu_Exibir_Saldo(Conta **categorias, int quantidade_categorias);

void Menu_Listar_Agendamentos(const Fila_Agendamentos *agendamentos);

void Menu_Avancar_Data(Conta **categorias, int quantidade_categorias, Colecao_Lancamentos *colecao,
                       Historico_Operacoes *historico, Fila_Agendamentos *agendamentos, char *data_atual);

#endif