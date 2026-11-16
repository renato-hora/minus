#include "contas.h"
#include "lancamentos.h"
#include "interface.h"
#include "historico.h"
#include "agendamentos.h"
#include "busca.h"


int main(void) {
    Conta *categorias[5] = {
        Conta_Criar("1", "Ativo", SEM_VALOR),
        Conta_Criar("2", "Passivo", SEM_VALOR),
        Conta_Criar("3", "Receita", SEM_VALOR),
        Conta_Criar("4", "Despesa", SEM_VALOR),
        Conta_Criar("5", "Patrimonio liquido", SEM_VALOR)
    };

    Tabela_Contas *tabela = Tabela_Contas_Criar(101);
    for (int i = 0; i < 5; i++) {
        Tabela_Contas_Inserir(tabela, categorias[i]);
    }

    Colecao_Lancamentos *colecao = Colecao_Lancamentos_Criar();
    Historico_Operacoes *historico = Historico_Operacoes_Criar();
    Fila_Agendamentos *agendamentos = Fila_Agendamentos_Criar();
    char data_atual[20];
    Obter_Data_Hora_Atual(data_atual, sizeof(data_atual));

    int rodando = CONTINUAR;
    while (rodando) {
        rodando = Menu_Principal(categorias, tabela, colecao, historico, agendamentos, data_atual);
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
