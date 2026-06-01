/*
 * programa3.c — Analisador Léxico com Diagrama de Transição (switch/case)
 *
 * Este programa implementa um analisador léxico utilizando uma máquina de
 * estados explícita com switch/case. Cada estado do diagrama de transição
 * é tratado em um case separado, e as transições ocorrem com base no
 * caractere atual da entrada.
 *
 * Estados:
 *   0  — Inicial: decide próximo estado com base no caractere lido
 *   1  — Lendo número inteiro (acumulando dígitos)
 *   2  — Lendo parte decimal (após '.')
 *   3  — Lendo identificador ou palavra-chave
 *   4  — Operador relacional '<' (pode ser < ou <=)
 *   5  — Operador relacional '>' (pode ser > ou >=)
 *   6  — Operador '=' (pode ser = ou ==)
 *   7  — Operador '!' (deve ser !=)
 *   8  — Possível início de comentário ('/' lido)
 *   9  — Dentro de comentário de linha (//)
 *  10  — Dentro de comentário de bloco
 *  11  — Possível fim de comentário de bloco ('*' lido dentro do bloco)
 *  12  — Operador aritmético reconhecido (+, -, *)
 *  13  — Ponto-e-vírgula reconhecido
 *  14  — Fim do código fonte ($)
 *  99  — Erro: caractere inválido
 *
 * Compilar: gcc -Wall -o programa3 programa3.c
 * Executar: ./programa3 entrada2.txt
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ============================================================
 * Definição dos tipos de token reconhecidos pelo analisador
 * ============================================================ */
typedef enum {
    TOKEN_PALAVRA_CHAVE,    /* Palavras reservadas: if, else, while, etc. */
    TOKEN_IDENTIFICADOR,    /* Nomes definidos pelo programador            */
    TOKEN_NUMERO_INTEIRO,   /* Literais numéricos inteiros: 10, 42         */
    TOKEN_NUMERO_DECIMAL,   /* Literais numéricos decimais: 3.14           */
    TOKEN_OP_ARITMETICO,    /* Operadores: +, -, *, /                      */
    TOKEN_OP_RELACIONAL,    /* Operadores: <, <=, >, >=, ==, !=            */
    TOKEN_PONTO_VIRGULA,    /* Delimitador de fim de linha: ;              */
    TOKEN_FIM_CODIGO,       /* Marcador de fim do código fonte: $          */
    TOKEN_ERRO              /* Caractere inválido ou erro léxico           */
} TipoToken;

/* ============================================================
 * Estrutura de um token reconhecido
 * ============================================================ */
typedef struct {
    TipoToken tipo;     /* Tipo do token (enum acima)                  */
    char lexema[100];   /* Texto original extraído do código fonte     */
    int linha;          /* Número da linha onde o token foi encontrado */
} Token;

/* ============================================================
 * Entrada da tabela de símbolos
 * ============================================================ */
typedef struct {
    char nome[50];  /* Nome do símbolo (identificador ou palavra-chave) */
    int tipo;       /* Tipo: 0 = palavra-chave, 1 = identificador       */
} EntradaTabela;

/* ============================================================
 * Variáveis globais
 * ============================================================ */

/* Buffer que armazena todo o código fonte lido do arquivo */
char codigoFonte[10000];

/* Posição atual de leitura no buffer do código fonte */
int posicao = 0;

/* Número da linha atual (começa em 1) */
int linha = 1;

/* Vetor de tokens reconhecidos e contador */
Token tokens[1000];
int numTokens = 0;

/* Tabela de símbolos (array estático) e seu tamanho atual */
EntradaTabela tabelaSimbolos[200];
int tamTabela = 0;

/* ============================================================
 * inicializarTabela — Preenche a tabela com as palavras-chave
 *
 * As palavras reservadas da linguagem são inseridas na tabela
 * de símbolos antes do início da análise léxica, com tipo 0
 * (palavra-chave).
 * ============================================================ */
void inicializarTabela(void)
{
    /* Lista de palavras reservadas da linguagem */
    const char *palavrasChave[] = {
        "if", "else", "while", "for", "int",
        "float", "return", "void", "char", "double"
    };
    int numPalavras = 10;
    int i;

    for (i = 0; i < numPalavras; i++) {
        strcpy(tabelaSimbolos[i].nome, palavrasChave[i]);
        tabelaSimbolos[i].tipo = 0; /* 0 = palavra-chave */
    }

    tamTabela = numPalavras;
}

/* ============================================================
 * buscarTabela — Procura um nome na tabela de símbolos
 *
 * Retorna o índice se encontrar, ou -1 caso contrário.
 * ============================================================ */
int buscarTabela(char *nome)
{
    int i;
    for (i = 0; i < tamTabela; i++) {
        if (strcmp(tabelaSimbolos[i].nome, nome) == 0) {
            return i;
        }
    }
    return -1;
}

/* ============================================================
 * inserirTabela — Insere um novo identificador na tabela
 *
 * Verifica se já existe antes de inserir. Se a tabela estiver
 * cheia, exibe mensagem de erro.
 * ============================================================ */
void inserirTabela(char *nome, TipoToken tipo)
{
    /* Só insere se ainda não existir na tabela */
    if (buscarTabela(nome) == -1) {
        if (tamTabela >= 200) {
            printf("Erro: tabela de simbolos cheia!\n");
            return;
        }
        strcpy(tabelaSimbolos[tamTabela].nome, nome);
        /* tipo 0 = palavra-chave, tipo 1 = identificador */
        tabelaSimbolos[tamTabela].tipo = (tipo == TOKEN_PALAVRA_CHAVE) ? 0 : 1;
        tamTabela++;
    }
}

/* ============================================================
 * imprimirTabela — Exibe toda a tabela de símbolos
 *
 * Mostra índice, nome e tipo (palavra-chave ou identificador)
 * para cada entrada da tabela.
 * ============================================================ */
void imprimirTabela(void)
{
    int i;

    printf("\n========================================\n");
    printf("       TABELA DE SIMBOLOS\n");
    printf("========================================\n");
    printf("%-6s %-20s %-15s\n", "Idx", "Nome", "Tipo");
    printf("----------------------------------------\n");

    for (i = 0; i < tamTabela; i++) {
        printf("%-6d %-20s %-15s\n",
               i,
               tabelaSimbolos[i].nome,
               (tabelaSimbolos[i].tipo == 0) ? "Palavra-chave" : "Identificador");
    }

    printf("========================================\n");
    printf("Total de entradas: %d\n", tamTabela);
}

/* ============================================================
 * tipoTokenParaString — Converte o enum TipoToken para string
 *
 * Retorna uma string descritiva para cada tipo de token,
 * usada na impressão dos resultados.
 * ============================================================ */
const char* tipoTokenParaString(TipoToken t)
{
    switch (t) {
        case TOKEN_PALAVRA_CHAVE:   return "PALAVRA_CHAVE";
        case TOKEN_IDENTIFICADOR:   return "IDENTIFICADOR";
        case TOKEN_NUMERO_INTEIRO:  return "NUMERO_INTEIRO";
        case TOKEN_NUMERO_DECIMAL:  return "NUMERO_DECIMAL";
        case TOKEN_OP_ARITMETICO:   return "OP_ARITMETICO";
        case TOKEN_OP_RELACIONAL:   return "OP_RELACIONAL";
        case TOKEN_PONTO_VIRGULA:   return "PONTO_VIRGULA";
        case TOKEN_FIM_CODIGO:      return "FIM_CODIGO";
        case TOKEN_ERRO:            return "ERRO";
        default:                    return "DESCONHECIDO";
    }
}

/* ============================================================
 * adicionarToken — Adiciona um token ao vetor de tokens
 *
 * Função auxiliar que encapsula a criação e armazenamento de
 * um token reconhecido.
 * ============================================================ */
void adicionarToken(TipoToken tipo, const char *lexema, int linhaToken)
{
    if (numTokens >= 1000) {
        printf("Erro: numero maximo de tokens atingido!\n");
        return;
    }

    tokens[numTokens].tipo = tipo;
    strncpy(tokens[numTokens].lexema, lexema, 99);
    tokens[numTokens].lexema[99] = '\0';
    tokens[numTokens].linha = linhaToken;
    numTokens++;
}

/* ============================================================
 * analisadorLexico — Função principal do analisador léxico
 *
 * Implementa o diagrama de transição como uma máquina de
 * estados usando switch/case. O laço principal percorre o
 * buffer do código fonte, e o estado atual determina como
 * cada caractere é processado.
 *
 * A cada iteração:
 *   1. Verifica o estado atual (switch)
 *   2. Lê o caractere na posição atual
 *   3. Decide a transição (próximo estado)
 *   4. Quando um token é completamente reconhecido, ele é
 *      emitido e o estado retorna a 0 (inicial)
 * ============================================================ */
void analisadorLexico(void)
{
    int estado = 0;         /* Estado atual da máquina              */
    char c;                 /* Caractere atual sendo analisado      */
    char buffer[100];       /* Buffer para acumular o lexema        */
    int bufIdx = 0;         /* Índice atual no buffer do lexema     */
    int linhaInicio = 1;    /* Linha onde o token atual começou     */

    while (codigoFonte[posicao] != '\0') {

        switch (estado) {

        /* --------------------------------------------------------
         * ESTADO 0 — Estado Inicial
         * Lê um caractere e decide para qual estado transicionar.
         * Ignora espaços em branco e atualiza contagem de linhas.
         * -------------------------------------------------------- */
        case 0:
            c = codigoFonte[posicao];

            /* Ignorar espaços em branco e tabulações */
            if (c == ' ' || c == '\t' || c == '\r') {
                posicao++;
                break;
            }

            /* Quebra de linha: incrementa contador de linhas */
            if (c == '\n') {
                linha++;
                posicao++;
                break;
            }

            /* Registra a linha onde o token começa */
            linhaInicio = linha;

            /* --- Dígito: início de número (estado 1) --- */
            if (isdigit(c)) {
                bufIdx = 0;
                buffer[bufIdx++] = c;
                posicao++;
                estado = 1;
            }
            /* --- Letra ou '_': início de identificador (estado 3) --- */
            else if (isalpha(c) || c == '_') {
                bufIdx = 0;
                buffer[bufIdx++] = c;
                posicao++;
                estado = 3;
            }
            /* --- '<': operador relacional (estado 4) --- */
            else if (c == '<') {
                bufIdx = 0;
                buffer[bufIdx++] = c;
                posicao++;
                estado = 4;
            }
            /* --- '>': operador relacional (estado 5) --- */
            else if (c == '>') {
                bufIdx = 0;
                buffer[bufIdx++] = c;
                posicao++;
                estado = 5;
            }
            /* --- '=': atribuição ou igualdade (estado 6) --- */
            else if (c == '=') {
                bufIdx = 0;
                buffer[bufIdx++] = c;
                posicao++;
                estado = 6;
            }
            /* --- '!': início de '!=' (estado 7) --- */
            else if (c == '!') {
                bufIdx = 0;
                buffer[bufIdx++] = c;
                posicao++;
                estado = 7;
            }
            /* --- '/': pode ser divisão ou comentário (estado 8) --- */
            else if (c == '/') {
                bufIdx = 0;
                buffer[bufIdx++] = c;
                posicao++;
                estado = 8;
            }
            /* --- '+', '-', '*': operadores aritméticos (estado 12) --- */
            else if (c == '+' || c == '-' || c == '*') {
                bufIdx = 0;
                buffer[bufIdx++] = c;
                buffer[bufIdx] = '\0';
                posicao++;
                estado = 12;
            }
            /* --- ';': ponto-e-vírgula (estado 13) --- */
            else if (c == ';') {
                posicao++;
                estado = 13;
            }
            /* --- '$': fim do código fonte (estado 14) --- */
            else if (c == '$') {
                posicao++;
                estado = 14;
            }
            /* --- Qualquer outro caractere: erro (estado 99) --- */
            else {
                bufIdx = 0;
                buffer[bufIdx++] = c;
                buffer[bufIdx] = '\0';
                posicao++;
                estado = 99;
            }
            break;

        /* --------------------------------------------------------
         * ESTADO 1 — Lendo Número Inteiro
         * Acumula dígitos. Se encontrar '.', transiciona para o
         * estado 2 (parte decimal). Caso contrário, emite o token
         * de número inteiro e retorna ao estado 0.
         * -------------------------------------------------------- */
        case 1:
            c = codigoFonte[posicao];

            if (isdigit(c)) {
                /* Continua acumulando dígitos */
                buffer[bufIdx++] = c;
                posicao++;
            }
            else if (c == '.') {
                /* Ponto encontrado: pode ser número decimal */
                buffer[bufIdx++] = c;
                posicao++;
                estado = 2;
            }
            else {
                /* Fim do número inteiro — emite token e volta ao estado 0 */
                /* Não avança posição: o caractere atual será reprocessado */
                buffer[bufIdx] = '\0';
                adicionarToken(TOKEN_NUMERO_INTEIRO, buffer, linhaInicio);
                estado = 0;
            }
            break;

        /* --------------------------------------------------------
         * ESTADO 2 — Lendo Parte Decimal
         * Acumula dígitos após o ponto. Se o caractere após o
         * ponto não for dígito, emite o número inteiro (sem o
         * ponto) e reprocessa os caracteres.
         * -------------------------------------------------------- */
        case 2:
            c = codigoFonte[posicao];

            if (isdigit(c)) {
                /* Continua acumulando dígitos da parte decimal */
                buffer[bufIdx++] = c;
                posicao++;
            }
            else {
                /* Verifica se havia pelo menos um dígito após o ponto */
                buffer[bufIdx] = '\0';

                /* Verifica se o último caractere do buffer é '.' */
                if (buffer[bufIdx - 1] == '.') {
                    /*
                     * Não havia dígito após o ponto. Emite apenas a
                     * parte inteira e reprocessa o '.' e o caractere
                     * atual. Remove o ponto do buffer.
                     */
                    buffer[bufIdx - 1] = '\0';
                    adicionarToken(TOKEN_NUMERO_INTEIRO, buffer, linhaInicio);
                    /* Retrocede a posição para reprocessar o '.' */
                    posicao--;
                }
                else {
                    /* Número decimal válido — emite token */
                    adicionarToken(TOKEN_NUMERO_DECIMAL, buffer, linhaInicio);
                }
                estado = 0;
            }
            break;

        /* --------------------------------------------------------
         * ESTADO 3 — Lendo Identificador / Palavra-chave
         * Acumula letras, dígitos e '_'. Quando o caractere não
         * faz mais parte do identificador, verifica na tabela de
         * símbolos se é uma palavra-chave ou um novo identificador.
         * -------------------------------------------------------- */
        case 3:
            c = codigoFonte[posicao];

            if (isalnum(c) || c == '_') {
                /* Continua acumulando caracteres do identificador */
                buffer[bufIdx++] = c;
                posicao++;
            }
            else {
                /* Fim do identificador — verifica na tabela */
                buffer[bufIdx] = '\0';

                int idx = buscarTabela(buffer);
                if (idx != -1 && tabelaSimbolos[idx].tipo == 0) {
                    /* Encontrado como palavra-chave */
                    adicionarToken(TOKEN_PALAVRA_CHAVE, buffer, linhaInicio);
                }
                else {
                    /* Identificador: insere na tabela se for novo */
                    inserirTabela(buffer, TOKEN_IDENTIFICADOR);
                    adicionarToken(TOKEN_IDENTIFICADOR, buffer, linhaInicio);
                }
                /* Não avança posição: o caractere atual será reprocessado */
                estado = 0;
            }
            break;

        /* --------------------------------------------------------
         * ESTADO 4 — Operador Relacional '<'
         * Verifica se o próximo caractere é '=' para formar '<='.
         * Caso contrário, emite apenas '<'.
         * -------------------------------------------------------- */
        case 4:
            c = codigoFonte[posicao];

            if (c == '=') {
                /* Forma o operador '<=' */
                buffer[bufIdx++] = c;
                buffer[bufIdx] = '\0';
                posicao++;
                adicionarToken(TOKEN_OP_RELACIONAL, buffer, linhaInicio);
            }
            else {
                /* Apenas '<' — não avança posição */
                buffer[bufIdx] = '\0';
                adicionarToken(TOKEN_OP_RELACIONAL, buffer, linhaInicio);
            }
            estado = 0;
            break;

        /* --------------------------------------------------------
         * ESTADO 5 — Operador Relacional '>'
         * Verifica se o próximo caractere é '=' para formar '>='.
         * Caso contrário, emite apenas '>'.
         * -------------------------------------------------------- */
        case 5:
            c = codigoFonte[posicao];

            if (c == '=') {
                /* Forma o operador '>=' */
                buffer[bufIdx++] = c;
                buffer[bufIdx] = '\0';
                posicao++;
                adicionarToken(TOKEN_OP_RELACIONAL, buffer, linhaInicio);
            }
            else {
                /* Apenas '>' — não avança posição */
                buffer[bufIdx] = '\0';
                adicionarToken(TOKEN_OP_RELACIONAL, buffer, linhaInicio);
            }
            estado = 0;
            break;

        /* --------------------------------------------------------
         * ESTADO 6 — Operador '='
         * Verifica se o próximo caractere é '=' para formar '=='.
         * Caso contrário, emite '=' como operador relacional
         * (atribuição tratada como operador relacional neste
         * analisador simplificado).
         * -------------------------------------------------------- */
        case 6:
            c = codigoFonte[posicao];

            if (c == '=') {
                /* Forma o operador '==' */
                buffer[bufIdx++] = c;
                buffer[bufIdx] = '\0';
                posicao++;
                adicionarToken(TOKEN_OP_RELACIONAL, buffer, linhaInicio);
            }
            else {
                /* '=' sozinho nao e operador relacional — erro lexico */
                buffer[bufIdx] = '\0';
                printf("Erro lexico na linha %d: caractere invalido '%s'\n",
                       linhaInicio, buffer);
                adicionarToken(TOKEN_ERRO, buffer, linhaInicio);
            }
            estado = 0;
            break;

        /* --------------------------------------------------------
         * ESTADO 7 — Operador '!'
         * Deve ser seguido por '=' para formar '!='. Se o próximo
         * caractere não for '=', emite como erro.
         * -------------------------------------------------------- */
        case 7:
            c = codigoFonte[posicao];

            if (c == '=') {
                /* Forma o operador '!=' */
                buffer[bufIdx++] = c;
                buffer[bufIdx] = '\0';
                posicao++;
                adicionarToken(TOKEN_OP_RELACIONAL, buffer, linhaInicio);
            }
            else {
                /* '!' isolado é inválido nesta linguagem */
                buffer[bufIdx] = '\0';
                printf("Erro lexico na linha %d: caractere invalido '%s'\n",
                       linhaInicio, buffer);
                adicionarToken(TOKEN_ERRO, buffer, linhaInicio);
            }
            estado = 0;
            break;

        /* --------------------------------------------------------
         * ESTADO 8 — Possível Início de Comentário
         * '/' já foi lido. Se o próximo for '/', vai para
         * comentário de linha (estado 9). Se for '*', vai para
         * comentário de bloco (estado 10). Caso contrário, emite
         * '/' como operador aritmético de divisão.
         * -------------------------------------------------------- */
        case 8:
            c = codigoFonte[posicao];

            if (c == '/') {
                /* Comentário de linha: // */
                posicao++;
                estado = 9;
            }
            else if (c == '*') {
                /* Comentario de bloco encontrado */
                posicao++;
                estado = 10;
            }
            else {
                /* Apenas '/' — operador aritmético de divisão */
                buffer[bufIdx] = '\0';
                adicionarToken(TOKEN_OP_ARITMETICO, buffer, linhaInicio);
                /* Não avança posição: reprocessa o caractere atual */
                estado = 0;
            }
            break;

        /* --------------------------------------------------------
         * ESTADO 9 — Dentro de Comentário de Linha (//)
         * Ignora todos os caracteres até encontrar '\n' ou '\0'.
         * Comentários não geram tokens.
         * -------------------------------------------------------- */
        case 9:
            c = codigoFonte[posicao];

            if (c == '\n') {
                /* Fim do comentário de linha */
                linha++;
                posicao++;
                estado = 0;
            }
            else {
                /* Continua ignorando caracteres do comentário */
                posicao++;
            }
            break;

        /* --------------------------------------------------------
         * ESTADO 10 — Dentro de Comentário de Bloco (/* ... * /)
         * Ignora caracteres até encontrar '*', que pode indicar
         * o fim do bloco (transiciona para estado 11).
         * -------------------------------------------------------- */
        case 10:
            c = codigoFonte[posicao];

            if (c == '*') {
                /* Possível fim do comentário de bloco */
                posicao++;
                estado = 11;
            }
            else {
                /* Dentro do comentário — conta linhas */
                if (c == '\n') {
                    linha++;
                }
                posicao++;
            }
            break;

        /* --------------------------------------------------------
         * ESTADO 11 — Possível Fim de Comentário de Bloco
         * '*' foi lido dentro do comentário. Se o próximo for '/',
         * o comentário termina. Se for outro '*', permanece neste
         * estado. Caso contrário, volta ao estado 10.
         * -------------------------------------------------------- */
        case 11:
            c = codigoFonte[posicao];

            if (c == '/') {
                /* Fim do comentario de bloco encontrado */
                posicao++;
                estado = 0;
            }
            else if (c == '*') {
                /* Outro '*' — permanece neste estado */
                posicao++;
            }
            else {
                /* Não era fim do comentário — volta ao estado 10 */
                if (c == '\n') {
                    linha++;
                }
                posicao++;
                estado = 10;
            }
            break;

        /* --------------------------------------------------------
         * ESTADO 12 — Operador Aritmético Reconhecido
         * O operador (+, -, *) já foi lido e armazenado. Emite
         * o token e retorna ao estado inicial.
         * -------------------------------------------------------- */
        case 12:
            adicionarToken(TOKEN_OP_ARITMETICO, buffer, linhaInicio);
            estado = 0;
            /* Não avança posição: o próximo caractere será lido no estado 0 */
            break;

        /* --------------------------------------------------------
         * ESTADO 13 — Ponto-e-Vírgula Reconhecido
         * Emite o token de ponto-e-vírgula e retorna ao estado 0.
         * -------------------------------------------------------- */
        case 13:
            adicionarToken(TOKEN_PONTO_VIRGULA, ";", linhaInicio);
            estado = 0;
            /* Não avança posição: já foi avançada no estado 0 */
            break;

        /* --------------------------------------------------------
         * ESTADO 14 — Fim do Código Fonte ($)
         * Emite o token de fim de código. A análise pode terminar
         * aqui, mas o laço continuará verificando se há mais
         * caracteres (que seriam ignorados).
         * -------------------------------------------------------- */
        case 14:
            adicionarToken(TOKEN_FIM_CODIGO, "$", linhaInicio);
            estado = 0;
            /* O laço continuará, mas normalmente não há mais nada */
            break;

        /* --------------------------------------------------------
         * ESTADO 99 — Erro: Caractere Inválido
         * Exibe mensagem de erro, emite token de erro, e retorna
         * ao estado 0 para recuperação (pula o caractere inválido).
         * -------------------------------------------------------- */
        case 99:
            printf("Erro lexico na linha %d: caractere invalido '%s'\n",
                   linhaInicio, buffer);
            adicionarToken(TOKEN_ERRO, buffer, linhaInicio);
            estado = 0;
            /* Não avança posição: já foi avançada no estado 0 */
            break;

        /* --------------------------------------------------------
         * Estado desconhecido — segurança contra erros lógicos
         * -------------------------------------------------------- */
        default:
            printf("Erro interno: estado %d desconhecido\n", estado);
            posicao++;
            estado = 0;
            break;
        }
    }

    /* Trata o caso em que o arquivo terminou em estado intermediário */
    if (estado == 1) {
        /* Estava lendo um número inteiro */
        buffer[bufIdx] = '\0';
        adicionarToken(TOKEN_NUMERO_INTEIRO, buffer, linhaInicio);
    }
    else if (estado == 2) {
        /* Estava lendo um número decimal */
        buffer[bufIdx] = '\0';
        if (buffer[bufIdx - 1] == '.') {
            buffer[bufIdx - 1] = '\0';
            adicionarToken(TOKEN_NUMERO_INTEIRO, buffer, linhaInicio);
        }
        else {
            adicionarToken(TOKEN_NUMERO_DECIMAL, buffer, linhaInicio);
        }
    }
    else if (estado == 3) {
        /* Estava lendo um identificador */
        buffer[bufIdx] = '\0';
        int idx = buscarTabela(buffer);
        if (idx != -1 && tabelaSimbolos[idx].tipo == 0) {
            adicionarToken(TOKEN_PALAVRA_CHAVE, buffer, linhaInicio);
        }
        else {
            inserirTabela(buffer, TOKEN_IDENTIFICADOR);
            adicionarToken(TOKEN_IDENTIFICADOR, buffer, linhaInicio);
        }
    }
    else if (estado == 10 || estado == 11) {
        /* Comentário de bloco não fechado */
        printf("Erro lexico: comentario de bloco nao fechado (iniciado na linha %d)\n",
               linhaInicio);
    }
}

/* ============================================================
 * main — Função principal
 *
 * Lê o arquivo de código fonte, inicializa a tabela de
 * símbolos, executa o analisador léxico, e exibe os tokens
 * reconhecidos e a tabela de símbolos.
 * ============================================================ */
int main(int argc, char *argv[])
{
    FILE *arquivo;
    int i;

    /* Verifica se o nome do arquivo foi fornecido */
    if (argc < 2) {
        printf("Uso: %s <arquivo_de_entrada>\n", argv[0]);
        printf("Exemplo: %s entrada2.txt\n", argv[0]);
        return 1;
    }

    /* Abre o arquivo de código fonte para leitura */
    arquivo = fopen(argv[1], "r");
    if (arquivo == NULL) {
        printf("Erro: nao foi possivel abrir o arquivo '%s'\n", argv[1]);
        return 1;
    }

    /* Lê todo o conteúdo do arquivo para o buffer */
    {
        int totalLido = 0;
        int ch;

        while ((ch = fgetc(arquivo)) != EOF && totalLido < 9999) {
            codigoFonte[totalLido++] = (char)ch;
        }
        codigoFonte[totalLido] = '\0';
    }

    fclose(arquivo);

    printf("========================================\n");
    printf("  ANALISADOR LEXICO - DIAGRAMA DE TRANSICAO\n");
    printf("  (Maquina de Estados com switch/case)\n");
    printf("========================================\n\n");

    printf("Arquivo de entrada: %s\n", argv[1]);
    printf("Tamanho do codigo fonte: %d caracteres\n\n",
           (int)strlen(codigoFonte));

    /* Inicializa a tabela de símbolos com as palavras-chave */
    inicializarTabela();

    /* Executa o analisador léxico */
    printf("--- Iniciando analise lexica ---\n\n");
    analisadorLexico();
    printf("\n--- Analise lexica concluida ---\n\n");

    /* Exibe todos os tokens reconhecidos */
    printf("========================================\n");
    printf("       TOKENS RECONHECIDOS\n");
    printf("========================================\n");
    printf("Total de tokens: %d\n\n", numTokens);

    for (i = 0; i < numTokens; i++) {
        printf("Linha %d: <%s, \"%s\">\n",
               tokens[i].linha,
               tipoTokenParaString(tokens[i].tipo),
               tokens[i].lexema);
    }

    /* Exibe a tabela de símbolos */
    imprimirTabela();

    return 0;
}
