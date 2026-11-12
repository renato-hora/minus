#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lancamentos.h"
#include "biblioteca.h"

struct Partida {
    unsigned long long valor_centavos;
    Tipo_Partida tipo;
    char codigo_conta[64];
};

struct Lancamento {
    int id;
    int quantidade_partidas;
    int capacidade_partidas;
    Partida **partidas;
    char data_hora[20];
    char *descricao;
};

struct Colecao_Lancamentos {
    int quantidade;
    int capacidade;
    Lancamento **itens;
};

Partida *Partida_Criar(const char *codigo_conta, Tipo_Partida tipo, unsigned long long valor_centavos) {
    if (!codigo_conta) return NULL;
    Partida *p = (Partida *) malloc(sizeof(struct Partida));
    if (!p) return NULL;
    strncpy(p->codigo_conta, codigo_conta, 63);
    p->codigo_conta[63] = '\0';
    p->tipo = tipo;
    p->valor_centavos = valor_centavos;
    return p;
}

void Partida_Destruir(Partida *p) {
    free(p);
}

Lancamento *Lancamento_Criar(int id, const char *data_hora, const char *descricao) {
    if (!data_hora || !descricao) return NULL;
    Lancamento *l = (Lancamento *) malloc(sizeof(struct Lancamento));
    if (!l) return NULL;
    l->id = id;
    strncpy(l->data_hora, data_hora, 19);
    l->data_hora[19] = '\0';
    l->descricao = dup_str(descricao);
    if (!l->descricao) {
        free(l);
        return NULL;
    }
    l->partidas = NULL;
    l->quantidade_partidas = 0;
    l->capacidade_partidas = 0;
    return l;
}

int Lancamento_Adicionar_Partida(Lancamento *l, Partida *p) {
    if (!l || !p) return 0;
    if (l->quantidade_partidas == l->capacidade_partidas) {
        int nova_cap = (l->capacidade_partidas == 0) ? 2 : l->capacidade_partidas * 2;
        Partida **temp = (Partida **) realloc(l->partidas, nova_cap * sizeof(Partida *));
        if (!temp) return 0;
        l->partidas = temp;
        l->capacidade_partidas = nova_cap;
    }
    l->partidas[l->quantidade_partidas++] = p;
    return 1;
}

int Lancamento_Validar_Regra_Ouro(const Lancamento *l) {
    if (!l) return 0;
    unsigned long long debito = 0, credito = 0;
    for (int i = 0; i < l->quantidade_partidas; i++) {
        if (l->partidas[i]->tipo == DEBITO) debito += l->partidas[i]->valor_centavos;
        else credito += l->partidas[i]->valor_centavos;
    }
    return (debito == credito && debito > 0);
}

void Lancamento_Destruir(Lancamento *l) {
    if (!l) return;
    for (int i = 0; i < l->quantidade_partidas; i++) free(l->partidas[i]);
    free(l->partidas);
    free(l->descricao);
    free(l);
}

Colecao_Lancamentos *Colecao_Lancamentos_Criar(void) {
    Colecao_Lancamentos *c = (Colecao_Lancamentos *) malloc(sizeof(struct Colecao_Lancamentos));
    if (!c) return NULL;
    c->itens = NULL;
    c->quantidade = 0;
    c->capacidade = 0;
    return c;
}

int Colecao_Lancamentos_Adicionar(Colecao_Lancamentos *c, Lancamento *l) {
    if (!c || !l) return 0;
    if (c->quantidade == c->capacidade) {
        int nova_cap = (c->capacidade == 0) ? 4 : c->capacidade * 2;
        Lancamento **temp = (Lancamento **) realloc(c->itens, nova_cap * sizeof(Lancamento *));
        if (!temp) return 0;
        c->itens = temp;
        c->capacidade = nova_cap;
    }
    c->itens[c->quantidade++] = l;
    return 1;
}

void Colecao_Lancamentos_Destruir(Colecao_Lancamentos *c) {
    if (!c) return;
    for (int i = 0; i < c->quantidade; i++) Lancamento_Destruir(c->itens[i]);
    free(c->itens);
    free(c);
}

int Colecao_Lancamentos_Obter_Quantidade(const Colecao_Lancamentos *c) { return c ? c->quantidade : 0; }

Lancamento *Colecao_Lancamentos_Obter_Indice(const Colecao_Lancamentos *c, int i) {
    return (c && i >= 0 && i < c->quantidade) ? c->itens[i] : NULL;
}

int Lancamento_Obter_Id(const Lancamento *l) { return l ? l->id : 0; }
const char *Lancamento_Obter_Data_Hora(const Lancamento *l) { return l ? l->data_hora : NULL; }
const char *Lancamento_Obter_Descricao(const Lancamento *l) { return l ? l->descricao : NULL; }
int Lancamento_Obter_Quantidade_Partidas(const Lancamento *l) { return l ? l->quantidade_partidas : 0; }

Partida *Lancamento_Obter_Partida_Indice(const Lancamento *l, int i) {
    return (l && i >= 0 && i < l->quantidade_partidas) ? l->partidas[i] : NULL;
}

const char *Partida_Obter_Codigo_Conta(const Partida *p) { return p ? p->codigo_conta : NULL; }
Tipo_Partida Partida_Obter_Tipo(const Partida *p) { return p ? p->tipo : DEBITO; }
unsigned long long Partida_Obter_Valor_Centavos(const Partida *p) { return p ? p->valor_centavos : 0; }

int Colecao_Lancamentos_Inserir_Na_Posicao(Colecao_Lancamentos *c, Lancamento *l, int posicao) {
    if (!c || !l || posicao < 0 || posicao > c->quantidade) return 0;
    if (c->quantidade == c->capacidade) {
        int nova_cap = (c->capacidade == 0) ? 4 : c->capacidade * 2;
        Lancamento **temp = (Lancamento **) realloc(c->itens, nova_cap * sizeof(Lancamento *));
        if (!temp) return 0;
        c->itens = temp;
        c->capacidade = nova_cap;
    }
    for (int i = c->quantidade; i > posicao; i--) {
        c->itens[i] = c->itens[i - 1];
    }
    c->itens[posicao] = l;
    c->quantidade++;
    return 1;
}

Lancamento *Colecao_Lancamentos_Remover_Da_Posicao(Colecao_Lancamentos *c, int posicao) {
    if (!c || posicao < 0 || posicao >= c->quantidade) return NULL;
    Lancamento *removido = c->itens[posicao];
    for (int i = posicao; i < c->quantidade - 1; i++) {
        c->itens[i] = c->itens[i + 1];
    }
    c->quantidade--;
    return removido;
}

Lancamento *Colecao_Lancamentos_Substituir_Na_Posicao(Colecao_Lancamentos *c, int posicao, Lancamento *novo) {
    if (!c || !novo || posicao < 0 || posicao >= c->quantidade) return NULL;
    Lancamento *anterior = c->itens[posicao];
    c->itens[posicao] = novo;
    return anterior;
}

int Colecao_Lancamentos_Buscar_Posicao_Por_Id(const Colecao_Lancamentos *c, int id) {
    if (!c) return -1;
    for (int i = 0; i < c->quantidade; i++) {
        if (c->itens[i]->id == id) return i;
    }
    return -1;
}
