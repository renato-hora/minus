#include <stdio.h>
#include "contas.h"
#include "lancamentos.h"
#include "interface.h"
#include "historico.h"
#include "agendamentos.h"
#include "busca.h"
#include "arquivo.h"

static void inicializar_categorias(Conta *categorias[5], Tabela_Contas *tabela) {
    categorias[0] = Conta_Criar("1", "Ativo", SEM_VALOR);
    categorias[1] = Conta_Criar("2", "Passivo", SEM_VALOR);
    categorias[2] = Conta_Criar("3", "Receita", SEM_VALOR);
    categorias[3] = Conta_Criar("4", "Despesa", SEM_VALOR);
    categorias[4] = Conta_Criar("5", "Patrimonio liquido", SEM_VALOR);

    for (int i = 0; i < 5; i++) {
        Tabela_Contas_Inserir(tabela, categorias[i]);
    }
}

int main(void) {
    Conta *categorias[5];
    Tabela_Contas *tabela = Tabela_Contas_Criar(101);
    inicializar_categorias(categorias, tabela);

    Colecao_Lancamentos *colecao = Colecao_Lancamentos_Criar();
    Historico_Operacoes *historico = Historico_Operacoes_Criar();
    Fila_Agendamentos *agendamentos = Fila_Agendamentos_Criar();
    char data_atual[20];
    Obter_Data_Hora_Atual(data_atual, sizeof(data_atual));

    int status_carga = Arquivo_Carregar("minus.dat", tabela, colecao, agendamentos, data_atual);
    if (status_carga == ARQUIVO_ERRO) {
        printf("[ERRO] Arquivo de dados corrompido ou truncado! Iniciando sistema limpo.\n");
        Esperar(2.0);

        Fila_Agendamentos_Destruir(agendamentos);
        Tabela_Contas_Destruir(tabela);
        for (int i = 0; i < 5; i++) {
            Conta_Destruir(categorias[i]);
        }
        Colecao_Lancamentos_Destruir(colecao);

        tabela = Tabela_Contas_Criar(101);
        inicializar_categorias(categorias, tabela);
        colecao = Colecao_Lancamentos_Criar();
        agendamentos = Fila_Agendamentos_Criar();
        Obter_Data_Hora_Atual(data_atual, sizeof(data_atual));
    }

    int rodando = CONTINUAR;
    while (rodando) {
        rodando = Menu_Principal(categorias, tabela, colecao, historico, agendamentos, data_atual);
    }

    if (Arquivo_Salvar("minus.dat", categorias, 5, colecao, agendamentos, data_atual) != ARQUIVO_OK) {
        printf("[ERRO] Nao foi possivel salvar os dados em disco.\n");
    }

    Fila_Agendamentos_Destruir(agendamentos);
    Historico_Operacoes_Destruir(historico);
    Tabela_Contas_Destruir(tabela);
    for (int i = 0; i < 5; i++) {
        Conta_Destruir(categorias[i]);
    }
    Colecao_Lancamentos_Destruir(colecao);

    return 0;
}
