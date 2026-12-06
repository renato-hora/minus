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
    unsigned int atributos;
    Partida **partidas;
    char data_hora[20];
    char *descricao;
};

typedef struct No_Lancamento {
    Lancamento *lancamento;
    struct No_Lancamento *anterior;
    struct No_Lancamento *proximo;
} No_Lancamento;

struct Colecao_Lancamentos {
    No_Lancamento *inicio;
    No_Lancamento *fim;
    No_Lancamento *cache_no;
    int cache_indice;
    int quantidade;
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
    l->atributos = 0u;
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

void Lancamento_Definir_Atributos(Lancamento *l, unsigned int mascara) {
    if (l) l->atributos = mascara;
}

void Lancamento_Adicionar_Atributo(Lancamento *l, unsigned int flag) {
    if (l) l->atributos |= flag;
}

void Lancamento_Remover_Atributo(Lancamento *l, unsigned int flag) {
    if (l) l->atributos &= ~flag;
}

void Lancamento_Alternar_Atributo(Lancamento *l, unsigned int flag) {
    if (l) l->atributos ^= flag;
}

int Lancamento_Possui_Atributo(const Lancamento *l, unsigned int flag) {
    return (l != NULL) && ((l->atributos & flag) == flag);
}

unsigned int Lancamento_Obter_Atributos(const Lancamento *l) {
    return l ? l->atributos : 0u;
}

void Lancamento_Formatar_Atributos(const Lancamento *l, char *destino, size_t tamanho) {
    if (!destino || tamanho == 0) return;
    if (!l || l->atributos == 0u) {
        snprintf(destino, tamanho, "Nenhum");
        return;
    }
    destino[0] = '\0';
    struct {
        unsigned int flag;
        const char *nome;
    } mapa[] = {
        {ATTR_CONCILIADO, "Conciliado"},
        {ATTR_ESTORNADO,  "Estornado"},
        {ATTR_AGENDADO,   "Agendado"},
        {ATTR_IMPORTADO,  "Importado"},
        {ATTR_REVISAO,    "Revisao"}
    };
    int primeiro = 1;
    for (int i = 0; i < 5; i++) {
        if ((l->atributos & mapa[i].flag) != 0u) {
            if (!primeiro) strncat(destino, " | ", tamanho - strlen(destino) - 1);
            strncat(destino, mapa[i].nome, tamanho - strlen(destino) - 1);
            primeiro = 0;
        }
    }
}

Colecao_Lancamentos *Colecao_Lancamentos_Criar(void) {
    Colecao_Lancamentos *c = (Colecao_Lancamentos *) malloc(sizeof(struct Colecao_Lancamentos));
    if (!c) return NULL;
    c->inicio = NULL;
    c->fim = NULL;
    c->cache_no = NULL;
    c->cache_indice = -1;
    c->quantidade = 0;
    return c;
}

int Colecao_Lancamentos_Adicionar(Colecao_Lancamentos *c, Lancamento *l) {
    if (!c || !l) return 0;
    No_Lancamento *novo = (No_Lancamento *) malloc(sizeof(No_Lancamento));
    if (!novo) return 0;
    novo->lancamento = l;
    novo->anterior = NULL;
    novo->proximo = NULL;

    No_Lancamento *atual = c->fim;
    while (atual != NULL && strcmp(l->data_hora, atual->lancamento->data_hora) < 0) {
        atual = atual->anterior;
    }

    if (atual == NULL) {
        novo->proximo = c->inicio;
        if (c->inicio != NULL) c->inicio->anterior = novo;
        else c->fim = novo;
        c->inicio = novo;
    } else {
        novo->proximo = atual->proximo;
        novo->anterior = atual;
        if (atual->proximo != NULL) atual->proximo->anterior = novo;
        else c->fim = novo;
        atual->proximo = novo;
    }

    c->cache_no = NULL;
    c->cache_indice = -1;
    c->quantidade++;
    return 1;
}

void Colecao_Lancamentos_Destruir(Colecao_Lancamentos *c) {
    if (!c) return;
    No_Lancamento *atual = c->inicio;
    while (atual != NULL) {
        No_Lancamento *proximo = atual->proximo;
        Lancamento_Destruir(atual->lancamento);
        free(atual);
        atual = proximo;
    }
    free(c);
}

int Colecao_Lancamentos_Obter_Quantidade(const Colecao_Lancamentos *c) { return c ? c->quantidade : 0; }

Lancamento *Colecao_Lancamentos_Obter_Indice(const Colecao_Lancamentos *c, int i) {
    if (!c || i < 0 || i >= c->quantidade) return NULL;

    Colecao_Lancamentos *mut = (Colecao_Lancamentos *) c;
    No_Lancamento *atual = NULL;
    int idx = 0;

    if (mut->cache_no != NULL && mut->cache_indice == i) {
        return mut->cache_no->lancamento;
    } else if (mut->cache_no != NULL && mut->cache_indice + 1 == i) {
        atual = mut->cache_no->proximo;
        idx = i;
    } else if (mut->cache_no != NULL && mut->cache_indice - 1 == i) {
        atual = mut->cache_no->anterior;
        idx = i;
    } else if (i <= c->quantidade / 2) {
        atual = c->inicio;
        for (idx = 0; idx < i && atual != NULL; idx++) atual = atual->proximo;
    } else {
        atual = c->fim;
        for (idx = c->quantidade - 1; idx > i && atual != NULL; idx--) atual = atual->anterior;
    }

    mut->cache_no = atual;
    mut->cache_indice = (atual != NULL) ? idx : -1;
    return atual ? atual->lancamento : NULL;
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
    No_Lancamento *novo = (No_Lancamento *) malloc(sizeof(No_Lancamento));
    if (!novo) return 0;
    novo->lancamento = l;
    novo->anterior = NULL;
    novo->proximo = NULL;

    if (posicao == 0) {
        novo->proximo = c->inicio;
        if (c->inicio != NULL) c->inicio->anterior = novo;
        else c->fim = novo;
        c->inicio = novo;
    } else if (posicao == c->quantidade) {
        novo->anterior = c->fim;
        if (c->fim != NULL) c->fim->proximo = novo;
        else c->inicio = novo;
        c->fim = novo;
    } else {
        No_Lancamento *atual = c->inicio;
        for (int i = 0; i < posicao; i++) atual = atual->proximo;
        novo->proximo = atual;
        novo->anterior = atual->anterior;
        atual->anterior->proximo = novo;
        atual->anterior = novo;
    }

    c->cache_no = NULL;
    c->cache_indice = -1;
    c->quantidade++;
    return 1;
}

Lancamento *Colecao_Lancamentos_Remover_Da_Posicao(Colecao_Lancamentos *c, int posicao) {
    if (!c || posicao < 0 || posicao >= c->quantidade) return NULL;
    No_Lancamento *atual = c->inicio;
    for (int i = 0; i < posicao; i++) atual = atual->proximo;
    if (atual == NULL) return NULL;

    if (atual->anterior != NULL) atual->anterior->proximo = atual->proximo;
    else c->inicio = atual->proximo;

    if (atual->proximo != NULL) atual->proximo->anterior = atual->anterior;
    else c->fim = atual->anterior;

    Lancamento *removido = atual->lancamento;
    free(atual);
    c->cache_no = NULL;
    c->cache_indice = -1;
    c->quantidade--;
    return removido;
}

Lancamento *Colecao_Lancamentos_Substituir_Na_Posicao(Colecao_Lancamentos *c, int posicao, Lancamento *novo) {
    if (!c || !novo || posicao < 0 || posicao >= c->quantidade) return NULL;
    No_Lancamento *atual = c->inicio;
    for (int i = 0; i < posicao; i++) atual = atual->proximo;
    Lancamento *anterior = atual->lancamento;
    atual->lancamento = novo;
    return anterior;
}

int Colecao_Lancamentos_Buscar_Posicao_Por_Id(const Colecao_Lancamentos *c, int id) {
    if (!c) return -1;
    No_Lancamento *atual = c->inicio;
    int i = 0;
    while (atual != NULL) {
        if (atual->lancamento->id == id) return i;
        atual = atual->proximo;
        i++;
    }
    return -1;
}
