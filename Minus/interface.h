#ifndef INTERFACE_H
#define INTERFACE_H
#include <stddef.h>
#include "contas.h"
#include "lancamentos.h"
#include "historico.h"
#include "agendamentos.h"
#include "busca.h"

void Limpar_Buffer(void);

void Limpar_Tela(void);

void Esperar(double segundos);

int Ler_Valor_Centavos(unsigned long long *centavos_out);

void Obter_Data_Hora_Atual(char *destino_string, size_t tamanho_maximo);

int Ler_Data(char *destino, size_t tamanho);

int Menu_Principal(Conta **categorias, Tabela_Contas *tabela, Colecao_Lancamentos *colecao,
                   Historico_Operacoes *historico, Fila_Agendamentos *agendamentos, char *data_atual);

void Menu_Criar_Conta(Conta **categorias, int quantidade_categorias, Tabela_Contas *tabela);

void Menu_Registrar_Lancamento(const Tabela_Contas *tabela, Colecao_Lancamentos *colecao,
                               Historico_Operacoes *historico, Fila_Agendamentos *agendamentos,
                               const char *data_atual);

void Menu_Editar_Lancamento(const Tabela_Contas *tabela, Colecao_Lancamentos *colecao,
                            Historico_Operacoes *historico, Fila_Agendamentos *agendamentos);

void Menu_Remover_Lancamento(const Tabela_Contas *tabela, Colecao_Lancamentos *colecao,
                             Historico_Operacoes *historico, Fila_Agendamentos *agendamentos);

void Menu_Desfazer_Operacao(const Tabela_Contas *tabela, Colecao_Lancamentos *colecao,
                            Historico_Operacoes *historico, Fila_Agendamentos *agendamentos);

void Menu_Refazer_Operacao(const Tabela_Contas *tabela, Colecao_Lancamentos *colecao,
                           Historico_Operacoes *historico, Fila_Agendamentos *agendamentos);

void Menu_Listar_Lancamentos(const Colecao_Lancamentos *colecao);

void Menu_Exibir_Saldo(Conta **categorias, int quantidade_categorias);

void Menu_Extrato(const Tabela_Contas *tabela, const Colecao_Lancamentos *colecao);

void Menu_Extrato_Periodo(const Tabela_Contas *tabela, const Colecao_Lancamentos *colecao);

void Menu_Listar_Agendamentos(const Fila_Agendamentos *agendamentos);

void Menu_Avancar_Data(const Tabela_Contas *tabela, Colecao_Lancamentos *colecao,
                       Historico_Operacoes *historico, Fila_Agendamentos *agendamentos, char *data_atual);

void Menu_Importar_Extrato(const Tabela_Contas *tabela, Colecao_Lancamentos *colecao,
                           Historico_Operacoes *historico, Fila_Agendamentos *agendamentos,
                           const char *data_atual);

void Menu_Marcar_Atributos(Colecao_Lancamentos *colecao, Fila_Agendamentos *agendamentos);

void Menu_Filtrar_Por_Atributos(const Colecao_Lancamentos *colecao, const Fila_Agendamentos *agendamentos);

void Menu_Balancete(Conta **categorias, int quantidade_categorias, const Colecao_Lancamentos *colecao);

void Menu_Relatorio_Investimentos(Conta **categorias, const Tabela_Contas *tabela,
                                  const Colecao_Lancamentos *colecao);

void Menu_Despesas_Por_Categoria(Conta **categorias, const Colecao_Lancamentos *colecao);

#endif
