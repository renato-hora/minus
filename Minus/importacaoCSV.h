#ifndef IMPORTACAO_H
#define IMPORTACAO_H

typedef struct Registro_CSV Registro_CSV;
typedef struct Importador_CSV Importador_CSV;

/* Ciclo de vida do TAD */
Importador_CSV *Importador_CSV_Criar(const char *caminho_arquivo);

void Importador_CSV_Destruir(Importador_CSV *imp);

/* Consultas aos registros válidos carregados */
int Importador_CSV_Obter_Quantidade_Validos(const Importador_CSV *imp);

const Registro_CSV *Importador_CSV_Obter_Valido_Indice(const Importador_CSV *imp, int indice);

/* Getters do TAD Registro_CSV */
int Registro_CSV_Obter_Numero_Linha(const Registro_CSV *reg);

const char *Registro_CSV_Obter_Data_Hora(const Registro_CSV *reg);

const char *Registro_CSV_Obter_Descricao(const Registro_CSV *reg);

unsigned long long Registro_CSV_Obter_Valor_Centavos(const Registro_CSV *reg);

int Registro_CSV_Eh_Saida(const Registro_CSV *reg);

/* Consultas aos erros / linhas malformadas encontradas */
int Importador_CSV_Obter_Quantidade_Erros(const Importador_CSV *imp);

const char *Importador_CSV_Obter_Erro_Indice(const Importador_CSV *imp, int indice);

#endif
