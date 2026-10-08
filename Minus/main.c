#include <stddef.h>

#include "tipos.h"
#include "contas.h"
#include "lancamentos.h"
#include "interface.h"


int main() {
    Conta contas_principais[5] = {
        {0, NULL, SEM_VALOR, 0, 0, "Ativo", "1"},
        {0, NULL, SEM_VALOR, 0, 0, "Passivo", "2"},
        {0, NULL, SEM_VALOR, 0, 0, "Receita", "3"},
        {0, NULL, SEM_VALOR, 0, 0, "Despesa", "4"},
        {0, NULL, SEM_VALOR, 0, 0, "Patrimonio liquido", "5"}
    };

    Lancamento *todos_lancamentos = NULL;
    int quantidade_lancamentos = 0;
    int capacidade_lancamentos = 0;

    int programa_rodando = CONTINUAR;
    while (programa_rodando) {
        programa_rodando = Menu(contas_principais, &todos_lancamentos, &quantidade_lancamentos,
                                &capacidade_lancamentos);
    }

    for (int indice = 0; indice < 5; indice++)
        Liberar_Contas(&contas_principais[indice], 1);

    Liberar_Lancamentos(todos_lancamentos, quantidade_lancamentos);

    return 0;
}
