#include <stdlib.h>
#include <string.h>
#include "agendamentos.h"

typedef struct No_Agendamento {
    Lancamento *lancamento;
    struct No_Agendamento *proximo;
} No_Agendamento;

struct Fila_Agendamentos {
    No_Agendamento *inicio;
    int quantidade;
};

