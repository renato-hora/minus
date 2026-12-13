#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "importacaoCSV.h"
#include "biblioteca.h"

struct Registro_CSV {
    int numero_linha;
    char data_hora[20];
    char *descricao;
    unsigned long long valor_centavos;
    int eh_saida;
};

struct Importador_CSV {
    Registro_CSV **validos;
    int qtd_validos;
    int cap_validos;

    char **erros;
    int qtd_erros;
    int cap_erros;
};

static void aparar_espacos(char *s) {
    char *inicio = s;
    while (*inicio && isspace((unsigned char) *inicio)) inicio++;
    if (inicio != s) memmove(s, inicio, strlen(inicio) + 1);
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char) s[len - 1])) {
        s[--len] = '\0';
    }
}

static int parse_data_csv(const char *str, char *destino, size_t tam) {
    int ano = 0, mes = 0, dia = 0;
    char lixo = '\0';
    if (sscanf(str, "%d/%d/%d%c", &ano, &mes, &dia, &lixo) != 3 &&
        sscanf(str, "%d-%d-%d%c", &ano, &mes, &dia, &lixo) != 3) {
        return 0;
    }
    if (ano < 1900 || ano > 2100 || mes < 1 || mes > 12) return 0;

    int dias_mes[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if ((ano % 4 == 0 && ano % 100 != 0) || (ano % 400 == 0)) dias_mes[1] = 29;
    if (dia < 1 || dia > 31 || dia > dias_mes[mes - 1]) return 0;

    snprintf(destino, tam, "%04d/%02d/%02d 00:00:00", ano, mes, dia);
    return 1;
}

static int parse_valor_csv(const char *str, unsigned long long *centavos_out, int *eh_saida_out) {
    char buf[64];
    strncpy(buf, str, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';
    aparar_espacos(buf);

    if (buf[0] == '\0') return 0;
    *eh_saida_out = 0;
    char *p = buf;
    if (*p == '-') {
        *eh_saida_out = 1;
        p++;
    } else if (*p == '+') {
        p++;
    }
    if (*p == '\0') return 0;

    int sep = 0;
    for (size_t i = 0; p[i] != '\0'; i++) {
        if (p[i] == ',' || p[i] == '.') {
            if (++sep > 1) return 0;
        } else if (!isdigit((unsigned char) p[i])) {
            return 0;
        }
    }

    char *ponto = strchr(p, ',');
    if (ponto) *ponto = '.';
    ponto = strchr(p, '.');

    size_t digitos_reais = ponto ? (size_t) (ponto - p) : strlen(p);
    if (digitos_reais > 12) return 0;

    long long reais = 0, centavos = 0;
    if (ponto) {
        if (ponto == p || *(ponto + 1) == '\0') return 0;
        *ponto = '\0';
        reais = atoll(p);
        char *c_str = ponto + 1;
        if (strlen(c_str) > 2) return 0;
        centavos = (strlen(c_str) == 1)
                       ? (c_str[0] - '0') * 10
                       : (c_str[0] - '0') * 10 + (c_str[1] - '0');
    } else {
        reais = atoll(p);
    }

    unsigned long long total = (unsigned long long) (reais * 100 + centavos);
    if (total == 0) return 0;
    *centavos_out = total;
    return 1;
}

static int adicionar_erro(Importador_CSV *imp, int linha, const char *motivo) {
    if (imp->qtd_erros == imp->cap_erros) {
        int nova_cap = (imp->cap_erros == 0) ? 4 : imp->cap_erros * 2;
        char **temp = (char **) realloc(imp->erros, (size_t) nova_cap * sizeof(char *));
        if (!temp) return 0;
        imp->erros = temp;
        imp->cap_erros = nova_cap;
    }
    char msg[256];
    snprintf(msg, sizeof(msg), "Linha %d: %s", linha, motivo);
    char *copia = dup_str(msg);
    if (!copia) return 0;
    imp->erros[imp->qtd_erros++] = copia;
    return 1;
}

static int adicionar_valido(Importador_CSV *imp, int linha, const char *data_hora,
                            const char *desc, unsigned long long centavos, int eh_saida) {
    if (imp->qtd_validos == imp->cap_validos) {
        int nova_cap = (imp->cap_validos == 0) ? 8 : imp->cap_validos * 2;
        Registro_CSV **temp = (Registro_CSV **) realloc(imp->validos, (size_t) nova_cap * sizeof(Registro_CSV *));
        if (!temp) return 0;
        imp->validos = temp;
        imp->cap_validos = nova_cap;
    }

    Registro_CSV *reg = (Registro_CSV *) malloc(sizeof(struct Registro_CSV));
    if (!reg) return 0;

    reg->numero_linha = linha;
    strncpy(reg->data_hora, data_hora, 19);
    reg->data_hora[19] = '\0';
    reg->descricao = dup_str(desc);
    if (!reg->descricao) {
        free(reg);
        return 0;
    }
    reg->valor_centavos = centavos;
    reg->eh_saida = eh_saida;

    imp->validos[imp->qtd_validos++] = reg;
    return 1;
}

Importador_CSV *Importador_CSV_Criar(const char *caminho_arquivo) {
    if (!caminho_arquivo) return NULL;

    FILE *f = fopen(caminho_arquivo, "r");
    if (!f) return NULL;

    Importador_CSV *imp = (Importador_CSV *) calloc(1, sizeof(struct Importador_CSV));
    if (!imp) {
        fclose(f);
        return NULL;
    }

    char linha[512];
    int num_linha = 0;

    while (fgets(linha, sizeof(linha), f) != NULL) {
        num_linha++;

        if (strchr(linha, '\n') == NULL && !feof(f)) {
            int ch;
            while ((ch = fgetc(f)) != '\n' && ch != EOF);
            adicionar_erro(imp, num_linha, "linha muito longa");
            continue;
        }

        linha[strcspn(linha, "\r\n")] = '\0';
        aparar_espacos(linha);
        if (linha[0] == '\0') continue;

        /* Ignora cabecalho opcional na primeira linha */
        if (num_linha == 1 && strncmp(linha, "data;", 5) == 0) continue;

        char *sep1 = strchr(linha, ';');
        char *sep2 = sep1 ? strchr(sep1 + 1, ';') : NULL;
        char *sep3 = sep2 ? strchr(sep2 + 1, ';') : NULL;

        if (!sep1 || !sep2 || sep3 != NULL) {
            adicionar_erro(imp, num_linha, "formato invalido (esperado data;descricao;valor)");
            continue;
        }

        *sep1 = '\0';
        *sep2 = '\0';
        char *str_data = linha;
        char *str_desc = sep1 + 1;
        char *str_val = sep2 + 1;

        aparar_espacos(str_data);
        aparar_espacos(str_desc);
        aparar_espacos(str_val);

        char data_hora[20];
        unsigned long long centavos = 0;
        int eh_saida = 0;

        if (!parse_data_csv(str_data, data_hora, sizeof(data_hora))) {
            adicionar_erro(imp, num_linha, "data invalida");
            continue;
        }
        if (str_desc[0] == '\0' || strlen(str_desc) >= 100) {
            adicionar_erro(imp, num_linha, "descricao vazia ou muito longa");
            continue;
        }
        if (!parse_valor_csv(str_val, &centavos, &eh_saida)) {
            adicionar_erro(imp, num_linha, "valor invalido ou zerado");
            continue;
        }

        if (!adicionar_valido(imp, num_linha, data_hora, str_desc, centavos, eh_saida)) {
            Importador_CSV_Destruir(imp);
            fclose(f);
            return NULL;
        }
    }

    fclose(f);
    return imp;
}

void Importador_CSV_Destruir(Importador_CSV *imp) {
    if (!imp) return;
    for (int i = 0; i < imp->qtd_validos; i++) {
        free(imp->validos[i]->descricao);
        free(imp->validos[i]);
    }
    free(imp->validos);

    for (int i = 0; i < imp->qtd_erros; i++) {
        free(imp->erros[i]);
    }
    free(imp->erros);
    free(imp);
}

int Importador_CSV_Obter_Quantidade_Validos(const Importador_CSV *imp) {
    return imp ? imp->qtd_validos : 0;
}

const Registro_CSV *Importador_CSV_Obter_Valido_Indice(const Importador_CSV *imp, int indice) {
    if (!imp || indice < 0 || indice >= imp->qtd_validos) return NULL;
    return imp->validos[indice];
}

int Registro_CSV_Obter_Numero_Linha(const Registro_CSV *reg) {
    return reg ? reg->numero_linha : 0;
}

const char *Registro_CSV_Obter_Data_Hora(const Registro_CSV *reg) {
    return reg ? reg->data_hora : NULL;
}

const char *Registro_CSV_Obter_Descricao(const Registro_CSV *reg) {
    return reg ? reg->descricao : NULL;
}

unsigned long long Registro_CSV_Obter_Valor_Centavos(const Registro_CSV *reg) {
    return reg ? reg->valor_centavos : 0;
}

int Registro_CSV_Eh_Saida(const Registro_CSV *reg) {
    return reg ? reg->eh_saida : 0;
}

int Importador_CSV_Obter_Quantidade_Erros(const Importador_CSV *imp) {
    return imp ? imp->qtd_erros : 0;
}

const char *Importador_CSV_Obter_Erro_Indice(const Importador_CSV *imp, int indice) {
    if (!imp || indice < 0 || indice >= imp->qtd_erros) return NULL;
    return imp->erros[indice];
}
