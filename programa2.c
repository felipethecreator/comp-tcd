/* ============================================================================
 * programa2.c — Analisador Léxico Unificado
 *
 * Disciplina: Compiladores — Trabalho de Conclusão (TCD)
 *
 * Descrição:  Analisador léxico completo que reconhece tokens de uma
 *             linguagem simplificada. Utiliza:
 *               - Tabela de símbolos com vetor estático (sem ponteiros)
 *               - Diagrama de transição implementado com switch/case
 *               - Funções auxiliares organizadas para cada operação
 *
 * Estados do Diagrama de Transição:
 *   0  — Inicial: lê caractere e decide próximo estado
 *   1  — Lendo número inteiro (acumulando dígitos)
 *   2  — Lendo parte decimal (após '.')
 *   3  — Lendo identificador ou palavra-chave
 *   4  — Operador relacional '<' (pode ser < ou <=)
 *   5  — Operador relacional '>' (pode ser > ou >=)
 *   6  — Operador '=' (pode ser == ou erro)
 *   7  — Operador '!' (deve ser !=, senão é erro)
 *   8  — Possível início de comentário ('/' lido)
 *   9  — Dentro de comentário de linha (//)
 *  10  — Dentro de comentário de bloco (/* ... * /)
 *  11  — Possível fim de comentário de bloco ('*' lido dentro do bloco)
 *  12  — Operador aritmético reconhecido (+, -, *)
 *  13  — Ponto-e-vírgula reconhecido
 *  14  — Fim do código fonte ($)
 *  99  — Erro: caractere inválido
 *
 * Compilar: gcc -Wall -o programa2 programa2.c
 * Executar: ./programa2 entrada2.txt
 * ============================================================================ */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ============================================================================
 * Constantes
 * ============================================================================ */

#define TAM_MAX_CODIGO  10000   /* Tamanho máximo do código-fonte            */
#define TAM_MAX_LEXEMA  256     /* Tamanho máximo de um lexema               */
#define TAM_MAX_TABELA  200     /* Tamanho máximo da tabela de símbolos      */
#define TAM_MAX_NOME    50      /* Tamanho máximo do nome na tabela          */
#define TAM_MAX_TOKENS  1000    /* Quantidade máxima de tokens reconhecidos  */

/* ============================================================================
 * Tipos de Token
 * ============================================================================ */

typedef enum {
    TOKEN_PALAVRA_CHAVE,    /* Palavras reservadas: if, else, while, etc.  */
    TOKEN_IDENTIFICADOR,    /* Nomes definidos pelo programador            */
    TOKEN_NUMERO_INTEIRO,   /* Literais inteiros: 10, 42, 999             */
    TOKEN_NUMERO_DECIMAL,   /* Literais decimais: 3.14, 0.5               */
    TOKEN_OP_ARITMETICO,    /* Operadores: +, -, *, /                     */
    TOKEN_OP_RELACIONAL,    /* Operadores: <, <=, >, >=, ==, !=           */
    TOKEN_PONTO_VIRGULA,    /* Delimitador de fim de linha: ;              */
    TOKEN_FIM_CODIGO,       /* Marcador de fim do código fonte: $          */
    TOKEN_ERRO              /* Caractere inválido ou erro léxico           */
} TipoToken;

/* ============================================================================
 * Estrutura de um Token reconhecido
 * ============================================================================ */

typedef struct {
    TipoToken tipo;             /* Tipo do token (enum acima)               */
    char lexema[TAM_MAX_LEXEMA]; /* Texto original extraído do código       */
    int linha;                  /* Número da linha onde foi encontrado      */
} Token;

/* ============================================================================
 * Entrada da Tabela de Símbolos (vetor estático, sem ponteiros)
 * ============================================================================ */

typedef struct {
    char nome[TAM_MAX_NOME];    /* Nome do símbolo                         */
    TipoToken tipo;             /* Tipo: PALAVRA_CHAVE ou IDENTIFICADOR    */
} EntradaTabela;

/* ============================================================================
 * Variáveis globais
 * ============================================================================ */

/* Buffer com todo o código-fonte lido do arquivo */
char codigoFonte[TAM_MAX_CODIGO];

/* Posição atual de leitura no buffer */
int posicao = 0;

/* Número da linha atual (começa em 1) */
int linha = 1;

/* Vetor de tokens reconhecidos */
Token tokens[TAM_MAX_TOKENS];
int numTokens = 0;

/* Tabela de símbolos — vetor estático */
EntradaTabela tabelaSimbolos[TAM_MAX_TABELA];
int tamTabela = 0;

/* Contadores de erros */
int totalErros = 0;

/* ============================================================================
 * Funções da Tabela de Símbolos
 * ============================================================================ */

/**
 * inicializarTabela — Preenche a tabela de símbolos com as palavras-chave
 * reservadas da linguagem. Chamada uma única vez no início do programa.
 */
void inicializarTabela(void)
{
    /* Lista de palavras reservadas */
    const char *palavrasChave[] = {
        "if", "else", "while", "for", "int",
        "float", "return", "void", "char", "double"
    };
    int quantidade = 10;
    int i;

    for (i = 0; i < quantidade; i++) {
        strncpy(tabelaSimbolos[tamTabela].nome, palavrasChave[i], TAM_MAX_NOME - 1);
        tabelaSimbolos[tamTabela].nome[TAM_MAX_NOME - 1] = '\0';
        tabelaSimbolos[tamTabela].tipo = TOKEN_PALAVRA_CHAVE;
        tamTabela++;
    }
}

/**
 * buscarTabela — Busca um nome na tabela de símbolos.
 * Retorna o índice se encontrar, ou -1 caso contrário.
 */
int buscarTabela(const char *nome)
{
    int i;
    for (i = 0; i < tamTabela; i++) {
        if (strcmp(tabelaSimbolos[i].nome, nome) == 0) {
            return i;
        }
    }
    return -1;
}

/**
 * inserirTabela — Insere um novo identificador na tabela de símbolos.
 * Verifica se já existe antes de inserir. Verifica se a tabela está cheia.
 */
void inserirTabela(const char *nome, TipoToken tipo)
{
    /* Só insere se não existir ainda */
    if (buscarTabela(nome) != -1) {
        return; /* Já existe na tabela */
    }

    if (tamTabela >= TAM_MAX_TABELA) {
        printf("Erro: tabela de simbolos cheia! Nao foi possivel inserir '%s'.\n", nome);
        return;
    }

    strncpy(tabelaSimbolos[tamTabela].nome, nome, TAM_MAX_NOME - 1);
    tabelaSimbolos[tamTabela].nome[TAM_MAX_NOME - 1] = '\0';
    tabelaSimbolos[tamTabela].tipo = tipo;
    tamTabela++;
}

/**
 * imprimirTabela — Imprime todas as entradas da tabela de símbolos.
 */
void imprimirTabela(void)
{
    int i;

    printf("\n========================================================\n");
    printf("                TABELA DE SIMBOLOS\n");
    printf("========================================================\n");
    printf("%-6s %-20s %-20s\n", "Idx", "Nome", "Tipo");
    printf("--------------------------------------------------------\n");

    for (i = 0; i < tamTabela; i++) {
        const char *nomeTipo;

        if (tabelaSimbolos[i].tipo == TOKEN_PALAVRA_CHAVE) {
            nomeTipo = "PALAVRA_CHAVE";
        } else if (tabelaSimbolos[i].tipo == TOKEN_IDENTIFICADOR) {
            nomeTipo = "IDENTIFICADOR";
        } else {
            nomeTipo = "DESCONHECIDO";
        }

        printf("%-6d %-20s %-20s\n", i, tabelaSimbolos[i].nome, nomeTipo);
    }

    printf("========================================================\n");
    printf("Total de entradas: %d\n", tamTabela);
    printf("========================================================\n");
}

/* ============================================================================
 * Funções auxiliares de classificação de caracteres
 * ============================================================================ */

/**
 * ehDigito — Verifica se o caractere é um dígito (0-9).
 */
int ehDigito(char c)
{
    return (c >= '0' && c <= '9');
}

/**
 * ehLetra — Verifica se o caractere é uma letra (a-z, A-Z) ou sublinhado (_).
 */
int ehLetra(char c)
{
    return ((c >= 'a' && c <= 'z') ||
            (c >= 'A' && c <= 'Z') ||
            (c == '_'));
}

/**
 * ehEspaco — Verifica se o caractere é espaço em branco.
 */
int ehEspaco(char c)
{
    return (c == ' ' || c == '\t' || c == '\r');
}

/* ============================================================================
 * Funções auxiliares de gerenciamento de tokens
 * ============================================================================ */

/**
 * tipoTokenParaString — Converte o enum TipoToken para uma string legível.
 */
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

/**
 * adicionarToken — Adiciona um token ao vetor de tokens reconhecidos.
 */
void adicionarToken(TipoToken tipo, const char *lexema, int linhaToken)
{
    if (numTokens >= TAM_MAX_TOKENS) {
        printf("Erro: numero maximo de tokens atingido!\n");
        return;
    }

    tokens[numTokens].tipo = tipo;
    strncpy(tokens[numTokens].lexema, lexema, TAM_MAX_LEXEMA - 1);
    tokens[numTokens].lexema[TAM_MAX_LEXEMA - 1] = '\0';
    tokens[numTokens].linha = linhaToken;
    numTokens++;
}

/**
 * registrarErro — Registra um erro léxico, imprime mensagem e incrementa
 * o contador de erros. O caractere inválido é ignorado (recuperação de erro).
 */
void registrarErro(const char *lexema, int linhaErro)
{
    printf("Erro lexico na linha %d: caractere invalido '%s'\n", linhaErro, lexema);
    adicionarToken(TOKEN_ERRO, lexema, linhaErro);
    totalErros++;
}

/* ============================================================================
 * analisadorLexico — Função principal do analisador léxico
 *
 * Implementa o diagrama de transição como uma máquina de estados usando
 * switch/case. O laço principal percorre o buffer do código-fonte, e o
 * estado atual determina como cada caractere é processado.
 *
 * A cada iteração:
 *   1. Verifica o estado atual (switch)
 *   2. Lê o caractere na posição atual
 *   3. Decide a transição (próximo estado)
 *   4. Quando um token é completamente reconhecido, emite-o e volta ao
 *      estado 0 (inicial)
 * ============================================================================ */
void analisadorLexico(void)
{
    int estado = 0;         /* Estado atual da máquina de estados       */
    char c;                 /* Caractere atual sendo analisado          */
    char buffer[TAM_MAX_LEXEMA]; /* Buffer para acumular o lexema      */
    int bufIdx = 0;         /* Índice atual no buffer do lexema         */
    int linhaInicio = 1;    /* Linha onde o token atual começou         */
    int idx;                /* Variável auxiliar para busca na tabela   */

    while (codigoFonte[posicao] != '\0') {

        switch (estado) {

        /* ============================================================
         * ESTADO 0 — Estado Inicial
         * Lê um caractere e decide para qual estado transicionar.
         * Ignora espaços em branco e atualiza contagem de linhas.
         * ============================================================ */
        case 0:
            c = codigoFonte[posicao];

            /* Ignorar espaços em branco e tabulações */
            if (ehEspaco(c)) {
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

            /* --- Dígito: início de número → estado 1 --- */
            if (ehDigito(c)) {
                bufIdx = 0;
                buffer[bufIdx++] = c;
                posicao++;
                estado = 1;
            }
            /* --- Letra ou '_': início de identificador → estado 3 --- */
            else if (ehLetra(c)) {
                bufIdx = 0;
                buffer[bufIdx++] = c;
                posicao++;
                estado = 3;
            }
            /* --- '<': operador relacional → estado 4 --- */
            else if (c == '<') {
                bufIdx = 0;
                buffer[bufIdx++] = c;
                posicao++;
                estado = 4;
            }
            /* --- '>': operador relacional → estado 5 --- */
            else if (c == '>') {
                bufIdx = 0;
                buffer[bufIdx++] = c;
                posicao++;
                estado = 5;
            }
            /* --- '=': pode ser '==' → estado 6 --- */
            else if (c == '=') {
                bufIdx = 0;
                buffer[bufIdx++] = c;
                posicao++;
                estado = 6;
            }
            /* --- '!': início de '!=' → estado 7 --- */
            else if (c == '!') {
                bufIdx = 0;
                buffer[bufIdx++] = c;
                posicao++;
                estado = 7;
            }
            /* --- '/': pode ser divisão ou comentário → estado 8 --- */
            else if (c == '/') {
                bufIdx = 0;
                buffer[bufIdx++] = c;
                posicao++;
                estado = 8;
            }
            /* --- '+', '-', '*': operadores aritméticos → estado 12 --- */
            else if (c == '+' || c == '-' || c == '*') {
                bufIdx = 0;
                buffer[bufIdx++] = c;
                buffer[bufIdx] = '\0';
                posicao++;
                estado = 12;
            }
            /* --- ';': ponto-e-vírgula → estado 13 --- */
            else if (c == ';') {
                posicao++;
                estado = 13;
            }
            /* --- '$': fim do código fonte → estado 14 --- */
            else if (c == '$') {
                posicao++;
                estado = 14;
            }
            /* --- Qualquer outro caractere: erro → estado 99 --- */
            else {
                bufIdx = 0;
                buffer[bufIdx++] = c;
                buffer[bufIdx] = '\0';
                posicao++;
                estado = 99;
            }
            break;

        /* ============================================================
         * ESTADO 1 — Lendo Número Inteiro
         * Acumula dígitos. Se encontrar '.', transiciona para o
         * estado 2 (parte decimal). Caso contrário, emite o token
         * de número inteiro e retorna ao estado 0.
         * ============================================================ */
        case 1:
            c = codigoFonte[posicao];

            if (ehDigito(c)) {
                /* Continua acumulando dígitos */
                buffer[bufIdx++] = c;
                posicao++;
            }
            else if (c == '.') {
                /* Ponto encontrado: pode ser número decimal → estado 2 */
                buffer[bufIdx++] = c;
                posicao++;
                estado = 2;
            }
            else {
                /* Fim do número inteiro — emite token */
                /* Não avança posição: caractere atual será reprocessado */
                buffer[bufIdx] = '\0';
                adicionarToken(TOKEN_NUMERO_INTEIRO, buffer, linhaInicio);
                estado = 0;
            }
            break;

        /* ============================================================
         * ESTADO 2 — Lendo Parte Decimal
         * Acumula dígitos após o ponto. Se não houver dígito após
         * o ponto, emite apenas a parte inteira.
         * ============================================================ */
        case 2:
            c = codigoFonte[posicao];

            if (ehDigito(c)) {
                /* Continua acumulando dígitos da parte decimal */
                buffer[bufIdx++] = c;
                posicao++;
            }
            else {
                buffer[bufIdx] = '\0';

                /* Verifica se o último caractere é '.' (sem dígito após) */
                if (buffer[bufIdx - 1] == '.') {
                    /* Não havia dígito após o ponto: emite só a parte inteira */
                    buffer[bufIdx - 1] = '\0';
                    adicionarToken(TOKEN_NUMERO_INTEIRO, buffer, linhaInicio);
                    /* Retrocede para reprocessar o '.' */
                    posicao--;
                }
                else {
                    /* Número decimal válido — emite token */
                    adicionarToken(TOKEN_NUMERO_DECIMAL, buffer, linhaInicio);
                }
                estado = 0;
            }
            break;

        /* ============================================================
         * ESTADO 3 — Lendo Identificador / Palavra-chave
         * Acumula letras, dígitos e '_'. Ao finalizar, verifica na
         * tabela de símbolos se é palavra-chave ou identificador.
         * ============================================================ */
        case 3:
            c = codigoFonte[posicao];

            if (ehLetra(c) || ehDigito(c)) {
                /* Continua acumulando caracteres do identificador */
                buffer[bufIdx++] = c;
                posicao++;
            }
            else {
                /* Fim do identificador — verifica na tabela */
                buffer[bufIdx] = '\0';

                idx = buscarTabela(buffer);
                if (idx != -1 && tabelaSimbolos[idx].tipo == TOKEN_PALAVRA_CHAVE) {
                    /* É uma palavra-chave */
                    adicionarToken(TOKEN_PALAVRA_CHAVE, buffer, linhaInicio);
                }
                else {
                    /* É um identificador: insere na tabela se for novo */
                    inserirTabela(buffer, TOKEN_IDENTIFICADOR);
                    adicionarToken(TOKEN_IDENTIFICADOR, buffer, linhaInicio);
                }
                /* Não avança posição: caractere atual será reprocessado */
                estado = 0;
            }
            break;

        /* ============================================================
         * ESTADO 4 — Operador Relacional '<'
         * Verifica se o próximo caractere é '=' para formar '<='.
         * Caso contrário, emite apenas '<'.
         * ============================================================ */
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

        /* ============================================================
         * ESTADO 5 — Operador Relacional '>'
         * Verifica se o próximo caractere é '=' para formar '>='.
         * Caso contrário, emite apenas '>'.
         * ============================================================ */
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

        /* ============================================================
         * ESTADO 6 — Operador '='
         * Verifica se o próximo caractere é '=' para formar '=='.
         * '=' sozinho é tratado como erro (não é operador relacional).
         * ============================================================ */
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
                /* '=' sozinho não é operador relacional — erro léxico */
                buffer[bufIdx] = '\0';
                registrarErro(buffer, linhaInicio);
            }
            estado = 0;
            break;

        /* ============================================================
         * ESTADO 7 — Operador '!'
         * Deve ser seguido por '=' para formar '!='. Se não, é erro.
         * ============================================================ */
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
                /* '!' isolado é inválido — erro léxico */
                buffer[bufIdx] = '\0';
                registrarErro(buffer, linhaInicio);
            }
            estado = 0;
            break;

        /* ============================================================
         * ESTADO 8 — Possível Início de Comentário
         * '/' já foi lido. Se próximo for '/', vai para comentário
         * de linha (estado 9). Se for '*', vai para comentário de
         * bloco (estado 10). Senão, emite '/' como operador de divisão.
         * ============================================================ */
        case 8:
            c = codigoFonte[posicao];

            if (c == '/') {
                /* Comentário de linha: // → estado 9 */
                posicao++;
                estado = 9;
            }
            else if (c == '*') {
                /* Comentário de bloco: / * → estado 10 */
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

        /* ============================================================
         * ESTADO 9 — Dentro de Comentário de Linha (//)
         * Ignora todos os caracteres até encontrar '\n' ou '\0'.
         * Comentários não geram tokens.
         * ============================================================ */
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

        /* ============================================================
         * ESTADO 10 — Dentro de Comentário de Bloco
         * Ignora caracteres até encontrar '*', que pode indicar
         * o fim do bloco (transiciona para estado 11).
         * ============================================================ */
        case 10:
            c = codigoFonte[posicao];

            if (c == '*') {
                /* Possível fim do comentário de bloco → estado 11 */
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

        /* ============================================================
         * ESTADO 11 — Possível Fim de Comentário de Bloco
         * '*' foi lido dentro do comentário. Se próximo for '/',
         * o comentário termina. Se for outro '*', permanece aqui.
         * Senão, volta ao estado 10.
         * ============================================================ */
        case 11:
            c = codigoFonte[posicao];

            if (c == '/') {
                /* Fim do comentário de bloco */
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

        /* ============================================================
         * ESTADO 12 — Operador Aritmético Reconhecido (+, -, *)
         * O operador já foi lido e armazenado no buffer.
         * Emite o token e retorna ao estado inicial.
         * ============================================================ */
        case 12:
            adicionarToken(TOKEN_OP_ARITMETICO, buffer, linhaInicio);
            estado = 0;
            /* Não avança posição: já foi avançada no estado 0 */
            break;

        /* ============================================================
         * ESTADO 13 — Ponto-e-Vírgula Reconhecido
         * Emite o token de ponto-e-vírgula e retorna ao estado 0.
         * ============================================================ */
        case 13:
            adicionarToken(TOKEN_PONTO_VIRGULA, ";", linhaInicio);
            estado = 0;
            break;

        /* ============================================================
         * ESTADO 14 — Fim do Código Fonte ($)
         * Emite o token de fim de código. O laço pode continuar
         * mas normalmente não haverá mais caracteres relevantes.
         * ============================================================ */
        case 14:
            adicionarToken(TOKEN_FIM_CODIGO, "$", linhaInicio);
            estado = 0;
            break;

        /* ============================================================
         * ESTADO 99 — Erro: Caractere Inválido
         * Registra o erro, emite token de erro, e retorna ao estado 0
         * para recuperação (pula o caractere inválido e continua).
         * ============================================================ */
        case 99:
            registrarErro(buffer, linhaInicio);
            estado = 0;
            /* Não avança posição: já foi avançada no estado 0 */
            break;

        /* ============================================================
         * Estado desconhecido — segurança contra erros lógicos
         * ============================================================ */
        default:
            printf("Erro interno: estado %d desconhecido.\n", estado);
            posicao++;
            estado = 0;
            break;
        }
    }

    /* ================================================================
     * Tratamento de estados intermediários no fim do arquivo
     * Se o arquivo terminou enquanto o analisador estava no meio
     * de um reconhecimento, finaliza o token pendente.
     * ================================================================ */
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
        idx = buscarTabela(buffer);
        if (idx != -1 && tabelaSimbolos[idx].tipo == TOKEN_PALAVRA_CHAVE) {
            adicionarToken(TOKEN_PALAVRA_CHAVE, buffer, linhaInicio);
        }
        else {
            inserirTabela(buffer, TOKEN_IDENTIFICADOR);
            adicionarToken(TOKEN_IDENTIFICADOR, buffer, linhaInicio);
        }
    }
    else if (estado == 10 || estado == 11) {
        /* Comentário de bloco não fechado */
        printf("Erro lexico: comentario de bloco nao fechado (iniciado na linha %d).\n",
               linhaInicio);
        totalErros++;
    }
}

/* ============================================================================
 * Função principal — main()
 *
 * 1. Recebe o nome do arquivo-fonte como argumento
 * 2. Lê o conteúdo para o buffer codigoFonte
 * 3. Inicializa a tabela de símbolos com palavras-chave
 * 4. Executa o analisador léxico (diagrama de transição)
 * 5. Imprime todos os tokens reconhecidos
 * 6. Imprime a tabela de símbolos
 * ============================================================================ */
int main(int argc, char *argv[])
{
    FILE *arquivo;
    int totalLido = 0;
    int ch;
    int i;

    /* Verifica se o nome do arquivo foi fornecido */
    if (argc < 2) {
        printf("Uso: %s <arquivo_de_entrada>\n", argv[0]);
        printf("Exemplo: %s entrada2.txt\n", argv[0]);
        return 1;
    }

    /* Abre o arquivo de código-fonte para leitura */
    arquivo = fopen(argv[1], "r");
    if (arquivo == NULL) {
        printf("Erro: nao foi possivel abrir o arquivo '%s'.\n", argv[1]);
        return 1;
    }

    /* Lê todo o conteúdo do arquivo para o buffer */
    while ((ch = fgetc(arquivo)) != EOF && totalLido < TAM_MAX_CODIGO - 1) {
        codigoFonte[totalLido++] = (char)ch;
    }
    codigoFonte[totalLido] = '\0';
    fclose(arquivo);

    /* Cabeçalho do programa */
    printf("============================================================\n");
    printf("  ANALISADOR LEXICO — Diagrama de Transicao (switch/case)\n");
    printf("  Tabela de Simbolos: vetor estatico (sem ponteiros)\n");
    printf("============================================================\n\n");

    printf("Arquivo de entrada: %s\n", argv[1]);
    printf("Tamanho do codigo fonte: %d caracteres\n\n", totalLido);

    /* Inicializa a tabela de símbolos com as palavras-chave */
    inicializarTabela();

    /* Executa o analisador léxico */
    printf("--- Iniciando analise lexica ---\n\n");
    analisadorLexico();
    printf("\n--- Analise lexica concluida ---\n\n");

    /* Exibe todos os tokens reconhecidos */
    printf("============================================================\n");
    printf("                 TOKENS RECONHECIDOS\n");
    printf("============================================================\n");
    printf("Total de tokens: %d\n\n", numTokens);

    for (i = 0; i < numTokens; i++) {
        printf("Linha %d: <%s, \"%s\">\n",
               tokens[i].linha,
               tipoTokenParaString(tokens[i].tipo),
               tokens[i].lexema);
    }

    /* Exibe a tabela de símbolos */
    imprimirTabela();

    /* Resumo final */
    printf("\n============================================================\n");
    if (totalErros > 0) {
        printf("  Analise concluida com %d erro(s) lexico(s).\n", totalErros);
    } else {
        printf("  Analise concluida sem erros.\n");
    }
    printf("============================================================\n");

    return 0;
}
