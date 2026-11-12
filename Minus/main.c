#include "contas.h"
#include "lancamentos.h"
#include "interface.h"
#include "historico.h"


int main(void) {
    Conta *categorias[5] = {
        Conta_Criar("1", "Ativo", SEM_VALOR),
        Conta_Criar("2", "Passivo", SEM_VALOR),
        Conta_Criar("3", "Receita", SEM_VALOR),
        Conta_Criar("4", "Despesa", SEM_VALOR),
        Conta_Criar("5", "Patrimonio liquido", SEM_VALOR)
    };

    Colecao_Lancamentos *colecao = Colecao_Lancamentos_Criar();
    Historico_Operacoes *historico = Historico_Operacoes_Criar();

    int rodando = CONTINUAR;
    while (rodando) {
        rodando = Menu_Principal(categorias, colecao, historico);
    }

    Historico_Operacoes_Destruir(historico);
    for (int i = 0; i < 5; i++) {
        Conta_Destruir(categorias[i]);
    }
    Colecao_Lancamentos_Destruir(colecao);

    return 0;
}
