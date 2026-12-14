#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "arquivo.h"

#define ARQUIVO_MAGIC "MNS"
#define ARQUIVO_VERSAO 1u
#define MASCARA_ATRIBUTOS_VALIDOS (ATTR_CONCILIADO | ATTR_ESTORNADO | ATTR_AGENDADO | ATTR_IMPORTADO | ATTR_REVISAO)

static int escrever_string(FILE *f, const char *str) {
    if (f == NULL || str == NULL) return 0;

    uint32_t tam = (uint32_t) strlen(str);

    if (fwrite(&tam, sizeof(uint32_t), 1, f) != 1) return 0;
    if (tam > 0 && fwrite(str, sizeof(char), tam, f) != tam) return 0;

    return 1;
}

static int ler_string(FILE *f, char *destino, size_t tamanho_destino) {
    if (f == NULL || destino == NULL || tamanho_destino == 0) return 0;

    uint32_t tam = 0;

    if (fread(&tam, sizeof(uint32_t), 1, f) != 1) return 0;
    if (tam >= tamanho_destino) return 0;
    if (tam > 0 && fread(destino, sizeof(char), tam, f) != tam) return 0;

    destino[tam] = '\0';
    return 1;
}

static uint32_t contar_subcontas(const Conta *conta) {
    if (conta == NULL) return 0;

    uint32_t total = 0;

    for (int i = 0; i < Conta_Obter_Quantidade_Filhas(conta); i++) {
        Conta *filha = Conta_Obter_Filha_Indice(conta, i);
        total += 1 + contar_subcontas(filha);
    }
    return total;
}

static int salvar_subcontas(FILE *f, const Conta *conta) {
    if (!f || !conta) return 0;

    for (int i = 0; i < Conta_Obter_Quantidade_Filhas(conta); i++) {
        Conta *filha = Conta_Obter_Filha_Indice(conta, i);

        if (escrever_string(f, Conta_Obter_Codigo(filha)) == 0) return 0;
        if (escrever_string(f, Conta_Obter_Nome(filha)) == 0) return 0;

        uint8_t tipo = (uint8_t) Conta_Obter_Tipo(filha);

        if (fwrite(&tipo, sizeof(uint8_t), 1, f) != 1) return 0;
        if (salvar_subcontas(f, filha) == 0) return 0;
    }
    return 1;
}

static int carregar_subcontas(FILE *f, uint32_t total, Tabela_Contas *tabela) {
    if (!f || !tabela) return 0;

    for (uint32_t i = 0; i < total; i++) {
        char codigo[64];
        char nome[100];
        uint8_t tipo = 0;

        if (!ler_string(f, codigo, sizeof(codigo))) return 0;
        if (!ler_string(f, nome, sizeof(nome))) return 0;
        if (fread(&tipo, sizeof(uint8_t), 1, f) != 1) return 0;
        if (tipo != SEM_VALOR && tipo != COM_VALOR) return 0;
        if (codigo[0] == '\0' || Tabela_Contas_Buscar(tabela, codigo) != NULL) return 0;

        char codigo_pai[64];
        strncpy(codigo_pai, codigo, sizeof(codigo_pai) - 1);
        codigo_pai[sizeof(codigo_pai) - 1] = '\0';

        char *ponto = strrchr(codigo_pai, '.');
        if (!ponto || ponto[1] == '\0') return 0;
        *ponto = '\0';

        Conta *pai = Tabela_Contas_Buscar(tabela, codigo_pai);
        if (!pai || Conta_Obter_Tipo(pai) == COM_VALOR) return 0;

        Conta *nova = Conta_Criar(codigo, nome, (Tipo_Conta) tipo);
        if (!nova) return 0;

        if (!Conta_Adicionar_Filha(pai, nova)) {
            Conta_Destruir(nova);
            return 0;
        }
        if (!Tabela_Contas_Inserir(tabela, nova)) return 0;
    }
    return 1;
}

static int salvar_lancamento(FILE *f, const Lancamento *l) {
    if (!f || !l) return 0;

    int32_t id = (int32_t) Lancamento_Obter_Id(l);
    uint32_t flags = (uint32_t) (Lancamento_Obter_Atributos(l) & MASCARA_ATRIBUTOS_VALIDOS);

    if (fwrite(&id, sizeof(int32_t), 1, f) != 1) return 0;
    if (!escrever_string(f, Lancamento_Obter_Data_Hora(l))) return 0;
    if (!escrever_string(f, Lancamento_Obter_Descricao(l))) return 0;
    if (fwrite(&flags, sizeof(uint32_t), 1, f) != 1) return 0;

    uint32_t qtd_partidas = (uint32_t) Lancamento_Obter_Quantidade_Partidas(l);

    if (fwrite(&qtd_partidas, sizeof(uint32_t), 1, f) != 1) return 0;

    for (uint32_t i = 0; i < qtd_partidas; i++) {
        Partida *p = Lancamento_Obter_Partida_Indice(l, (int) i);

        if (!p) return 0;
        if (!escrever_string(f, Partida_Obter_Codigo_Conta(p))) return 0;

        uint8_t tipo = (uint8_t) Partida_Obter_Tipo(p);

        if (fwrite(&tipo, sizeof(uint8_t), 1, f) != 1) return 0;

        uint64_t valor = (uint64_t) Partida_Obter_Valor_Centavos(p);

        if (fwrite(&valor, sizeof(uint64_t), 1, f) != 1) return 0;
    }

    return 1;
}

static Lancamento *carregar_lancamento(FILE *f) {
    if (!f) return NULL;

    int32_t id = 0;
    char data_hora[20];
    char descricao[100];
    uint32_t flags = 0;
    uint32_t qtd_partidas = 0;

    if (fread(&id, sizeof(int32_t), 1, f) != 1) return NULL;
    if (!ler_string(f, data_hora, sizeof(data_hora))) return NULL;
    if (!ler_string(f, descricao, sizeof(descricao))) return NULL;
    if (fread(&flags, sizeof(uint32_t), 1, f) != 1) return NULL;
    if (fread(&qtd_partidas, sizeof(uint32_t), 1, f) != 1) return NULL;

    if ((flags & ~MASCARA_ATRIBUTOS_VALIDOS) != 0u) return NULL;

    if (id <= 0 || qtd_partidas < 2 || qtd_partidas > 1000) return NULL;

    Lancamento *l = Lancamento_Criar((int) id, data_hora, descricao);
    if (!l) return NULL;

    Lancamento_Definir_Atributos(l, (unsigned int) flags);

    for (uint32_t i = 0; i < qtd_partidas; i++) {
        char codigo[64];
        uint8_t tipo = 0;
        uint64_t valor = 0;

        if (!ler_string(f, codigo, sizeof(codigo)) || fread(&tipo, sizeof(uint8_t), 1, f) != 1 ||
            fread(&valor, sizeof(uint64_t), 1, f) != 1 || (tipo != DEBITO && tipo != CREDITO) || valor == 0) {
            Lancamento_Destruir(l);
            return NULL;
        }

        Partida *p = Partida_Criar(codigo, (Tipo_Partida) tipo, (unsigned long long) valor);

        if (!p || !Lancamento_Adicionar_Partida(l, p)) {
            Partida_Destruir(p);
            Lancamento_Destruir(l);
            return NULL;
        }
    }

    if (!Lancamento_Validar_Regra_Ouro(l)) {
        Lancamento_Destruir(l);
        return NULL;
    }

    return l;
}

static int validar_contas_lancamento(const Lancamento *l, const Tabela_Contas *tabela) {
    int qtd = Lancamento_Obter_Quantidade_Partidas(l);
    for (int i = 0; i < qtd; i++) {
        Partida *p = Lancamento_Obter_Partida_Indice(l, i);
        Conta *ct = Tabela_Contas_Buscar(tabela, Partida_Obter_Codigo_Conta(p));
        if (!ct || Conta_Obter_Tipo(ct) == SEM_VALOR) {
            return 0;
        }
    }
    return 1;
}

typedef struct {
    int *chaves;
    size_t capacidade;
    size_t quantidade;
} Conjunto_Ids;

static void conjunto_ids_destruir(Conjunto_Ids *c) {
    free(c->chaves);
    c->chaves = NULL;
    c->capacidade = 0;
    c->quantidade = 0;
}

static int conjunto_ids_expandir(Conjunto_Ids *c) {
    size_t nova_cap = (c->capacidade == 0) ? 16 : (c->capacidade * 2);
    int *novas = (int *) calloc(nova_cap, sizeof(int));
    if (!novas) return 0;

    for (size_t i = 0; i < c->capacidade; i++) {
        int id = c->chaves[i];
        if (id != 0) {
            size_t idx = (size_t) (unsigned int) id % nova_cap;
            while (novas[idx] != 0) {
                idx = (idx + 1) % nova_cap;
            }
            novas[idx] = id;
        }
    }

    free(c->chaves);
    c->chaves = novas;
    c->capacidade = nova_cap;
    return 1;
}

static int conjunto_ids_inserir(Conjunto_Ids *c, int id) {
    if (id <= 0) return 0;
    if (c->quantidade * 2 >= c->capacidade) {
        if (!conjunto_ids_expandir(c)) return -1;
    }

    size_t idx = (size_t) (unsigned int) id % c->capacidade;
    while (c->chaves[idx] != 0) {
        if (c->chaves[idx] == id) return 0;
        idx = (idx + 1) % c->capacidade;
    }

    c->chaves[idx] = id;
    c->quantidade++;
    return 1;
}

int Arquivo_Salvar(const char *caminho, Conta **categorias, int quantidade_categorias,
                   const Colecao_Lancamentos *colecao, const Fila_Agendamentos *agendamentos,
                   const char *data_atual) {
    if (!caminho || !categorias || quantidade_categorias <= 0 || !colecao || !agendamentos || !data_atual) {
        return ARQUIVO_ERRO;
    }

    FILE *f = fopen(caminho, "wb");
    if (!f) {
        return ARQUIVO_ERRO;
    }

    uint32_t versao = ARQUIVO_VERSAO;
    uint32_t total_subcontas = 0;
    for (int i = 0; i < quantidade_categorias; i++) {
        total_subcontas += contar_subcontas(categorias[i]);
    }
    uint32_t total_lancamentos = (uint32_t) Colecao_Lancamentos_Obter_Quantidade(colecao);
    uint32_t total_agendamentos = (uint32_t) Fila_Agendamentos_Obter_Quantidade(agendamentos);

    if (fwrite(ARQUIVO_MAGIC, sizeof(char), 3, f) != 3 ||
        fwrite(&versao, sizeof(uint32_t), 1, f) != 1 ||
        !escrever_string(f, data_atual) ||
        fwrite(&total_subcontas, sizeof(uint32_t), 1, f) != 1 ||
        fwrite(&total_lancamentos, sizeof(uint32_t), 1, f) != 1 ||
        fwrite(&total_agendamentos, sizeof(uint32_t), 1, f) != 1) {
        fclose(f);
        return ARQUIVO_ERRO;
    }

    for (int i = 0; i < quantidade_categorias; i++) {
        if (!salvar_subcontas(f, categorias[i])) {
            fclose(f);
            return ARQUIVO_ERRO;
        }
    }

    for (uint32_t i = 0; i < total_lancamentos; i++) {
        Lancamento *l = Colecao_Lancamentos_Obter_Indice(colecao, (int) i);
        if (!salvar_lancamento(f, l)) {
            fclose(f);
            return ARQUIVO_ERRO;
        }
    }

    for (uint32_t i = 0; i < total_agendamentos; i++) {
        Lancamento *l = Fila_Agendamentos_Obter_Indice(agendamentos, (int) i);
        if (!salvar_lancamento(f, l)) {
            fclose(f);
            return ARQUIVO_ERRO;
        }
    }

    if (fclose(f) != 0) {
        return ARQUIVO_ERRO;
    }
    return ARQUIVO_OK;
}

int Arquivo_Carregar(const char *caminho, Tabela_Contas *tabela, Colecao_Lancamentos *colecao,
                     Fila_Agendamentos *agendamentos, char *data_atual) {
    if (!caminho || !tabela || !colecao || !agendamentos || !data_atual) {
        return ARQUIVO_ERRO;
    }

    FILE *f = fopen(caminho, "rb");
    if (!f) {
        return ARQUIVO_INEXISTENTE;
    }

    char magic[3];
    uint32_t versao = 0;
    char data_lida[20];
    uint32_t total_subcontas = 0;
    uint32_t total_lancamentos = 0;
    uint32_t total_agendamentos = 0;

    if (fread(magic, sizeof(char), 3, f) != 3 ||
        memcmp(magic, ARQUIVO_MAGIC, 3) != 0 ||
        fread(&versao, sizeof(uint32_t), 1, f) != 1 ||
        versao != ARQUIVO_VERSAO ||
        !ler_string(f, data_lida, sizeof(data_lida)) ||
        strlen(data_lida) < 10 ||
        fread(&total_subcontas, sizeof(uint32_t), 1, f) != 1 ||
        fread(&total_lancamentos, sizeof(uint32_t), 1, f) != 1 ||
        fread(&total_agendamentos, sizeof(uint32_t), 1, f) != 1) {
        fclose(f);
        return ARQUIVO_ERRO;
    }

    if (!carregar_subcontas(f, total_subcontas, tabela)) {
        fclose(f);
        return ARQUIVO_ERRO;
    }

    Conjunto_Ids ids = {NULL, 0, 0};

    for (uint32_t i = 0; i < total_lancamentos; i++) {
        Lancamento *l = carregar_lancamento(f);
        if (!l || !validar_contas_lancamento(l, tabela) ||
            conjunto_ids_inserir(&ids, Lancamento_Obter_Id(l)) != 1 ||
            !Colecao_Lancamentos_Adicionar(colecao, l)) {
            Lancamento_Destruir(l);
            conjunto_ids_destruir(&ids);
            fclose(f);
            return ARQUIVO_ERRO;
        }
        for (int j = 0; j < Lancamento_Obter_Quantidade_Partidas(l); j++) {
            Partida *p = Lancamento_Obter_Partida_Indice(l, j);
            Conta *ct = Tabela_Contas_Buscar(tabela, Partida_Obter_Codigo_Conta(p));
            if (ct) {
                Conta_Atualizar_Saldo(ct, (long long) Partida_Obter_Valor_Centavos(p), Partida_Obter_Tipo(p));
            }
        }
    }

    for (uint32_t i = 0; i < total_agendamentos; i++) {
        Lancamento *l = carregar_lancamento(f);
        if (!l || !validar_contas_lancamento(l, tabela) ||
            conjunto_ids_inserir(&ids, Lancamento_Obter_Id(l)) != 1 ||
            !Fila_Agendamentos_Enfileirar(agendamentos, l)) {
            Lancamento_Destruir(l);
            conjunto_ids_destruir(&ids);
            fclose(f);
            return ARQUIVO_ERRO;
        }
    }

    conjunto_ids_destruir(&ids);

    uint8_t extra = 0;
    if (fread(&extra, sizeof(uint8_t), 1, f) == 1) {
        fclose(f);
        return ARQUIVO_ERRO;
    }

    strncpy(data_atual, data_lida, 19);
    data_atual[19] = '\0';

    fclose(f);
    return ARQUIVO_OK;
}
