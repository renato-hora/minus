#include "historico.h"
#include <stdlib.h>

typedef enum {
    OPERACAO_INCLUSAO,
    OPERACAO_EDICAO,
    OPERACAO_REMOCAO,
    OPERACAO_INCLUSAO_AGENDAMENTO,
    OPERACAO_EDICAO_AGENDAMENTO,
    OPERACAO_REMOCAO_AGENDAMENTO,
    OPERACAO_EFETIVACAO_AGENDAMENTO
} Tipo_Operacao_Historico;

typedef struct {
    Tipo_Operacao_Historico tipo;
    int posicao_colecao;
    Lancamento *lancamento_anterior;
    Lancamento *lancamento_novo;
} Registro_Operacao;

typedef struct {
    Registro_Operacao *itens;
    int quantidade;
    int capacidade;
} Pilha_Operacoes;

struct Historico_Operacoes {
    Pilha_Operacoes pilha_desfazer;
    Pilha_Operacoes pilha_refazer;
};

static void Recalcular_Saldos_Lancamento(Conta **categorias,
                                         int quantidade_categorias,
                                         const Lancamento *lancamento,
                                         int estornar) {
    if (!categorias || !lancamento)
        return;
    int qtd_partidas = Lancamento_Obter_Quantidade_Partidas(lancamento);
    for (int i = 0; i < qtd_partidas; i++) {
        Partida *p = Lancamento_Obter_Partida_Indice(lancamento, i);
        Tipo_Partida tipo = Partida_Obter_Tipo(p);
        if (estornar) {
            tipo = (tipo == DEBITO) ? CREDITO : DEBITO;
        }
        for (int c = 0; c < quantidade_categorias; c++) {
            Conta *ct = Conta_Buscar_Subconta(categorias[c],
                                              Partida_Obter_Codigo_Conta(p));
            if (ct) {
                Conta_Atualizar_Saldo(
                    ct, (long long) Partida_Obter_Valor_Centavos(p), tipo);
                break;
            }
        }
    }
}

static int Empilhar_Operacao(Pilha_Operacoes *pilha,
                             Registro_Operacao registro) {
    if (pilha->quantidade == pilha->capacidade) {
        int nova_cap = (pilha->capacidade == 0) ? 8 : pilha->capacidade * 2;
        Registro_Operacao *temp = (Registro_Operacao *) realloc(
            pilha->itens, nova_cap * sizeof(Registro_Operacao));
        if (!temp)
            return 0;
        pilha->itens = temp;
        pilha->capacidade = nova_cap;
    }
    pilha->itens[pilha->quantidade++] = registro;
    return 1;
}

static int Desempilhar_Operacao(Pilha_Operacoes *pilha,
                                Registro_Operacao *registro_out) {
    if (pilha->quantidade == 0)
        return 0;
    *registro_out = pilha->itens[--pilha->quantidade];
    return 1;
}

static void Limpar_Pilha_Desfazer(Pilha_Operacoes *pilha) {
    for (int i = 0; i < pilha->quantidade; i++) {
        if (pilha->itens[i].tipo == OPERACAO_REMOCAO ||
            pilha->itens[i].tipo == OPERACAO_EDICAO ||
            pilha->itens[i].tipo == OPERACAO_REMOCAO_AGENDAMENTO ||
            pilha->itens[i].tipo == OPERACAO_EDICAO_AGENDAMENTO) {
            Lancamento_Destruir(pilha->itens[i].lancamento_anterior);
        }
    }
    pilha->quantidade = 0;
}

static void Limpar_Pilha_Refazer(Pilha_Operacoes *pilha) {
    for (int i = 0; i < pilha->quantidade; i++) {
        if (pilha->itens[i].tipo == OPERACAO_INCLUSAO ||
            pilha->itens[i].tipo == OPERACAO_EDICAO ||
            pilha->itens[i].tipo == OPERACAO_INCLUSAO_AGENDAMENTO ||
            pilha->itens[i].tipo == OPERACAO_EDICAO_AGENDAMENTO) {
            Lancamento_Destruir(pilha->itens[i].lancamento_novo);
        }
    }
    pilha->quantidade = 0;
}

Historico_Operacoes *Historico_Operacoes_Criar(void) {
    Historico_Operacoes *historico =
            (Historico_Operacoes *) malloc(sizeof(struct Historico_Operacoes));
    if (!historico)
        return NULL;
    historico->pilha_desfazer.itens = NULL;
    historico->pilha_desfazer.quantidade = 0;
    historico->pilha_desfazer.capacidade = 0;
    historico->pilha_refazer.itens = NULL;
    historico->pilha_refazer.quantidade = 0;
    historico->pilha_refazer.capacidade = 0;
    return historico;
}

void Historico_Operacoes_Destruir(Historico_Operacoes *historico) {
    if (!historico)
        return;
    Limpar_Pilha_Desfazer(&historico->pilha_desfazer);
    Limpar_Pilha_Refazer(&historico->pilha_refazer);
    free(historico->pilha_desfazer.itens);
    free(historico->pilha_refazer.itens);
    free(historico);
}

void Historico_Operacoes_Registrar_Inclusao(Historico_Operacoes *historico,
                                            Lancamento *lancamento_criado,
                                            int posicao_colecao) {
    if (!historico || !lancamento_criado)
        return;
    Limpar_Pilha_Refazer(&historico->pilha_refazer);
    Registro_Operacao registro = {
        OPERACAO_INCLUSAO, posicao_colecao, NULL,
        lancamento_criado
    };
    Empilhar_Operacao(&historico->pilha_desfazer, registro);
}

void Historico_Operacoes_Registrar_Edicao(Historico_Operacoes *historico,
                                          Lancamento *lancamento_anterior,
                                          Lancamento *lancamento_atualizado,
                                          int posicao_colecao) {
    if (!historico || !lancamento_anterior || !lancamento_atualizado)
        return;
    Limpar_Pilha_Refazer(&historico->pilha_refazer);
    Registro_Operacao registro = {
        OPERACAO_EDICAO, posicao_colecao,
        lancamento_anterior, lancamento_atualizado
    };
    Empilhar_Operacao(&historico->pilha_desfazer, registro);
}

void Historico_Operacoes_Registrar_Remocao(Historico_Operacoes *historico,
                                           Lancamento *lancamento_removido,
                                           int posicao_colecao) {
    if (!historico || !lancamento_removido)
        return;
    Limpar_Pilha_Refazer(&historico->pilha_refazer);
    Registro_Operacao registro = {
        OPERACAO_REMOCAO, posicao_colecao,
        lancamento_removido, NULL
    };
    Empilhar_Operacao(&historico->pilha_desfazer, registro);
}

void Historico_Operacoes_Registrar_Inclusao_Agendamento(Historico_Operacoes *historico,
                                                        Lancamento *lancamento_criado) {
    if (!historico || !lancamento_criado)
        return;
    Limpar_Pilha_Refazer(&historico->pilha_refazer);
    Registro_Operacao registro = {
        OPERACAO_INCLUSAO_AGENDAMENTO, -1, NULL,
        lancamento_criado
    };
    Empilhar_Operacao(&historico->pilha_desfazer, registro);
}

void Historico_Operacoes_Registrar_Edicao_Agendamento(Historico_Operacoes *historico,
                                                      Lancamento *lancamento_anterior,
                                                      Lancamento *lancamento_atualizado) {
    if (!historico || !lancamento_anterior || !lancamento_atualizado)
        return;
    Limpar_Pilha_Refazer(&historico->pilha_refazer);
    Registro_Operacao registro = {
        OPERACAO_EDICAO_AGENDAMENTO, -1,
        lancamento_anterior, lancamento_atualizado
    };
    Empilhar_Operacao(&historico->pilha_desfazer, registro);
}

void Historico_Operacoes_Registrar_Remocao_Agendamento(Historico_Operacoes *historico,
                                                       Lancamento *lancamento_removido) {
    if (!historico || !lancamento_removido)
        return;
    Limpar_Pilha_Refazer(&historico->pilha_refazer);
    Registro_Operacao registro = {
        OPERACAO_REMOCAO_AGENDAMENTO, -1,
        lancamento_removido, NULL
    };
    Empilhar_Operacao(&historico->pilha_desfazer, registro);
}

void Historico_Operacoes_Registrar_Efetivacao(Historico_Operacoes *historico,
                                              Lancamento *lancamento_efetivado,
                                              int posicao_colecao) {
    if (!historico || !lancamento_efetivado)
        return;
    Limpar_Pilha_Refazer(&historico->pilha_refazer);
    Registro_Operacao registro = {
        OPERACAO_EFETIVACAO_AGENDAMENTO, posicao_colecao,
        NULL, lancamento_efetivado
    };
    Empilhar_Operacao(&historico->pilha_desfazer, registro);
}

int Historico_Operacoes_Desfazer_Ultima(Historico_Operacoes *historico,
                                        Conta **categorias,
                                        int quantidade_categorias,
                                        Colecao_Lancamentos *colecao,
                                        Fila_Agendamentos *agendamentos) {
    if (!historico || !colecao)
        return 0;
    Registro_Operacao registro;
    if (!Desempilhar_Operacao(&historico->pilha_desfazer, &registro))
        return 0;

    if (registro.tipo == OPERACAO_INCLUSAO) {
        Colecao_Lancamentos_Remover_Da_Posicao(colecao,
                                               registro.posicao_colecao);
        Recalcular_Saldos_Lancamento(categorias, quantidade_categorias,
                                     registro.lancamento_novo, 1);
    } else if (registro.tipo == OPERACAO_REMOCAO) {
        if (!Colecao_Lancamentos_Inserir_Na_Posicao(
            colecao, registro.lancamento_anterior,
            registro.posicao_colecao)) {
            Empilhar_Operacao(&historico->pilha_desfazer, registro);
            return 0;
        }
        Recalcular_Saldos_Lancamento(categorias, quantidade_categorias,
                                     registro.lancamento_anterior, 0);
    } else if (registro.tipo == OPERACAO_EDICAO) {
        Recalcular_Saldos_Lancamento(categorias, quantidade_categorias,
                                     registro.lancamento_novo, 1);
        Recalcular_Saldos_Lancamento(categorias, quantidade_categorias,
                                     registro.lancamento_anterior, 0);
        Colecao_Lancamentos_Substituir_Na_Posicao(
            colecao, registro.posicao_colecao, registro.lancamento_anterior);
    } else if (registro.tipo == OPERACAO_INCLUSAO_AGENDAMENTO) {
        if (!agendamentos ||
            !Fila_Agendamentos_Remover_Lancamento(agendamentos, registro.lancamento_novo)) {
            Empilhar_Operacao(&historico->pilha_desfazer, registro);
            return 0;
        }
    } else if (registro.tipo == OPERACAO_REMOCAO_AGENDAMENTO) {
        if (!agendamentos ||
            !Fila_Agendamentos_Enfileirar(agendamentos, registro.lancamento_anterior)) {
            Empilhar_Operacao(&historico->pilha_desfazer, registro);
            return 0;
        }
    } else if (registro.tipo == OPERACAO_EDICAO_AGENDAMENTO) {
        if (!agendamentos ||
            !Fila_Agendamentos_Remover_Lancamento(agendamentos, registro.lancamento_novo)) {
            Empilhar_Operacao(&historico->pilha_desfazer, registro);
            return 0;
        }
        if (!Fila_Agendamentos_Enfileirar(agendamentos, registro.lancamento_anterior)) {
            Fila_Agendamentos_Enfileirar(agendamentos, registro.lancamento_novo);
            Empilhar_Operacao(&historico->pilha_desfazer, registro);
            return 0;
        }
    } else if (registro.tipo == OPERACAO_EFETIVACAO_AGENDAMENTO) {
        if (!agendamentos ||
            !Fila_Agendamentos_Enfileirar(agendamentos, registro.lancamento_novo)) {
            Empilhar_Operacao(&historico->pilha_desfazer, registro);
            return 0;
        }
        Colecao_Lancamentos_Remover_Da_Posicao(colecao,
                                               registro.posicao_colecao);
        Recalcular_Saldos_Lancamento(categorias, quantidade_categorias,
                                     registro.lancamento_novo, 1);
    }

    Empilhar_Operacao(&historico->pilha_refazer, registro);
    return 1;
}

int Historico_Operacoes_Refazer_Ultima(Historico_Operacoes *historico,
                                       Conta **categorias,
                                       int quantidade_categorias,
                                       Colecao_Lancamentos *colecao,
                                       Fila_Agendamentos *agendamentos) {
    if (!historico || !colecao)
        return 0;
    Registro_Operacao registro;
    if (!Desempilhar_Operacao(&historico->pilha_refazer, &registro))
        return 0;

    if (registro.tipo == OPERACAO_INCLUSAO) {
        if (!Colecao_Lancamentos_Inserir_Na_Posicao(
            colecao, registro.lancamento_novo, registro.posicao_colecao)) {
            Empilhar_Operacao(&historico->pilha_refazer, registro);
            return 0;
        }
        Recalcular_Saldos_Lancamento(categorias, quantidade_categorias,
                                     registro.lancamento_novo, 0);
    } else if (registro.tipo == OPERACAO_REMOCAO) {
        Colecao_Lancamentos_Remover_Da_Posicao(colecao,
                                               registro.posicao_colecao);
        Recalcular_Saldos_Lancamento(categorias, quantidade_categorias,
                                     registro.lancamento_anterior, 1);
    } else if (registro.tipo == OPERACAO_EDICAO) {
        Recalcular_Saldos_Lancamento(categorias, quantidade_categorias,
                                     registro.lancamento_anterior, 1);
        Recalcular_Saldos_Lancamento(categorias, quantidade_categorias,
                                     registro.lancamento_novo, 0);
        Colecao_Lancamentos_Substituir_Na_Posicao(
            colecao, registro.posicao_colecao, registro.lancamento_novo);
    } else if (registro.tipo == OPERACAO_INCLUSAO_AGENDAMENTO) {
        if (!agendamentos ||
            !Fila_Agendamentos_Enfileirar(agendamentos, registro.lancamento_novo)) {
            Empilhar_Operacao(&historico->pilha_refazer, registro);
            return 0;
        }
    } else if (registro.tipo == OPERACAO_REMOCAO_AGENDAMENTO) {
        if (!agendamentos ||
            !Fila_Agendamentos_Remover_Lancamento(agendamentos, registro.lancamento_anterior)) {
            Empilhar_Operacao(&historico->pilha_refazer, registro);
            return 0;
        }
    } else if (registro.tipo == OPERACAO_EDICAO_AGENDAMENTO) {
        if (!agendamentos ||
            !Fila_Agendamentos_Remover_Lancamento(agendamentos, registro.lancamento_anterior)) {
            Empilhar_Operacao(&historico->pilha_refazer, registro);
            return 0;
        }
        if (!Fila_Agendamentos_Enfileirar(agendamentos, registro.lancamento_novo)) {
            Fila_Agendamentos_Enfileirar(agendamentos, registro.lancamento_anterior);
            Empilhar_Operacao(&historico->pilha_refazer, registro);
            return 0;
        }
    } else if (registro.tipo == OPERACAO_EFETIVACAO_AGENDAMENTO) {
        if (!agendamentos ||
            !Fila_Agendamentos_Remover_Lancamento(agendamentos, registro.lancamento_novo)) {
            Empilhar_Operacao(&historico->pilha_refazer, registro);
            return 0;
        }
        if (!Colecao_Lancamentos_Inserir_Na_Posicao(
            colecao, registro.lancamento_novo, registro.posicao_colecao)) {
            Fila_Agendamentos_Enfileirar(agendamentos, registro.lancamento_novo);
            Empilhar_Operacao(&historico->pilha_refazer, registro);
            return 0;
        }
        Recalcular_Saldos_Lancamento(categorias, quantidade_categorias,
                                     registro.lancamento_novo, 0);
    }

    Empilhar_Operacao(&historico->pilha_desfazer, registro);
    return 1;
}
