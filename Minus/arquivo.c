#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "arquivo.h"

#define ARQUIVO_MAGIC "MNUS"
#define ARQUIVO_VERSAO 1u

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
    uint32_t total = 0;
    if (conta == NULL) return 0;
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
        if (!pai) return 0;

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
}

static Lancamento *carregar_lancamento(FILE *f) {
}

int Arquivo_Salvar(const char *caminho, Conta **categorias, int quantidade_categorias,
                   const Colecao_Lancamentos *colecao, const Fila_Agendamentos *agendamentos,
                   const char *data_atual) {
}

int Arquivo_Carregar(const char *caminho, Conta **categorias, int quantidade_categorias,
                     Tabela_Contas *tabela, Colecao_Lancamentos *colecao,
                     Fila_Agendamentos *agendamentos, char *data_atual) {
}
