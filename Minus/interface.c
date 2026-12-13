#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "interface.h"
#include "ordenacao.h"
#include "extrato.h"
#include "importacaoCSV.h"
#include "balancete.h"
#include "relatorio_investimentos.h"
#include "relatorio_despesas.h"

static const struct {
    unsigned int flag;
    const char *nome;
} ATRIBUTOS[] = {
    {ATTR_CONCILIADO, "Conciliado"},
    {ATTR_ESTORNADO, "Estornado"},
    {ATTR_AGENDADO, "Agendado"},
    {ATTR_IMPORTADO, "Importado"},
    {ATTR_REVISAO, "Revisao"},
};

#define QTD_ATRIBUTOS ((int) (sizeof(ATRIBUTOS) / sizeof(ATRIBUTOS[0])))

static void imprimir_opcoes_atributos(unsigned int mascara) {
    for (int i = 0; i < QTD_ATRIBUTOS; i++) {
        printf("[%d] [%c] %s\n", i + 1,
               (mascara & ATRIBUTOS[i].flag) ? 'x' : ' ',
               ATRIBUTOS[i].nome);
    }
}

static void imprimir_lancamento(const Lancamento *l) {
    char str_attr[128];
    Lancamento_Formatar_Atributos(l, str_attr, sizeof(str_attr));
    printf("ID: %d | Data: %s | Desc: %s | Atributos: [%s]\n",
           Lancamento_Obter_Id(l), Lancamento_Obter_Data_Hora(l),
           Lancamento_Obter_Descricao(l), str_attr);
    for (int j = 0; j < Lancamento_Obter_Quantidade_Partidas(l); j++) {
        Partida *p = Lancamento_Obter_Partida_Indice(l, j);
        if (!p) continue;
        printf("   [%s] Conta: %s | Valor: R$ %.2f\n",
               (Partida_Obter_Tipo(p) == DEBITO) ? "DEBITO" : "CREDITO",
               Partida_Obter_Codigo_Conta(p),
               Partida_Obter_Valor_Centavos(p) / 100.0);
    }
    printf("\n");
}

static Lancamento *buscar_lancamento_por_id(Colecao_Lancamentos *colecao,
                                            Fila_Agendamentos *agendamentos, int id) {
    int pos = Colecao_Lancamentos_Buscar_Posicao_Por_Id(colecao, id);
    if (pos != -1) return Colecao_Lancamentos_Obter_Indice(colecao, pos);
    pos = Fila_Agendamentos_Buscar_Posicao_Por_Id(agendamentos, id);
    if (pos != -1) return Fila_Agendamentos_Obter_Indice(agendamentos, pos);
    return NULL;
}

void Menu_Marcar_Atributos(Colecao_Lancamentos *colecao, Fila_Agendamentos *agendamentos) {
    Limpar_Tela();
    printf("============== MARCAR / DESMARCAR ATRIBUTOS ==============\n\n");
    int total_efetivados = Colecao_Lancamentos_Obter_Quantidade(colecao);
    int total_agendados = Fila_Agendamentos_Obter_Quantidade(agendamentos);
    if (total_efetivados == 0 && total_agendados == 0) {
        printf("Nenhum lancamento cadastrado.\n");
        Esperar(1.5);
        return;
    }

    if (total_efetivados > 0) {
        printf("--- Lancamentos Efetivados ---\n");
        for (int i = 0; i < total_efetivados; i++) {
            Lancamento *item = Colecao_Lancamentos_Obter_Indice(colecao, i);
            printf("ID: %d | Data: %s | Desc: %s\n",
                   Lancamento_Obter_Id(item), Lancamento_Obter_Data_Hora(item), Lancamento_Obter_Descricao(item));
        }
    }
    if (total_agendados > 0) {
        printf("\n--- Lancamentos Agendados ---\n");
        for (int i = 0; i < total_agendados; i++) {
            Lancamento *item = Fila_Agendamentos_Obter_Indice(agendamentos, i);
            printf("ID: %d | Data: %s | Desc: %s\n",
                   Lancamento_Obter_Id(item), Lancamento_Obter_Data_Hora(item), Lancamento_Obter_Descricao(item));
        }
    }

    int id;
    printf("\nID do lancamento (ou [0] para voltar): ");
    if (scanf("%d", &id) != 1 || id == 0) {
        Limpar_Buffer();
        return;
    }
    Limpar_Buffer();

    Lancamento *l = buscar_lancamento_por_id(colecao, agendamentos, id);
    if (!l) {
        printf("\n[ERRO] Lancamento nao encontrado!\n");
        Esperar(1.5);
        return;
    }

    int opt = -1;
    while (opt != 0) {
        Limpar_Tela();
        printf("Lancamento %d - %s\n\n", id, Lancamento_Obter_Descricao(l));
        imprimir_opcoes_atributos(Lancamento_Obter_Atributos(l));
        printf("\n[0] Voltar\nAlternar qual atributo? ");

        if (scanf("%d", &opt) != 1) {
            Limpar_Buffer();
            opt = -1;
            continue;
        }
        Limpar_Buffer();

        if (opt >= 1 && opt <= QTD_ATRIBUTOS) {
            Lancamento_Alternar_Atributo(l, ATRIBUTOS[opt - 1].flag);
        }
    }
}

static void imprimir_opcoes_filtro(unsigned int mascara_sim, unsigned int mascara_nao) {
    for (int i = 0; i < QTD_ATRIBUTOS; i++) {
        char estado = ' ';
        if ((mascara_sim & ATRIBUTOS[i].flag) != 0u) estado = '+';
        else if ((mascara_nao & ATRIBUTOS[i].flag) != 0u) estado = '-';
        printf("[%d] [%c] %s\n", i + 1, estado, ATRIBUTOS[i].nome);
    }
}

void Menu_Filtrar_Por_Atributos(const Colecao_Lancamentos *colecao, const Fila_Agendamentos *agendamentos) {
    unsigned int mascara_sim = 0u;
    unsigned int mascara_nao = 0u;
    int opt = -1;

    while (opt != 0) {
        Limpar_Tela();
        printf("================ FILTRAR POR ATRIBUTOS ================\n");
        printf("[+] Deve ter  |  [-] Nao deve ter  |  [ ] Ignorar\n\n");
        imprimir_opcoes_filtro(mascara_sim, mascara_nao);
        printf("\n[0] Aplicar filtro\nAlternar qual atributo? ");

        if (scanf("%d", &opt) != 1) {
            Limpar_Buffer();
            opt = -1;
            continue;
        }
        Limpar_Buffer();

        if (opt >= 1 && opt <= QTD_ATRIBUTOS) {
            unsigned int f = ATRIBUTOS[opt - 1].flag;
            if ((mascara_sim & f) != 0u) {
                mascara_sim &= ~f;
                mascara_nao |= f;
            } else if ((mascara_nao & f) != 0u) {
                mascara_nao &= ~f;
            } else {
                mascara_sim |= f;
            }
        }
    }

    int modo_e = 1;
    if (mascara_sim != 0u) {
        int modo = 0;
        printf("\n[1] Ter TODOS os atributos [+]\n[2] Ter PELO MENOS UM atributo [+]\nModo: ");
        if (scanf("%d", &modo) == 1 && modo == 2) modo_e = 0;
        Limpar_Buffer();
    }

    Limpar_Tela();
    printf("================ RESULTADO DO FILTRO ================\n\n");
    if (mascara_sim == 0u && mascara_nao == 0u) {
        printf("Nenhum atributo selecionado: listando todos.\n\n");
    }

    int achados = 0;
    int total = Colecao_Lancamentos_Obter_Quantidade(colecao);
    for (int i = 0; i < total; i++) {
        Lancamento *l = Colecao_Lancamentos_Obter_Indice(colecao, i);
        if (!l) continue;
        unsigned int attrs = Lancamento_Obter_Atributos(l);
        int passa_sim = (mascara_sim == 0u) ||
                        (modo_e
                             ? Lancamento_Possui_Atributo(l, mascara_sim)
                             : (attrs & mascara_sim) != 0u);
        int passa_nao = (attrs & mascara_nao) == 0u;
        if (passa_sim && passa_nao) {
            imprimir_lancamento(l);
            achados++;
        }
    }
    total = Fila_Agendamentos_Obter_Quantidade(agendamentos);
    for (int i = 0; i < total; i++) {
        Lancamento *l = Fila_Agendamentos_Obter_Indice(agendamentos, i);
        if (!l) continue;
        unsigned int attrs = Lancamento_Obter_Atributos(l);
        int passa_sim = (mascara_sim == 0u) ||
                        (modo_e
                             ? Lancamento_Possui_Atributo(l, mascara_sim)
                             : (attrs & mascara_sim) != 0u);
        int passa_nao = (attrs & mascara_nao) == 0u;
        if (passa_sim && passa_nao) {
            imprimir_lancamento(l);
            achados++;
        }
    }

    if (achados == 0) {
        printf("Nenhum lancamento encontrado com esses atributos.\n\n");
    }
    printf("Pressione [0] e Enter para voltar: ");
    int v = 0;
    if (scanf("%d", &v) != 1) {
        Limpar_Buffer();
        return;
    }
    Limpar_Buffer();
}

void Limpar_Buffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

void Limpar_Tela(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
    printf("\033[H\033[2J");
    fflush(stdout);
}

void Esperar(double segundos) {
    fflush(stdout);
    clock_t tempo = clock() + (clock_t) (segundos * CLOCKS_PER_SEC);
    while (clock() < tempo);
}

void Obter_Data_Hora_Atual(char *destino, size_t tamanho) {
    time_t t = time(NULL);
    struct tm *info = localtime(&t);
    strftime(destino, tamanho, "%Y/%m/%d %H:%M:%S", info);
}

int Ler_Data(char *destino, size_t tamanho) {
    char buffer[20];
    int ano = 0, mes = 0, dia = 0;
    char lixo = '\0';
    printf("Data (AAAA/MM/DD): ");
    if (scanf(" %19s", buffer) != 1) {
        Limpar_Buffer();
        return 0;
    }
    Limpar_Buffer();
    if (sscanf(buffer, "%d/%d/%d%c", &ano, &mes, &dia, &lixo) != 3) {
        return 0;
    }
    if (ano < 1900 || ano > 2100 || mes < 1 || mes > 12) {
        return 0;
    }
    int dias_mes[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if ((ano % 4 == 0 && ano % 100 != 0) || (ano % 400 == 0)) {
        dias_mes[1] = 29;
    }
    if (dia < 1 || dia > dias_mes[mes - 1]) {
        return 0;
    }
    snprintf(destino, tamanho, "%04d/%02d/%02d 00:00:00", ano, mes, dia);
    return 1;
}

int Ler_Valor_Centavos(unsigned long long *centavos_out) {
    long long reais = 0, centavos = 0;
    char buffer[64];
    printf("Valor (R$ ex: 120.00): ");
    if (scanf(" %63s", buffer) != 1) {
        Limpar_Buffer();
        return 0;
    }
    Limpar_Buffer();

    if (buffer[0] == '-' || buffer[0] == '\0') return 0;

    int qtd_separadores = 0;
    for (size_t i = 0; buffer[i] != '\0'; i++) {
        if (buffer[i] == ',' || buffer[i] == '.') {
            qtd_separadores++;
            if (qtd_separadores > 1) return 0;
        } else if (buffer[i] < '0' || buffer[i] > '9') {
            return 0;
        }
    }

    char *ponto = strchr(buffer, ',');
    if (ponto) *ponto = '.';
    ponto = strchr(buffer, '.');

    if (ponto) {
        if (ponto == buffer || *(ponto + 1) == '\0') return 0;
        *ponto = '\0';
        reais = atoll(buffer);
        char *cent_str = ponto + 1;
        if (strlen(cent_str) > 2) return 0;
        if (strlen(cent_str) == 1) centavos = (cent_str[0] - '0') * 10;
        else if (strlen(cent_str) == 2) centavos = (cent_str[0] - '0') * 10 + (cent_str[1] - '0');
    } else {
        reais = atoll(buffer);
    }
    if (reais < 0 || centavos < 0 || centavos > 99) return 0;
    *centavos_out = (unsigned long long) (reais * 100 + centavos);
    return 1;
}

static int Obter_Proximo_Id(const Colecao_Lancamentos *colecao, const Fila_Agendamentos *agendamentos) {
    int max_id = 0;
    for (int i = 0; i < Colecao_Lancamentos_Obter_Quantidade(colecao); i++) {
        int id = Lancamento_Obter_Id(Colecao_Lancamentos_Obter_Indice(colecao, i));
        if (id > max_id) max_id = id;
    }
    for (int i = 0; i < Fila_Agendamentos_Obter_Quantidade(agendamentos); i++) {
        int id = Lancamento_Obter_Id(Fila_Agendamentos_Obter_Indice(agendamentos, i));
        if (id > max_id) max_id = id;
    }
    return max_id + 1;
}

void Menu_Criar_Conta(Conta **categorias, int quantidade_categorias, Tabela_Contas *tabela) {
    int opcao = CONTINUAR;
    while (opcao != SAIR) {
        Limpar_Tela();
        printf("================ CRIACAO DE CONTAS ================\n\n");
        for (int i = 0; i < quantidade_categorias; i++) {
            printf("[%d] %s\n", i + 1, Conta_Obter_Nome(categorias[i]));
        }
        printf("\n[0] Voltar ao menu principal\nOpcao: ");
        if (scanf("%d", &opcao) != 1) {
            Limpar_Buffer();
            continue;
        }
        Limpar_Buffer();

        if (opcao == 0) return;
        if (opcao >= 1 && opcao <= quantidade_categorias) {
            Conta *raiz = categorias[opcao - 1];
            char cod_sub[64], nome[100];

            printf("\n--- Criar subconta em '%s' ---\n", Conta_Obter_Nome(raiz));
            printf("Codigo completo (ex: %s.1): ", Conta_Obter_Codigo(raiz));
            if (scanf(" %63s", cod_sub) != 1) {
                Limpar_Buffer();
                continue;
            }
            Limpar_Buffer();

            const char *cod_raiz = Conta_Obter_Codigo(raiz);
            size_t tamanho_raiz = strlen(cod_raiz);
            if (strncmp(cod_sub, cod_raiz, tamanho_raiz) != 0 || cod_sub[tamanho_raiz] != '.') {
                printf("\n[ERRO] O codigo deve iniciar com '%s.'!\n", cod_raiz);
                Esperar(1.5);
                continue;
            }

            printf("Nome da subconta: ");
            if (scanf(" %99[^\n]", nome) != 1) {
                Limpar_Buffer();
                continue;
            }
            Limpar_Buffer();

            int t;
            printf("Tipo [1: Agrupadora | 2: Recebe Valores]: ");
            if (scanf("%d", &t) != 1 || (t != 1 && t != 2)) {
                Limpar_Buffer();
                printf("\n[ERRO] Tipo invalido!\n");
                Esperar(1.5);
                continue;
            }
            Limpar_Buffer();

            Conta *existente = Tabela_Contas_Buscar(tabela, cod_sub);
            if (existente) {
                printf("\n[ERRO] Codigo de conta ja existe!\n");
                Esperar(1.5);
                continue;
            }

            char cod_pai[64];
            strncpy(cod_pai, cod_sub, 63);
            cod_pai[63] = '\0';
            char *ultimo_ponto = strrchr(cod_pai, '.');
            if (!ultimo_ponto || *(ultimo_ponto + 1) == '\0') {
                printf("\n[ERRO] Codigo invalido! Deve possuir formato hierarquico (ex: %s.1).\n",
                       Conta_Obter_Codigo(raiz));
                Esperar(1.5);
                continue;
            }
            *ultimo_ponto = '\0';

            Conta *pai = Tabela_Contas_Buscar(tabela, cod_pai);

            if (!pai) {
                printf("\n[ERRO] Conta pai ('%s') nao existe!\n", cod_pai);
                Esperar(1.5);
                continue;
            }

            if (Conta_Obter_Tipo(pai) == COM_VALOR) {
                printf("\n[ERRO] A conta pai '%s' recebe valores diretos e nao pode ter subcontas!\n", cod_pai);
                Esperar(1.5);
                continue;
            }

            Conta *nova = Conta_Criar(cod_sub, nome, (t == 2) ? COM_VALOR : SEM_VALOR);
            if (nova && Conta_Adicionar_Filha(pai, nova) && Tabela_Contas_Inserir(tabela, nova)) {
                printf("\n[SUCESSO] Conta cadastrada!\n");
            } else {
                printf("\n[ERRO] Falha ao criar conta.\n");
                Conta_Destruir(nova);
            }
            Esperar(1.5);
        }
    }
}

void Menu_Registrar_Lancamento(const Tabela_Contas *tabela, Colecao_Lancamentos *colecao,
                               Historico_Operacoes *historico, Fila_Agendamentos *agendamentos,
                               const char *data_atual) {
    Limpar_Tela();
    printf("================ REGISTRO DE LANCAMENTO ================\n\n");
    char data_hora[20], desc[100];

    printf("Descricao (ou [0] para voltar): ");
    if (scanf(" %99[^\n]", desc) != 1) {
        Limpar_Buffer();
        return;
    }
    Limpar_Buffer();

    if (strcmp(desc, "0") == 0) {
        return;
    }

    int op_data = 1;
    printf("Data do lancamento [1: Data atual (%.10s) | 2: Informar data]: ", data_atual);
    if (scanf("%d", &op_data) != 1) {
        Limpar_Buffer();
        op_data = 1;
    } else {
        Limpar_Buffer();
    }

    if (op_data == 2) {
        while (!Ler_Data(data_hora, sizeof(data_hora))) {
            printf("[ERRO] Data invalida!\n");
        }
    } else {
        strncpy(data_hora, data_atual, sizeof(data_hora) - 1);
        data_hora[sizeof(data_hora) - 1] = '\0';
    }

    int id = Obter_Proximo_Id(colecao, agendamentos);
    Lancamento *l = Lancamento_Criar(id, data_hora, desc);
    if (!l) {
        printf("[ERRO] Falha na alocacao de memoria.\n");
        Esperar(1.5);
        return;
    }

    int continuar = 1;
    while (continuar) {
        char cod[64];

        printf("\nCodigo da Conta (ou [0] para cancelar e voltar): ");
        if (scanf(" %63s", cod) != 1) {
            Limpar_Buffer();
            continue;
        }
        Limpar_Buffer();

        if (strcmp(cod, "0") == 0) {
            Lancamento_Destruir(l);
            printf("\n[CANCELADO] Registro de lancamento cancelado.\n");
            Esperar(1.5);
            return;
        }

        Conta *encontrada = Tabela_Contas_Buscar(tabela, cod);

        if (!encontrada || Conta_Obter_Tipo(encontrada) == SEM_VALOR) {
            printf("[ERRO] Conta invalida ou agrupadora!\n");
            continue;
        }

        int tp;
        printf("Tipo [1: Debito | 2: Credito]: ");
        if (scanf("%d", &tp) != 1 || (tp != 1 && tp != 2)) {
            Limpar_Buffer();
            printf("[ERRO] Tipo de partida invalido!\n");
            continue;
        }
        Limpar_Buffer();

        unsigned long long valor = 0;
        if (!Ler_Valor_Centavos(&valor) || valor == 0) {
            printf("[ERRO] Valor invalido! Tente novamente.\n");
            continue;
        }

        Partida *p = Partida_Criar(cod, (tp == 1) ? DEBITO : CREDITO, valor);
        if (!p || !Lancamento_Adicionar_Partida(l, p)) {
            Partida_Destruir(p);
            Lancamento_Destruir(l);
            printf("[ERRO] Falha na alocacao de memoria.\n");
            Esperar(1.5);
            return;
        }

        if (Lancamento_Obter_Quantidade_Partidas(l) >= 2) {
            printf("Adicionar outra partida? (1: Sim | 0: Nao): ");
            if (scanf("%d", &continuar) != 1) {
                continuar = 0;
            }
            Limpar_Buffer();
        }
    }

    if (Lancamento_Validar_Regra_Ouro(l)) {
        if (strncmp(data_hora, data_atual, 10) > 0) {
            Lancamento_Adicionar_Atributo(l, ATTR_AGENDADO);
            if (!Fila_Agendamentos_Enfileirar(agendamentos, l)) {
                printf("\n[ERRO] Falha na alocacao de memoria ao agendar lancamento.\n");
                Lancamento_Destruir(l);
                Esperar(1.5);
                return;
            }
            Historico_Operacoes_Registrar_Inclusao_Agendamento(historico, l);
            printf("\n[SUCESSO] Lancamento agendado para %.10s!\n", data_hora);
        } else {
            if (!Colecao_Lancamentos_Adicionar(colecao, l)) {
                printf("\n[ERRO] Falha na alocacao de memoria ao salvar lancamento.\n");
                Lancamento_Destruir(l);
                Esperar(1.5);
                return;
            }
            for (int i = 0; i < Lancamento_Obter_Quantidade_Partidas(l); i++) {
                Partida *p = Lancamento_Obter_Partida_Indice(l, i);
                Conta *ct = Tabela_Contas_Buscar(tabela, Partida_Obter_Codigo_Conta(p));
                if (ct) {
                    Conta_Atualizar_Saldo(ct, Partida_Obter_Valor_Centavos(p), Partida_Obter_Tipo(p));
                }
            }
            int pos_inserida = Colecao_Lancamentos_Buscar_Posicao_Por_Id(colecao, Lancamento_Obter_Id(l));
            Historico_Operacoes_Registrar_Inclusao(historico, l, pos_inserida);
            printf("\n[SUCESSO] Lancamento registrado!\n");
        }
    } else {
        printf("\n[ERRO] Violacao da Regra de Ouro (Debitos != Creditos).\n");
        Lancamento_Destruir(l);
    }
    printf("\nPressione [0] e Enter para voltar: ");
    int v = 0;
    scanf("%d", &v);
    Limpar_Buffer();
}

void Menu_Editar_Lancamento(const Tabela_Contas *tabela, Colecao_Lancamentos *colecao,
                            Historico_Operacoes *historico, Fila_Agendamentos *agendamentos) {
    Limpar_Tela();
    printf("================ EDICAO DE LANCAMENTO ================\n\n");
    int total_efetivados = Colecao_Lancamentos_Obter_Quantidade(colecao);
    int total_agendados = Fila_Agendamentos_Obter_Quantidade(agendamentos);
    if (total_efetivados == 0 && total_agendados == 0) {
        printf("Nenhum lancamento cadastrado.\n");
        Esperar(1.5);
        return;
    }

    if (total_efetivados > 0) {
        printf("--- Lancamentos Efetivados ---\n");
        for (int i = 0; i < total_efetivados; i++) {
            Lancamento *item = Colecao_Lancamentos_Obter_Indice(colecao, i);
            printf("ID: %d | Data: %s | Desc: %s\n",
                   Lancamento_Obter_Id(item), Lancamento_Obter_Data_Hora(item), Lancamento_Obter_Descricao(item));
        }
    }

    if (total_agendados > 0) {
        printf("\n--- Lancamentos Agendados ---\n");
        for (int i = 0; i < total_agendados; i++) {
            Lancamento *item = Fila_Agendamentos_Obter_Indice(agendamentos, i);
            printf("ID: %d | Data: %s | Desc: %s\n",
                   Lancamento_Obter_Id(item), Lancamento_Obter_Data_Hora(item), Lancamento_Obter_Descricao(item));
        }
    }

    int id;
    printf("\nID do lancamento para editar (ou [0] para voltar): ");
    if (scanf("%d", &id) != 1 || id == 0) {
        Limpar_Buffer();
        return;
    }
    Limpar_Buffer();

    int eh_agendado = 0;
    int posicao = Colecao_Lancamentos_Buscar_Posicao_Por_Id(colecao, id);
    Lancamento *antigo = NULL;

    if (posicao != -1) {
        antigo = Colecao_Lancamentos_Obter_Indice(colecao, posicao);
    } else {
        posicao = Fila_Agendamentos_Buscar_Posicao_Por_Id(agendamentos, id);
        if (posicao != -1) {
            eh_agendado = 1;
            antigo = Fila_Agendamentos_Obter_Indice(agendamentos, posicao);
        }
    }

    if (!antigo) {
        printf("\n[ERRO] Lancamento nao encontrado!\n");
        Esperar(1.5);
        return;
    }

    char desc[100];
    printf("Nova descricao: ");
    if (scanf(" %99[^\n]", desc) != 1) {
        Limpar_Buffer();
        return;
    }
    Limpar_Buffer();

    Lancamento *novo = Lancamento_Criar(Lancamento_Obter_Id(antigo), Lancamento_Obter_Data_Hora(antigo), desc);
    if (!novo) {
        printf("[ERRO] Falha na alocacao de memoria.\n");
        Esperar(1.5);
        return;
    }

    Lancamento_Definir_Atributos(novo, Lancamento_Obter_Atributos(antigo));

    int continuar = 1;
    while (continuar) {
        char cod[64];
        printf("\nCodigo da Conta (ou [0] para cancelar): ");
        if (scanf(" %63s", cod) != 1) {
            Limpar_Buffer();
            continue;
        }
        Limpar_Buffer();

        if (strcmp(cod, "0") == 0) {
            Lancamento_Destruir(novo);
            printf("\n[CANCELADO] Edicao cancelada.\n");
            Esperar(1.5);
            return;
        }

        Conta *encontrada = Tabela_Contas_Buscar(tabela, cod);

        if (!encontrada || Conta_Obter_Tipo(encontrada) == SEM_VALOR) {
            printf("[ERRO] Conta invalida ou agrupadora!\n");
            continue;
        }

        int tp;
        printf("Tipo [1: Debito | 2: Credito]: ");
        if (scanf("%d", &tp) != 1 || (tp != 1 && tp != 2)) {
            Limpar_Buffer();
            printf("[ERRO] Tipo de partida invalido!\n");
            continue;
        }
        Limpar_Buffer();

        unsigned long long valor = 0;
        if (!Ler_Valor_Centavos(&valor) || valor == 0) {
            printf("[ERRO] Valor invalido! Tente novamente.\n");
            continue;
        }

        Partida *p = Partida_Criar(cod, (tp == 1) ? DEBITO : CREDITO, valor);
        if (!p || !Lancamento_Adicionar_Partida(novo, p)) {
            Partida_Destruir(p);
            Lancamento_Destruir(novo);
            printf("[ERRO] Falha na alocacao de memoria.\n");
            Esperar(1.5);
            return;
        }

        if (Lancamento_Obter_Quantidade_Partidas(novo) >= 2) {
            printf("Adicionar outra partida? (1: Sim | 0: Nao): ");
            if (scanf("%d", &continuar) != 1) {
                continuar = 0;
            }
            Limpar_Buffer();
        }
    }

    if (Lancamento_Validar_Regra_Ouro(novo)) {
        if (eh_agendado) {
            Lancamento *removido = Fila_Agendamentos_Remover_Da_Posicao(agendamentos, posicao);
            if (!Fila_Agendamentos_Enfileirar(agendamentos, novo)) {
                Fila_Agendamentos_Enfileirar(agendamentos, removido);
                Lancamento_Destruir(novo);
                printf("\n[ERRO] Falha na alocacao de memoria ao atualizar agendamento.\n");
                Esperar(1.5);
                return;
            }
            Historico_Operacoes_Registrar_Edicao_Agendamento(historico, removido, novo);
        } else {
            for (int i = 0; i < Lancamento_Obter_Quantidade_Partidas(antigo); i++) {
                Partida *p = Lancamento_Obter_Partida_Indice(antigo, i);
                Tipo_Partida inv = (Partida_Obter_Tipo(p) == DEBITO) ? CREDITO : DEBITO;
                Conta *ct = Tabela_Contas_Buscar(tabela, Partida_Obter_Codigo_Conta(p));
                if (ct) {
                    Conta_Atualizar_Saldo(ct, Partida_Obter_Valor_Centavos(p), inv);
                }
            }
            for (int i = 0; i < Lancamento_Obter_Quantidade_Partidas(novo); i++) {
                Partida *p = Lancamento_Obter_Partida_Indice(novo, i);
                Conta *ct = Tabela_Contas_Buscar(tabela, Partida_Obter_Codigo_Conta(p));
                if (ct) {
                    Conta_Atualizar_Saldo(ct, Partida_Obter_Valor_Centavos(p), Partida_Obter_Tipo(p));
                }
            }
            Colecao_Lancamentos_Substituir_Na_Posicao(colecao, posicao, novo);
            Historico_Operacoes_Registrar_Edicao(historico, antigo, novo, posicao);
        }
        printf("\n[SUCESSO] Lancamento editado!\n");
    } else {
        printf("\n[ERRO] Violacao da Regra de Ouro (Debitos != Creditos).\n");
        Lancamento_Destruir(novo);
    }
    Esperar(1.5);
}

void Menu_Remover_Lancamento(const Tabela_Contas *tabela, Colecao_Lancamentos *colecao,
                             Historico_Operacoes *historico, Fila_Agendamentos *agendamentos) {
    Limpar_Tela();
    printf("================ REMOCAO DE LANCAMENTO ================\n\n");
    int total_efetivados = Colecao_Lancamentos_Obter_Quantidade(colecao);
    int total_agendados = Fila_Agendamentos_Obter_Quantidade(agendamentos);
    if (total_efetivados == 0 && total_agendados == 0) {
        printf("Nenhum lancamento cadastrado.\n");
        Esperar(1.5);
        return;
    }

    if (total_efetivados > 0) {
        printf("--- Lancamentos Efetivados ---\n");
        for (int i = 0; i < total_efetivados; i++) {
            Lancamento *item = Colecao_Lancamentos_Obter_Indice(colecao, i);
            printf("ID: %d | Data: %s | Desc: %s\n",
                   Lancamento_Obter_Id(item), Lancamento_Obter_Data_Hora(item), Lancamento_Obter_Descricao(item));
        }
    }

    if (total_agendados > 0) {
        printf("\n--- Lancamentos Agendados ---\n");
        for (int i = 0; i < total_agendados; i++) {
            Lancamento *item = Fila_Agendamentos_Obter_Indice(agendamentos, i);
            printf("ID: %d | Data: %s | Desc: %s\n",
                   Lancamento_Obter_Id(item), Lancamento_Obter_Data_Hora(item), Lancamento_Obter_Descricao(item));
        }
    }

    int id;
    printf("\nID do lancamento para remover (ou [0] para voltar): ");
    if (scanf("%d", &id) != 1 || id == 0) {
        Limpar_Buffer();
        return;
    }
    Limpar_Buffer();

    int posicao = Colecao_Lancamentos_Buscar_Posicao_Por_Id(colecao, id);
    if (posicao != -1) {
        Lancamento *removido = Colecao_Lancamentos_Remover_Da_Posicao(colecao, posicao);
        for (int i = 0; i < Lancamento_Obter_Quantidade_Partidas(removido); i++) {
            Partida *p = Lancamento_Obter_Partida_Indice(removido, i);
            Tipo_Partida inv = (Partida_Obter_Tipo(p) == DEBITO) ? CREDITO : DEBITO;
            Conta *ct = Tabela_Contas_Buscar(tabela, Partida_Obter_Codigo_Conta(p));
            if (ct) {
                Conta_Atualizar_Saldo(ct, Partida_Obter_Valor_Centavos(p), inv);
            }
        }
        Historico_Operacoes_Registrar_Remocao(historico, removido, posicao);
        printf("\n[SUCESSO] Lancamento removido!\n");
        Esperar(1.5);
        return;
    }

    posicao = Fila_Agendamentos_Buscar_Posicao_Por_Id(agendamentos, id);
    if (posicao != -1) {
        Lancamento *removido = Fila_Agendamentos_Remover_Da_Posicao(agendamentos, posicao);
        Historico_Operacoes_Registrar_Remocao_Agendamento(historico, removido);
        printf("\n[SUCESSO] Lancamento agendado removido!\n");
        Esperar(1.5);
        return;
    }

    printf("\n[ERRO] Lancamento nao encontrado!\n");
    Esperar(1.5);
}

void Menu_Desfazer_Operacao(const Tabela_Contas *tabela, Colecao_Lancamentos *colecao,
                            Historico_Operacoes *historico, Fila_Agendamentos *agendamentos) {
    Limpar_Tela();
    printf("================ DESFAZER OPERACAO ================\n\n");
    if (Historico_Operacoes_Desfazer_Ultima(historico, tabela, colecao, agendamentos)) {
        printf("[SUCESSO] Ultima operacao desfeita!\n");
    } else {
        printf("[AVISO] Nenhuma operacao para desfazer.\n");
    }
    Esperar(1.5);
}

void Menu_Refazer_Operacao(const Tabela_Contas *tabela, Colecao_Lancamentos *colecao,
                           Historico_Operacoes *historico, Fila_Agendamentos *agendamentos) {
    Limpar_Tela();
    printf("================ REFAZER OPERACAO ================\n\n");
    if (Historico_Operacoes_Refazer_Ultima(historico, tabela, colecao, agendamentos)) {
        printf("[SUCESSO] Operacao refeita!\n");
    } else {
        printf("[AVISO] Nenhuma operacao para refazer.\n");
    }
    Esperar(1.5);
}

void Menu_Listar_Lancamentos(const Colecao_Lancamentos *colecao) {
    Limpar_Tela();
    printf("================ LISTA DE LANCAMENTOS ================\n\n");
    int total = Colecao_Lancamentos_Obter_Quantidade(colecao);
    if (total == 0) {
        printf("Nenhum lancamento registrado.\n");
    } else {
        char str_attr[128];
        for (int i = 0; i < total; i++) {
            Lancamento *l = Colecao_Lancamentos_Obter_Indice(colecao, i);
            if (!l) continue;
            Lancamento_Formatar_Atributos(l, str_attr, sizeof(str_attr));
            printf("ID: %d | Data: %s | Desc: %s | Atributos: [%s]\n",
                   Lancamento_Obter_Id(l), Lancamento_Obter_Data_Hora(l),
                   Lancamento_Obter_Descricao(l), str_attr);
            for (int j = 0; j < Lancamento_Obter_Quantidade_Partidas(l); j++) {
                Partida *p = Lancamento_Obter_Partida_Indice(l, j);
                if (!p) continue;
                printf("   [%s] Conta: %s | Valor: R$ %.2f\n",
                       (Partida_Obter_Tipo(p) == DEBITO) ? "DEBITO" : "CREDITO",
                       Partida_Obter_Codigo_Conta(p),
                       Partida_Obter_Valor_Centavos(p) / 100.0);
            }
            printf("\n");
        }
    }
    printf("Pressione [0] e Enter para voltar: ");
    int v;
    scanf("%d", &v);
    Limpar_Buffer();
}

void Menu_Exibir_Saldo(Conta **categorias, int quantidade_categorias) {
    Limpar_Tela();
    printf("================ PLANO DE CONTAS E SALDOS ================\n\n");
    long long saldo_total_centavos = 0;
    for (int i = 0; i < quantidade_categorias; i++) {
        Ordenacao_Exibir_Hierarquia(categorias[i], 0);
        saldo_total_centavos += Conta_Calcular_Saldo_Centavos(categorias[i]);
        printf("\n");
    }
    printf("==========================================================\n");
    printf("SALDO TOTAL: R$ %.2f\n\n", saldo_total_centavos / 100.0);
    printf("Pressione [0] e Enter para voltar: ");
    int v;
    scanf("%d", &v);
    Limpar_Buffer();
}

void Menu_Extrato(const Tabela_Contas *tabela, const Colecao_Lancamentos *colecao) {
    char codigo[64];

    Limpar_Tela();
    printf("================ EXTRATO DA CONTA ================\n\n");
    printf("Codigo da conta: ");
    if (scanf("%63s", codigo) != 1) {
        Limpar_Buffer();
        return;
    }
    Limpar_Buffer();

    if (Tabela_Contas_Buscar(tabela, codigo) == NULL) {
        printf("\n[ERRO] Conta nao encontrada.\n");
        Esperar(1.5);
        return;
    }

    Extrato *ext = Extrato_Criar(colecao, codigo);

    if (ext == NULL || Extrato_Atual(ext) == NULL) {
        printf("\n[AVISO] Essa conta nao tem movimentacoes.\n");
        Extrato_Destruir(ext);
        Esperar(1.5);
        return;
    }

    char opcao = ' ';
    while (opcao != '0') {
        Limpar_Tela();
        printf("================ EXTRATO: %s ================\n\n", codigo);

        const Lancamento *l = Extrato_Atual(ext);
        printf("\033[5m>\033[0m ID: %d | Data: %s | Desc: %s\n",
               Lancamento_Obter_Id(l), Lancamento_Obter_Data_Hora(l),
               Lancamento_Obter_Descricao(l));

        for (int j = 0; j < Lancamento_Obter_Quantidade_Partidas(l); j++) {
            Partida *p = Lancamento_Obter_Partida_Indice(l, j);
            if (!p) continue;
            printf("   [%s] Conta: %s | Valor: R$ %.2f\n",
                   (Partida_Obter_Tipo(p) == DEBITO) ? "DEBITO" : "CREDITO",
                   Partida_Obter_Codigo_Conta(p),
                   Partida_Obter_Valor_Centavos(p) / 100.0);
        }

        printf("\n[p] Anterior (mais antigo)  [n] Proximo (mais recente)  [0] Voltar\nOpcao: ");
        if (scanf(" %c", &opcao) != 1) opcao = '0';
        Limpar_Buffer();

        if (opcao == 'n') {
            if (!Extrato_Avancar(ext)) {
                printf("\n[AVISO] Este ja e o lancamento mais recente.\n");
                Esperar(1.0);
            }
        } else if (opcao == 'p') {
            if (!Extrato_Voltar(ext)) {
                printf("\n[AVISO] Este ja e o lancamento mais antigo.\n");
                Esperar(1.0);
            }
        }
    }

    Extrato_Destruir(ext);
}

void Menu_Extrato_Periodo(const Tabela_Contas *tabela, const Colecao_Lancamentos *colecao) {
    char codigo[64];
    char data_ini[20];
    char data_fim[20];

    Limpar_Tela();
    printf("================ EXTRATO POR PERIODO ================\n\n");
    printf("Codigo da conta: ");
    if (scanf(" %63s", codigo) != 1) {
        Limpar_Buffer();
        return;
    }
    Limpar_Buffer();

    Conta *conta = Tabela_Contas_Buscar(tabela, codigo);
    if (conta == NULL) {
        printf("\n[ERRO] Conta nao encontrada.\n");
        Esperar(1.5);
        return;
    }

    printf("\nData inicial\n");
    if (!Ler_Data(data_ini, sizeof(data_ini))) {
        printf("\n[ERRO] Data inicial invalida!\n");
        Esperar(1.5);
        return;
    }

    printf("Data final\n");
    if (!Ler_Data(data_fim, sizeof(data_fim))) {
        printf("\n[ERRO] Data final invalida!\n");
        Esperar(1.5);
        return;
    }

    if (strncmp(data_ini, data_fim, 10) > 0) {
        printf("\n[ERRO] A data inicial nao pode ser posterior a data final!\n");
        Esperar(1.5);
        return;
    }

    Extrato *ext = Extrato_Criar_Periodo(colecao, conta, data_ini, data_fim);
    if (!ext) {
        printf("\n[ERRO] Falha ao gerar extrato do periodo.\n");
        Esperar(1.5);
        return;
    }

    int qtd = Extrato_Quantidade(ext);
    Limpar_Tela();
    printf("================ EXTRATO: %s - %s ================\n",
           Conta_Obter_Codigo(conta), Conta_Obter_Nome(conta));
    printf("Periodo: %.10s a %.10s\n\n", data_ini, data_fim);

    if (qtd == 0) {
        printf("Nenhuma movimentacao encontrada no periodo informado.\n\n");
    } else {
        printf("%-10s | %-6s | %-28s | %12s | %14s\n",
               "Data", "ID", "Descricao", "Movimento", "Saldo Acum.");
        printf("-----------+--------+------------------------------+--------------+---------------\n");

        for (int i = 0; i < qtd; i++) {
            const Lancamento *l = Extrato_Obter_Lancamento(ext, i);
            long long var = Extrato_Obter_Variacao_Conta(ext, i);
            long long saldo = Extrato_Obter_Saldo_Acumulado(ext, i);

            printf("%.10s | %-6d | %-28.28s | %+9.2f | %11.2f\n",
                   Lancamento_Obter_Data_Hora(l),
                   Lancamento_Obter_Id(l),
                   Lancamento_Obter_Descricao(l),
                   (double) var / 100.0,
                   (double) saldo / 100.0);
        }
        printf("-----------+--------+------------------------------+--------------+---------------\n");
        printf("Saldo final do periodo: R$ %.2f\n\n",
               (double) Extrato_Obter_Saldo_Acumulado(ext, qtd - 1) / 100.0);
    }

    Extrato_Destruir(ext);
    printf("Pressione [0] e Enter para voltar: ");
    int v = 0;
    if (scanf("%d", &v) != 1) {
        Limpar_Buffer();
        return;
    }
    Limpar_Buffer();
}

void Menu_Listar_Agendamentos(const Fila_Agendamentos *agendamentos) {
    Limpar_Tela();
    printf("================ LANCAMENTOS AGENDADOS ================\n\n");
    int total = Fila_Agendamentos_Obter_Quantidade(agendamentos);
    if (total == 0) {
        printf("Nenhum lancamento agendado.\n");
    } else {
        char str_attr[128];
        for (int i = 0; i < total; i++) {
            Lancamento *l = Fila_Agendamentos_Obter_Indice(agendamentos, i);
            Lancamento_Formatar_Atributos(l, str_attr, sizeof(str_attr));
            printf("ID: %d | Data Agendada: %.10s | Desc: %s | Atributos: [%s]\n",
                   Lancamento_Obter_Id(l), Lancamento_Obter_Data_Hora(l),
                   Lancamento_Obter_Descricao(l), str_attr);
            for (int j = 0; j < Lancamento_Obter_Quantidade_Partidas(l); j++) {
                Partida *p = Lancamento_Obter_Partida_Indice(l, j);
                printf("   [%s] Conta: %s | Valor: R$ %.2f\n",
                       (Partida_Obter_Tipo(p) == DEBITO) ? "DEBITO" : "CREDITO",
                       Partida_Obter_Codigo_Conta(p),
                       Partida_Obter_Valor_Centavos(p) / 100.0);
            }
            printf("\n");
        }
    }
    printf("Pressione [0] e Enter para voltar: ");
    int v;
    scanf("%d", &v);
    Limpar_Buffer();
}

void Menu_Avancar_Data(const Tabela_Contas *tabela, Colecao_Lancamentos *colecao,
                       Historico_Operacoes *historico, Fila_Agendamentos *agendamentos, char *data_atual) {
    Limpar_Tela();
    printf("================ AVANCAR DATA ATUAL ================\n\n");
    printf("Data atual: %.10s\n\n", data_atual);

    char nova_data[20];
    if (!Ler_Data(nova_data, sizeof(nova_data))) {
        printf("\n[ERRO] Data invalida!\n");
        Esperar(1.5);
        return;
    }

    if (strncmp(nova_data, data_atual, 10) <= 0) {
        printf("\n[ERRO] A nova data deve ser posterior a data atual!\n");
        Esperar(1.5);
        return;
    }

    strncpy(data_atual, nova_data, 19);
    data_atual[19] = '\0';

    int efetivados = 0;
    while (Fila_Agendamentos_Inicio(agendamentos) != NULL &&
           strncmp(Lancamento_Obter_Data_Hora(Fila_Agendamentos_Inicio(agendamentos)), data_atual, 10) <= 0) {
        Lancamento *efetivado = Fila_Agendamentos_Desenfileirar(agendamentos);
        Lancamento_Remover_Atributo(efetivado, ATTR_AGENDADO);
        if (!Colecao_Lancamentos_Adicionar(colecao, efetivado)) {
            Lancamento_Adicionar_Atributo(efetivado, ATTR_AGENDADO);
            Fila_Agendamentos_Enfileirar(agendamentos, efetivado);
            break;
        }
        for (int i = 0; i < Lancamento_Obter_Quantidade_Partidas(efetivado); i++) {
            Partida *p = Lancamento_Obter_Partida_Indice(efetivado, i);
            Conta *ct = Tabela_Contas_Buscar(tabela, Partida_Obter_Codigo_Conta(p));
            if (ct) {
                Conta_Atualizar_Saldo(ct, Partida_Obter_Valor_Centavos(p), Partida_Obter_Tipo(p));
            }
        }
        int pos_efetivada = Colecao_Lancamentos_Buscar_Posicao_Por_Id(colecao, Lancamento_Obter_Id(efetivado));
        Historico_Operacoes_Registrar_Efetivacao(historico, efetivado, pos_efetivada);
        efetivados++;
    }
    printf("\n[SUCESSO] Data atualizada para %.10s!\n", data_atual);
    printf("Agendamentos efetivados: %d\n", efetivados);
    Esperar(2.0);
}

void Menu_Importar_Extrato(const Tabela_Contas *tabela, Colecao_Lancamentos *colecao,
                           Historico_Operacoes *historico, Fila_Agendamentos *agendamentos,
                           const char *data_atual) {
    Limpar_Tela();
    printf("================ IMPORTACAO DE EXTRATO CSV ================\n\n");
    char caminho[256];
    char cod_banco[64];

    printf("Caminho do arquivo CSV (ex: extrato.csv) ou [0] para voltar: ");
    if (scanf(" %255[^\n]", caminho) != 1 || strcmp(caminho, "0") == 0) {
        Limpar_Buffer();
        return;
    }
    Limpar_Buffer();

    printf("Codigo da conta bancaria/caixa correspondente: ");
    if (scanf(" %63s", cod_banco) != 1) {
        Limpar_Buffer();
        return;
    }
    Limpar_Buffer();

    Conta *conta_banco = Tabela_Contas_Buscar(tabela, cod_banco);
    if (!conta_banco || Conta_Obter_Tipo(conta_banco) == SEM_VALOR) {
        printf("\n[ERRO] Conta bancaria invalida ou agrupadora!\n");
        Esperar(1.5);
        return;
    }

    Importador_CSV *imp = Importador_CSV_Criar(caminho);
    if (!imp) {
        printf("\n[ERRO] Nao foi possivel abrir o arquivo '%s'.\n", caminho);
        Esperar(1.5);
        return;
    }

    /* Reporta linhas malformadas detectadas pelo TAD */
    int qtd_erros = Importador_CSV_Obter_Quantidade_Erros(imp);
    for (int i = 0; i < qtd_erros; i++) {
        printf("[AVISO] %s - linha pulada.\n", Importador_CSV_Obter_Erro_Indice(imp, i));
    }

    int qtd_validos = Importador_CSV_Obter_Quantidade_Validos(imp);
    if (qtd_validos == 0) {
        printf("\n[AVISO] Nenhum registro valido encontrado no arquivo.\n");
        Importador_CSV_Destruir(imp);
        Esperar(1.5);
        return;
    }

    int modo = 1;
    char cod_contra_unica[64] = "";

    printf("\nRegistros validos encontrados: %d\n", qtd_validos);
    printf("[1] Usar uma unica conta de contrapartida para TODAS as linhas\n");
    printf("[2] Escolher a conta de contrapartida linha a linha\nOpcao: ");
    if (scanf("%d", &modo) != 1 || (modo != 1 && modo != 2)) {
        Limpar_Buffer();
        Importador_CSV_Destruir(imp);
        return;
    }
    Limpar_Buffer();

    if (modo == 1) {
        while (1) {
            printf("Codigo da conta de contrapartida unica (ou [0] para cancelar): ");
            if (scanf(" %63s", cod_contra_unica) != 1) {
                Limpar_Buffer();
                continue;
            }
            Limpar_Buffer();
            if (strcmp(cod_contra_unica, "0") == 0) {
                Importador_CSV_Destruir(imp);
                return;
            }
            Conta *ct = Tabela_Contas_Buscar(tabela, cod_contra_unica);
            if (ct && Conta_Obter_Tipo(ct) == COM_VALOR && strcmp(cod_contra_unica, cod_banco) != 0) {
                break;
            }
            printf("[ERRO] Conta invalida, agrupadora ou igual a conta principal!\n");
        }
    }

    int importados = 0;
    int pulados = qtd_erros;

    for (int i = 0; i < qtd_validos; i++) {
        const Registro_CSV *reg = Importador_CSV_Obter_Valido_Indice(imp, i);
        const char *data_hora = Registro_CSV_Obter_Data_Hora(reg);
        const char *desc = Registro_CSV_Obter_Descricao(reg);
        unsigned long long centavos = Registro_CSV_Obter_Valor_Centavos(reg);
        int eh_saida = Registro_CSV_Eh_Saida(reg);

        char cod_contra[64];
        if (modo == 1) {
            strncpy(cod_contra, cod_contra_unica, sizeof(cod_contra) - 1);
            cod_contra[sizeof(cod_contra) - 1] = '\0';
        } else {
            printf("\nLinha %d: %.10s | %s | %sR$ %.2f\n",
                   Registro_CSV_Obter_Numero_Linha(reg), data_hora, desc,
                   eh_saida ? "-" : "+", centavos / 100.0);
            int pular = 0;
            while (1) {
                printf("Conta de contrapartida (ou [0] para pular esta linha): ");
                if (scanf(" %63s", cod_contra) != 1) {
                    Limpar_Buffer();
                    continue;
                }
                Limpar_Buffer();
                if (strcmp(cod_contra, "0") == 0) {
                    pular = 1;
                    break;
                }
                Conta *ct = Tabela_Contas_Buscar(tabela, cod_contra);
                if (ct && Conta_Obter_Tipo(ct) == COM_VALOR && strcmp(cod_contra, cod_banco) != 0) {
                    break;
                }
                printf("[ERRO] Conta invalida, agrupadora ou igual a conta principal!\n");
            }
            if (pular) {
                pulados++;
                continue;
            }
        }

        int id = Obter_Proximo_Id(colecao, agendamentos);
        Lancamento *l = Lancamento_Criar(id, data_hora, desc);
        if (!l) {
            pulados++;
            continue;
        }

        Tipo_Partida tipo_banco = eh_saida ? CREDITO : DEBITO;
        Tipo_Partida tipo_contra = eh_saida ? DEBITO : CREDITO;

        Partida *p1 = Partida_Criar(cod_banco, tipo_banco, centavos);
        Partida *p2 = Partida_Criar(cod_contra, tipo_contra, centavos);

        if (!p1 || !p2 || !Lancamento_Adicionar_Partida(l, p1) || !Lancamento_Adicionar_Partida(l, p2) ||
            !Lancamento_Validar_Regra_Ouro(l)) {
            Partida_Destruir(p1);
            Partida_Destruir(p2);
            Lancamento_Destruir(l);
            pulados++;
            continue;
        }

        Lancamento_Adicionar_Atributo(l, ATTR_IMPORTADO);

        if (strncmp(data_hora, data_atual, 10) > 0) {
            Lancamento_Adicionar_Atributo(l, ATTR_AGENDADO);
            if (!Fila_Agendamentos_Enfileirar(agendamentos, l)) {
                Lancamento_Destruir(l);
                pulados++;
                continue;
            }
            Historico_Operacoes_Registrar_Inclusao_Agendamento(historico, l);
        } else {
            if (!Colecao_Lancamentos_Adicionar(colecao, l)) {
                Lancamento_Destruir(l);
                pulados++;
                continue;
            }
            Conta_Atualizar_Saldo(conta_banco, (long long) centavos, tipo_banco);
            Conta *conta_contra = Tabela_Contas_Buscar(tabela, cod_contra);
            if (conta_contra) {
                Conta_Atualizar_Saldo(conta_contra, (long long) centavos, tipo_contra);
            }
            int pos = Colecao_Lancamentos_Buscar_Posicao_Por_Id(colecao, id);
            Historico_Operacoes_Registrar_Inclusao(historico, l, pos);
        }
        importados++;
    }

    Importador_CSV_Destruir(imp);

    printf("\n[SUCESSO] Importacao concluida! Importados: %d | Linhas puladas/invalidas: %d\n",
           importados, pulados);
    printf("\nPressione [0] e Enter para voltar: ");
    int v = 0;
    scanf("%d", &v);
    Limpar_Buffer();
}

static void formatar_dinheiro(unsigned long long centavos, char *destino, size_t tamanho) {
    if (centavos == 0ULL) {
        snprintf(destino, tamanho, "-");
        return;
    }
    snprintf(destino, tamanho, "%llu.%02llu", centavos / 100ULL, centavos % 100ULL);
}

void Menu_Balancete(Conta **categorias, int quantidade_categorias, const Colecao_Lancamentos *colecao) {
    Limpar_Tela();
    printf("================ BALANCETE DE VERIFICACAO ================\n\n");
    printf("[1] Todo o periodo\n[2] Informar periodo\n\n[0] Voltar\nOpcao: ");

    int op = -1;
    if (scanf("%d", &op) != 1) {
        Limpar_Buffer();
        return;
    }
    Limpar_Buffer();
    if (op != 1 && op != 2) return;

    char data_ini[20] = "0000/00/00 00:00:00";
    char data_fim[20] = "9999/99/99 00:00:00";

    if (op == 2) {
        printf("\nData inicial\n");
        if (!Ler_Data(data_ini, sizeof(data_ini))) {
            printf("\n[ERRO] Data invalida!\n");
            Esperar(1.5);
            return;
        }
        printf("Data final\n");
        if (!Ler_Data(data_fim, sizeof(data_fim))) {
            printf("\n[ERRO] Data invalida!\n");
            Esperar(1.5);
            return;
        }
        if (strncmp(data_ini, data_fim, 10) > 0) {
            printf("\n[ERRO] A data inicial nao pode ser posterior a data final!\n");
            Esperar(1.5);
            return;
        }
    }

    Balancete *b = Balancete_Gerar(categorias, quantidade_categorias, colecao, data_ini, data_fim);
    if (!b) {
        printf("\n[ERRO] Nao foi possivel gerar o balancete.\n");
        Esperar(1.5);
        return;
    }

    Limpar_Tela();
    printf("================ BALANCETE DE VERIFICACAO ================\n");
    if (op == 1) printf("Periodo: todo o periodo\n");
    else printf("Periodo: %.10s a %.10s\n", data_ini, data_fim);
    printf("Valores em R$. Considera apenas lancamentos efetivados.\n\n");

    printf("%-42s %14s %14s %14s %14s\n", "Conta", "Debitos", "Creditos", "Saldo devedor", "Saldo credor");
    for (int i = 0; i < 42 + 4 * 15; i++) putchar('-');
    putchar('\n');

    char rotulo[256], c1[32], c2[32], c3[32], c4[32];
    int qtd = Balancete_Obter_Quantidade_Linhas(b);
    for (int i = 0; i < qtd; i++) {
        const Conta *ct = Balancete_Obter_Conta(b, i);
        snprintf(rotulo, sizeof(rotulo), "%*s%s - %s", Balancete_Obter_Nivel(b, i) * 2, "",
                 Conta_Obter_Codigo(ct), Conta_Obter_Nome(ct));
        formatar_dinheiro(Balancete_Obter_Debitos(b, i), c1, sizeof(c1));
        formatar_dinheiro(Balancete_Obter_Creditos(b, i), c2, sizeof(c2));
        formatar_dinheiro(Balancete_Obter_Saldo_Devedor(b, i), c3, sizeof(c3));
        formatar_dinheiro(Balancete_Obter_Saldo_Credor(b, i), c4, sizeof(c4));
        printf("%-42.42s %14s %14s %14s %14s\n", rotulo, c1, c2, c3, c4);
    }

    for (int i = 0; i < 42 + 4 * 15; i++) putchar('-');
    putchar('\n');
    formatar_dinheiro(Balancete_Obter_Total_Debitos(b), c1, sizeof(c1));
    formatar_dinheiro(Balancete_Obter_Total_Creditos(b), c2, sizeof(c2));
    formatar_dinheiro(Balancete_Obter_Total_Saldos_Devedores(b), c3, sizeof(c3));
    formatar_dinheiro(Balancete_Obter_Total_Saldos_Credores(b), c4, sizeof(c4));
    printf("%-42s %14s %14s %14s %14s\n", "TOTAIS", c1, c2, c3, c4);
    printf("\nContas agrupadoras mostram a soma das subcontas; os totais somam apenas as contas que recebem valores.\n\n");

    if (Balancete_Fecha(b)) {
        printf("[OK] O balancete FECHA: total de debitos = total de creditos e\n"
               "     total de saldos devedores = total de saldos credores.\n");
    } else {
        printf("[ERRO] O balancete NAO fecha! Ha inconsistencia nos lancamentos.\n");
        if (Balancete_Obter_Partidas_Ignoradas(b) > 0) {
            printf("       Partidas em contas inexistentes ou agrupadoras: %d\n",
                   Balancete_Obter_Partidas_Ignoradas(b));
        }
    }
    Balancete_Destruir(b);

    printf("\nPressione [0] e Enter para voltar: ");
    int v = 0;
    if (scanf("%d", &v) != 1) {
        Limpar_Buffer();
        return;
    }
    Limpar_Buffer();
}

static int ler_percentual_usuario(double *pct_out) {
    char buf[64];
    if (scanf(" %63s", buf) != 1) {
        Limpar_Buffer();
        return 0;
    }
    Limpar_Buffer();

    for (size_t i = 0; buf[i] != '\0'; i++) {
        if (buf[i] == ',') buf[i] = '.';
    }

    char *fim = NULL;
    double val = strtod(buf, &fim);
    if (fim == buf || *fim != '\0') return 0;

    *pct_out = val;
    return 1;
}

void Menu_Relatorio_Investimentos(Conta **categorias, const Tabela_Contas *tabela,
                                  const Colecao_Lancamentos *colecao) {
    char cod_filtro[64] = "";
    unsigned long long meta_cent = 0;
    double meta_pct = 20.0;
    int opt = -1;

    while (opt != 0) {
        Limpar_Tela();
        printf("=============================================================================\n");
        if (cod_filtro[0] == '\0') {
            printf("              PAINEL DE METAS E INVESTIMENTOS (VISAO GERAL)                  \n");
        } else {
            printf("            PAINEL DE METAS E INVESTIMENTOS (CONTA: %s)\n", cod_filtro);
        }
        printf("=============================================================================\n\n");

        Relatorio_Exibir_Distribuicao_Ativos(categorias[0], categorias[1]);

        if (cod_filtro[0] == '\0') {
            Relatorio_Exibir_Resumo_Geral_Mensal(categorias[0], colecao, (long long) meta_cent, meta_pct);
        } else {
            Conta *conta_invest = Tabela_Contas_Buscar(tabela, cod_filtro);
            if (conta_invest) {
                Relatorio_Exibir_Carteira_Investimentos(conta_invest, colecao, (long long) meta_cent);
                Relatorio_Exibir_Aportes_Mensais(cod_filtro, colecao, meta_pct);
            } else {
                cod_filtro[0] = '\0';
            }
        }

        printf("-----------------------------------------------------------------------------\n");
        printf("[1] Filtrar conta/carteira (ex: 1.4, 1.3)   [2] Ver visao geral\n");
        printf("[3] Definir meta de valor (R$)              [4] Definir meta mensal (%%)\n");
        printf("[0] Voltar ao menu principal\nOpcao: ");

        if (scanf("%d", &opt) != 1) {
            Limpar_Buffer();
            opt = -1;
            continue;
        }
        Limpar_Buffer();

        if (opt == 1) {
            char nova_conta[64];
            printf("Codigo da conta de Ativo (ex: 1.4 ou 1.3): ");
            if (scanf(" %63s", nova_conta) != 1) {
                Limpar_Buffer();
                continue;
            }
            Limpar_Buffer();

            Conta *ct = Tabela_Contas_Buscar(tabela, nova_conta);
            if (!ct || nova_conta[0] != '1') {
                printf("[ERRO] Informe uma conta valida da categoria 1 (Ativo)!\n");
                Esperar(1.5);
                continue;
            }
            if (strcmp(nova_conta, "1") == 0) {
                cod_filtro[0] = '\0';
            } else {
                strncpy(cod_filtro, nova_conta, sizeof(cod_filtro) - 1);
                cod_filtro[sizeof(cod_filtro) - 1] = '\0';
            }
        } else if (opt == 2) {
            cod_filtro[0] = '\0';
        } else if (opt == 3) {
            unsigned long long nova_meta = 0;
            printf("Nova meta de valor (0 para limpar) - ");
            if (Ler_Valor_Centavos(&nova_meta)) {
                meta_cent = nova_meta;
            } else {
                printf("[ERRO] Valor invalido!\n");
                Esperar(1.2);
            }
        } else if (opt == 4) {
            double nova_pct = 0.0;
            printf("Nova meta mensal em %% da receita (1 a 100, ex: 20 ou 30): ");
            if (ler_percentual_usuario(&nova_pct) && nova_pct > 0.0 && nova_pct <= 100.0) {
                meta_pct = nova_pct;
            } else {
                printf("[ERRO] Percentual invalido!\n");
                Esperar(1.2);
            }
        }
    }
}

void Menu_Despesas_Por_Categoria(Conta **categorias, const Colecao_Lancamentos *colecao) {
    Limpar_Tela();
    printf("================ DESPESAS POR CATEGORIA ================\n\n");
    printf("[1] Todo o periodo\n[2] Informar periodo\n\n[0] Voltar\nOpcao: ");

    int op = -1;
    if (scanf("%d", &op) != 1) {
        Limpar_Buffer();
        return;
    }
    Limpar_Buffer();
    if (op != 1 && op != 2) return;

    char data_ini[20] = "0000/00/00 00:00:00";
    char data_fim[20] = "9999/99/99 00:00:00";

    if (op == 2) {
        printf("\nData inicial\n");
        if (!Ler_Data(data_ini, sizeof(data_ini))) {
            printf("\n[ERRO] Data invalida!\n");
            Esperar(1.5);
            return;
        }
        printf("Data final\n");
        if (!Ler_Data(data_fim, sizeof(data_fim))) {
            printf("\n[ERRO] Data invalida!\n");
            Esperar(1.5);
            return;
        }
        if (strncmp(data_ini, data_fim, 10) > 0) {
            printf("\n[ERRO] A data inicial nao pode ser posterior a data final!\n");
            Esperar(1.5);
            return;
        }
    }

    Limpar_Tela();
    printf("================ DESPESAS POR CATEGORIA ================\n");
    if (op == 1) printf("Periodo: todo o periodo\n");
    else printf("Periodo: %.10s a %.10s\n", data_ini, data_fim);
    printf("Valores em R$. Considera apenas lancamentos efetivados.\n\n");

    if (!Relatorio_Exibir_Despesas_Por_Categoria(categorias[3], colecao, data_ini, data_fim)) {
        printf("[ERRO] Nao foi possivel gerar o relatorio.\n");
    }

    printf("\nPressione [0] e Enter para voltar: ");
    int v = 0;
    if (scanf("%d", &v) != 1) {
        Limpar_Buffer();
        return;
    }
    Limpar_Buffer();
}

int Menu_Principal(Conta **categorias, Tabela_Contas *tabela, Colecao_Lancamentos *colecao,
                   Historico_Operacoes *historico, Fila_Agendamentos *agendamentos, char *data_atual) {
    Limpar_Tela();
    printf("--------------------- MENU MINUS ---------------------\n");
    printf("Data atual: %.10s\n\n", data_atual);
    printf("[1]  Criar contas\n");
    printf("[2]  Registrar lancamentos\n");
    printf("[3]  Listar lancamentos\n");
    printf("[4]  Exibir saldo\n");
    printf("[5]  Editar lancamento\n");
    printf("[6]  Remover lancamento\n");
    printf("[7]  Desfazer ultima operacao\n");
    printf("[8]  Refazer ultima operacao\n");
    printf("[9]  Listar agendamentos\n");
    printf("[10] Avancar data atual\n");
    printf("[11] Extrato de uma conta\n");
    printf("[12] Importar extrato CSV\n");
    printf("[13] Marcar/desmarcar atributos\n");
    printf("[14] Filtrar por atributos\n");
    printf("[15] Balancete de verificacao\n");
    printf("[16] Relatorio de metas e investimentos\n");
    printf("[17] Extrato por periodo\n");
    printf("[18] Despesas por categoria\n\n\n");
    printf("[0]  Desligar o MINUS\n\n\nOpcao: ");

    int opt = -1;
    if (scanf("%d", &opt) != 1) {
        Limpar_Buffer();
        return CONTINUAR;
    }
    Limpar_Buffer();

    if (opt == 1) Menu_Criar_Conta(categorias, 5, tabela);
    else if (opt == 2) Menu_Registrar_Lancamento(tabela, colecao, historico, agendamentos, data_atual);
    else if (opt == 3) Menu_Listar_Lancamentos(colecao);
    else if (opt == 4) Menu_Exibir_Saldo(categorias, 5);
    else if (opt == 5) Menu_Editar_Lancamento(tabela, colecao, historico, agendamentos);
    else if (opt == 6) Menu_Remover_Lancamento(tabela, colecao, historico, agendamentos);
    else if (opt == 7) Menu_Desfazer_Operacao(tabela, colecao, historico, agendamentos);
    else if (opt == 8) Menu_Refazer_Operacao(tabela, colecao, historico, agendamentos);
    else if (opt == 9) Menu_Listar_Agendamentos(agendamentos);
    else if (opt == 10) Menu_Avancar_Data(tabela, colecao, historico, agendamentos, data_atual);
    else if (opt == 11) Menu_Extrato(tabela, colecao);
    else if (opt == 12) Menu_Importar_Extrato(tabela, colecao, historico, agendamentos, data_atual);
    else if (opt == 13) Menu_Marcar_Atributos(colecao, agendamentos);
    else if (opt == 14) Menu_Filtrar_Por_Atributos(colecao, agendamentos);
    else if (opt == 15) Menu_Balancete(categorias, 5, colecao);
    else if (opt == 16) Menu_Relatorio_Investimentos(categorias, tabela, colecao);
    else if (opt == 17) Menu_Extrato_Periodo(tabela, colecao);
    else if (opt == 18) Menu_Despesas_Por_Categoria(categorias, colecao);
    else if (opt == 0) return SAIR;

    return CONTINUAR;
}
