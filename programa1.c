/*
 * programa1.c
 * Conversor de expressões infixas para pós-fixas (Notação Polonesa Reversa)
 * Utiliza o algoritmo Shunting-yard com diagrama de transição (switch/case)
 * e tabela de símbolos estática.
 *
 * Compilar: gcc -Wall -o programa1 programa1.c
 * Executar: ./programa1 entrada1.txt
 */

#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>

/* =====================================================================
 * Constantes e definições
 * ===================================================================== */

#define TAM_MAX_PILHA   100   /* Tamanho máximo da pilha de operadores       */
#define TAM_MAX_LINHA   256   /* Tamanho máximo de uma linha de entrada      */
#define TAM_MAX_SAIDA   512   /* Tamanho máximo da string de saída           */
#define TAM_TABELA      6     /* Quantidade de símbolos na tabela            */

/* Tipos de símbolo na tabela */
#define OPERADOR      1
#define PARENTESE_E   2
#define PARENTESE_D   3

/* Estados do diagrama de transição */
#define ESTADO_INICIAL        0
#define ESTADO_NUMERO         1
#define ESTADO_OPERADOR       2
#define ESTADO_PARENTESE_ESQ  3
#define ESTADO_PARENTESE_DIR  4
#define ESTADO_ESPACO         5
#define ESTADO_PONTO_VIRGULA  6
#define ESTADO_FIM_ENTRADA    7
#define ESTADO_ERRO           99

/* =====================================================================
 * Estruturas de dados
 * ===================================================================== */

/* Entrada da tabela de símbolos para operadores e parênteses */
typedef struct {
    char simbolo;       /* Caractere do operador ou parêntese  */
    int  precedencia;   /* Nível de precedência (maior = mais forte) */
    int  tipo;          /* Tipo: OPERADOR, PARENTESE_E ou PARENTESE_D */
} EntradaTabela;

/* Pilha de caracteres (usada para operadores durante a conversão) */
typedef struct {
    char elementos[TAM_MAX_PILHA];  /* Armazena os caracteres da pilha */
    int  topo;                      /* Índice do topo da pilha (-1 = vazia) */
} Pilha;

/* =====================================================================
 * Variáveis globais — tabela de símbolos (vetor estático)
 * ===================================================================== */

static EntradaTabela tabelaSimbolos[TAM_TABELA];

/* =====================================================================
 * Funções da tabela de símbolos
 * ===================================================================== */

/*
 * inicializarTabela()
 * Preenche a tabela de símbolos com os operadores e parênteses suportados.
 * A precedência segue a convenção matemática:
 *   '+' e '-' → precedência 1 (menor)
 *   '*' e '/' → precedência 2 (maior)
 *   '(' e ')' → precedência 0 (não se comparam diretamente)
 */
void inicializarTabela(void)
{
    /* Operador de adição */
    tabelaSimbolos[0].simbolo     = '+';
    tabelaSimbolos[0].precedencia = 1;
    tabelaSimbolos[0].tipo        = OPERADOR;

    /* Operador de subtração */
    tabelaSimbolos[1].simbolo     = '-';
    tabelaSimbolos[1].precedencia = 1;
    tabelaSimbolos[1].tipo        = OPERADOR;

    /* Operador de multiplicação */
    tabelaSimbolos[2].simbolo     = '*';
    tabelaSimbolos[2].precedencia = 2;
    tabelaSimbolos[2].tipo        = OPERADOR;

    /* Operador de divisão */
    tabelaSimbolos[3].simbolo     = '/';
    tabelaSimbolos[3].precedencia = 2;
    tabelaSimbolos[3].tipo        = OPERADOR;

    /* Parêntese esquerdo */
    tabelaSimbolos[4].simbolo     = '(';
    tabelaSimbolos[4].precedencia = 0;
    tabelaSimbolos[4].tipo        = PARENTESE_E;

    /* Parêntese direito */
    tabelaSimbolos[5].simbolo     = ')';
    tabelaSimbolos[5].precedencia = 0;
    tabelaSimbolos[5].tipo        = PARENTESE_D;
}

/*
 * consultarPrecedencia()
 * Busca na tabela de símbolos a precedência do operador informado.
 * Retorna a precedência se encontrado, ou -1 caso contrário.
 */
int consultarPrecedencia(char operador)
{
    int i;
    for (i = 0; i < TAM_TABELA; i++) {
        if (tabelaSimbolos[i].simbolo == operador) {
            return tabelaSimbolos[i].precedencia;
        }
    }
    return -1; /* Símbolo não encontrado na tabela */
}

/*
 * consultarTipo()
 * Busca na tabela de símbolos o tipo do caractere informado.
 * Retorna o tipo se encontrado, ou 0 caso contrário.
 */
int consultarTipo(char caractere)
{
    int i;
    for (i = 0; i < TAM_TABELA; i++) {
        if (tabelaSimbolos[i].simbolo == caractere) {
            return tabelaSimbolos[i].tipo;
        }
    }
    return 0; /* Caractere não está na tabela */
}

/* =====================================================================
 * Funções da pilha
 * ===================================================================== */

/*
 * inicializarPilha()
 * Inicializa a pilha definindo o topo como -1 (pilha vazia).
 */
void inicializarPilha(Pilha *p)
{
    p->topo = -1;
}

/*
 * pilhaVazia()
 * Verifica se a pilha está vazia.
 * Retorna 1 se vazia, 0 caso contrário.
 */
int pilhaVazia(Pilha *p)
{
    return (p->topo == -1);
}

/*
 * empilhar()
 * Insere um caractere no topo da pilha.
 * Retorna 1 em caso de sucesso, 0 se a pilha estiver cheia.
 */
int empilhar(Pilha *p, char c)
{
    if (p->topo >= TAM_MAX_PILHA - 1) {
        printf("Erro: pilha cheia, nao foi possivel empilhar '%c'.\n", c);
        return 0;
    }
    p->topo++;
    p->elementos[p->topo] = c;
    return 1;
}

/*
 * desempilhar()
 * Remove e retorna o caractere do topo da pilha.
 * Retorna '\0' se a pilha estiver vazia.
 */
char desempilhar(Pilha *p)
{
    if (pilhaVazia(p)) {
        return '\0';
    }
    char c = p->elementos[p->topo];
    p->topo--;
    return c;
}

/*
 * topoPilha()
 * Retorna o caractere no topo da pilha sem removê-lo.
 * Retorna '\0' se a pilha estiver vazia.
 */
char topoPilha(Pilha *p)
{
    if (pilhaVazia(p)) {
        return '\0';
    }
    return p->elementos[p->topo];
}

/* =====================================================================
 * Função auxiliar para adicionar texto à saída
 * ===================================================================== */

/*
 * adicionarSaida()
 * Concatena uma string ao buffer de saída, separando tokens com espaço.
 * O parâmetro 'primeiro' indica se já houve alguma saída anterior.
 */
void adicionarSaida(char *saida, const char *token, int *primeiro)
{
    if (!(*primeiro)) {
        strcat(saida, " ");
    }
    strcat(saida, token);
    *primeiro = 0;
}

/* =====================================================================
 * Função principal de conversão: infixa → pós-fixa
 * Implementada com diagrama de transição (switch/case nos estados)
 * ===================================================================== */

/*
 * converterInfixaPosFixa()
 * Converte uma expressão infixa (terminada por ';') em notação pós-fixa
 * utilizando o algoritmo Shunting-yard com diagrama de transição.
 *
 * Parâmetros:
 *   expressao — string com a expressão infixa
 *   saida     — buffer para armazenar o resultado em pós-fixa
 *
 * Retorna:
 *   0 em caso de sucesso, -1 em caso de erro.
 */
int converterInfixaPosFixa(const char *expressao, char *saida)
{
    Pilha pilhaOp;                  /* Pilha de operadores                */
    int estado = ESTADO_INICIAL;    /* Estado atual do diagrama           */
    int i = 0;                      /* Índice na expressão de entrada     */
    int primeiro = 1;               /* Flag: primeiro token na saída?     */
    char c;                         /* Caractere atual                    */
    char bufNumero[TAM_MAX_LINHA];  /* Buffer para acumular dígitos       */
    int  posNumero = 0;             /* Posição no buffer de número        */
    char opStr[2];                  /* String temporária para operador    */
    char topo;                      /* Auxiliar para o topo da pilha      */

    /* Inicializações */
    inicializarPilha(&pilhaOp);
    saida[0] = '\0';

    /* Loop principal do diagrama de transição */
    while (estado != ESTADO_FIM_ENTRADA && estado != ESTADO_ERRO) {
        c = expressao[i];

        switch (estado) {

        /* ---- Estado 0: Inicial ----
         * Lê o caractere atual e decide para qual estado transitar. */
        case ESTADO_INICIAL:
            if (c == '\0' || c == '\n' || c == '\r') {
                /* Fim da linha sem ponto-e-vírgula; tratar como fim */
                estado = ESTADO_PONTO_VIRGULA;
            } else if (isdigit((unsigned char)c)) {
                /* Início de um número: transição para estado 1 */
                posNumero = 0;
                estado = ESTADO_NUMERO;
                /* Não avança i; será consumido no estado 1 */
            } else if (c == '(') {
                estado = ESTADO_PARENTESE_ESQ;
            } else if (c == ')') {
                estado = ESTADO_PARENTESE_DIR;
            } else if (c == '+' || c == '-' || c == '*' || c == '/') {
                estado = ESTADO_OPERADOR;
            } else if (c == ' ' || c == '\t') {
                estado = ESTADO_ESPACO;
            } else if (c == ';') {
                estado = ESTADO_PONTO_VIRGULA;
            } else if (c == '$') {
                estado = ESTADO_FIM_ENTRADA;
            } else {
                estado = ESTADO_ERRO;
            }
            break;

        /* ---- Estado 1: Leitura de número ----
         * Acumula dígitos consecutivos para formar um número inteiro. */
        case ESTADO_NUMERO:
            if (isdigit((unsigned char)c)) {
                bufNumero[posNumero] = c;
                posNumero++;
                i++; /* Avança para o próximo caractere */
            } else {
                /* Fim do número: adiciona à saída */
                bufNumero[posNumero] = '\0';
                adicionarSaida(saida, bufNumero, &primeiro);
                /* Retorna ao estado inicial sem avançar i */
                estado = ESTADO_INICIAL;
            }
            break;

        /* ---- Estado 2: Operador encontrado ----
         * Verifica precedência e desempilha operadores com precedência
         * maior ou igual antes de empilhar o operador atual. */
        case ESTADO_OPERADOR:
        {
            int precAtual = consultarPrecedencia(c);

            /*
             * Enquanto houver operador no topo da pilha com precedência
             * maior ou igual ao operador atual (e não for parêntese),
             * desempilha e envia para a saída.
             */
            while (!pilhaVazia(&pilhaOp)) {
                topo = topoPilha(&pilhaOp);
                if (topo == '(') {
                    break; /* Parêntese esquerdo: para */
                }
                int precTopo = consultarPrecedencia(topo);
                if (precTopo >= precAtual) {
                    topo = desempilhar(&pilhaOp);
                    opStr[0] = topo;
                    opStr[1] = '\0';
                    adicionarSaida(saida, opStr, &primeiro);
                } else {
                    break;
                }
            }

            /* Empilha o operador atual */
            empilhar(&pilhaOp, c);
            i++;
            estado = ESTADO_INICIAL;
            break;
        }

        /* ---- Estado 3: Parêntese esquerdo '(' ----
         * Empilha o parêntese esquerdo. */
        case ESTADO_PARENTESE_ESQ:
            empilhar(&pilhaOp, c);
            i++;
            estado = ESTADO_INICIAL;
            break;

        /* ---- Estado 4: Parêntese direito ')' ----
         * Desempilha operadores até encontrar o '(' correspondente. */
        case ESTADO_PARENTESE_DIR:
        {
            int encontrouParentese = 0;

            while (!pilhaVazia(&pilhaOp)) {
                topo = desempilhar(&pilhaOp);
                if (topo == '(') {
                    encontrouParentese = 1;
                    break;
                }
                opStr[0] = topo;
                opStr[1] = '\0';
                adicionarSaida(saida, opStr, &primeiro);
            }

            if (!encontrouParentese) {
                printf("Erro: parentese direito ')' sem correspondente '(' na posicao %d.\n", i + 1);
                return -1;
            }

            i++;
            estado = ESTADO_INICIAL;
            break;
        }

        /* ---- Estado 5: Espaço ----
         * Ignora espaços e tabulações, retorna ao estado inicial. */
        case ESTADO_ESPACO:
            i++;
            estado = ESTADO_INICIAL;
            break;

        /* ---- Estado 6: Ponto-e-vírgula ';' ----
         * Fim da expressão: desempilha todos os operadores restantes. */
        case ESTADO_PONTO_VIRGULA:
            while (!pilhaVazia(&pilhaOp)) {
                topo = desempilhar(&pilhaOp);
                if (topo == '(') {
                    printf("Erro: parentese esquerdo '(' sem correspondente ')'.\n");
                    return -1;
                }
                opStr[0] = topo;
                opStr[1] = '\0';
                adicionarSaida(saida, opStr, &primeiro);
            }
            estado = ESTADO_FIM_ENTRADA;
            break;

        /* ---- Estado 99: Erro ----
         * Caractere inválido encontrado. */
        case ESTADO_ERRO:
            printf("Erro: caractere invalido '%c' encontrado na posicao %d.\n", c, i + 1);
            return -1;

        default:
            printf("Erro: estado desconhecido %d.\n", estado);
            return -1;
        }
    }

    return 0; /* Sucesso */
}

/* =====================================================================
 * Função main()
 * ===================================================================== */

int main(int argc, char *argv[])
{
    FILE *arquivo;
    char linha[TAM_MAX_LINHA];
    char saida[TAM_MAX_SAIDA];
    int numExpressao = 1;

    /* Verificação dos argumentos de linha de comando */
    if (argc < 2) {
        printf("Uso: %s <arquivo_de_entrada>\n", argv[0]);
        printf("Exemplo: %s entrada1.txt\n", argv[0]);
        return 1;
    }

    /* Abertura do arquivo de entrada */
    arquivo = fopen(argv[1], "r");
    if (arquivo == NULL) {
        printf("Erro: nao foi possivel abrir o arquivo '%s'.\n", argv[1]);
        return 1;
    }

    /* Inicialização da tabela de símbolos */
    inicializarTabela();

    printf("============================================================\n");
    printf("  Conversor de Expressoes Infixas para Pos-fixas (RPN)\n");
    printf("  Algoritmo: Shunting-yard com Diagrama de Transicao\n");
    printf("============================================================\n\n");

    /* Leitura do arquivo linha a linha */
    while (fgets(linha, TAM_MAX_LINHA, arquivo) != NULL) {

        /* Remove o '\n' final, se houver */
        int tam = (int)strlen(linha);
        if (tam > 0 && linha[tam - 1] == '\n') {
            linha[tam - 1] = '\0';
            tam--;
        }
        /* Remove '\r' caso exista (arquivos Windows) */
        if (tam > 0 && linha[tam - 1] == '\r') {
            linha[tam - 1] = '\0';
            tam--;
        }

        /* Verifica se a linha contém apenas '$' (fim de entrada) */
        if (tam == 1 && linha[0] == '$') {
            printf("--- Fim da entrada ($) ---\n");
            break;
        }

        /* Ignora linhas vazias */
        if (tam == 0) {
            continue;
        }

        /* Converte a expressão e exibe o resultado */
        printf("Expressao %d (infixa):   %s\n", numExpressao, linha);

        if (converterInfixaPosFixa(linha, saida) == 0) {
            printf("Expressao %d (pos-fixa): %s\n", numExpressao, saida);
        } else {
            printf("Expressao %d: falha na conversao.\n", numExpressao);
        }
        printf("\n");

        numExpressao++;
    }

    /* Fechamento do arquivo */
    fclose(arquivo);

    printf("============================================================\n");
    printf("  Processamento concluido. Total: %d expressao(oes).\n", numExpressao - 1);
    printf("============================================================\n");

    return 0;
}
