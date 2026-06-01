/* ============================================================================
 * programa2.c — Analisador Léxico em C (usando funções)
 *
 * Disciplina: Compiladores
 * Descrição:  Lê um arquivo-fonte passado como argumento na linha de comando,
 *             reconhece tokens (palavras-chave, identificadores, números,
 *             operadores, etc.), remove comentários e reporta erros léxicos.
 *             Utiliza tabela de símbolos com vetor estático (sem ponteiros).
 *
 * Compilação: gcc -Wall -o programa2 programa2.c
 * Uso:        ./programa2 arquivo_fonte.txt
 * ============================================================================ */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ============================================================================
 * Definições de tipos e constantes
 * ============================================================================ */

/* Tamanho máximo do código-fonte lido do arquivo */
#define TAM_MAX_CODIGO 10000

/* Tamanho máximo do lexema de cada token */
#define TAM_MAX_LEXEMA 256

/* Tamanho máximo da tabela de símbolos */
#define TAM_MAX_TABELA 200

/* Tamanho máximo do nome na tabela de símbolos */
#define TAM_MAX_NOME 50

/* Enumeração dos tipos de token reconhecidos pelo analisador léxico */
typedef enum {
    TOKEN_PALAVRA_CHAVE,
    TOKEN_IDENTIFICADOR,
    TOKEN_NUMERO_INTEIRO,
    TOKEN_NUMERO_DECIMAL,
    TOKEN_OP_ARITMETICO,
    TOKEN_OP_RELACIONAL,
    TOKEN_PONTO_VIRGULA,
    TOKEN_FIM_CODIGO,
    TOKEN_ERRO
} TipoToken;

/* Estrutura que representa um token reconhecido */
typedef struct {
    TipoToken tipo;              /* Tipo do token (da enumeração acima) */
    char lexema[TAM_MAX_LEXEMA]; /* Lexema (texto) do token */
    int linha;                   /* Linha em que o token foi encontrado */
} Token;

/* Estrutura de cada entrada na tabela de símbolos */
typedef struct {
    char nome[TAM_MAX_NOME]; /* Nome do símbolo (identificador ou palavra-chave) */
    int tipo;                /* Tipo do token (valor da enumeração TipoToken) */
} EntradaTabela;

/* ============================================================================
 * Variáveis globais do analisador léxico
 * ============================================================================ */

/* Buffer que armazena todo o código-fonte lido do arquivo */
char codigoFonte[TAM_MAX_CODIGO];

/* Posição atual de leitura no buffer do código-fonte */
int posicao = 0;

/* Número da linha atual (começa em 1) */
int linha = 1;

/* Tabela de símbolos — vetor estático de entradas */
EntradaTabela tabelaSimbolos[TAM_MAX_TABELA];

/* Quantidade atual de entradas na tabela de símbolos */
int tamTabela = 0;

/* ============================================================================
 * Funções da tabela de símbolos
 * ============================================================================ */

/**
 * inicializarTabela — Preenche a tabela de símbolos com as palavras-chave
 * reservadas da linguagem. É chamada uma única vez no início da execução.
 */
void inicializarTabela(void) {
    /* Lista de palavras-chave que serão pré-inseridas na tabela */
    const char *palavrasChave[] = {
        "if", "else", "while", "for", "int",
        "float", "return", "void", "char", "double"
    };
    int quantidade = 10; /* Quantidade de palavras-chave */
    int i;

    for (i = 0; i < quantidade; i++) {
        /* Copia o nome da palavra-chave para a entrada da tabela */
        strncpy(tabelaSimbolos[tamTabela].nome, palavrasChave[i], TAM_MAX_NOME - 1);
        tabelaSimbolos[tamTabela].nome[TAM_MAX_NOME - 1] = '\0';

        /* Define o tipo como TOKEN_PALAVRA_CHAVE */
        tabelaSimbolos[tamTabela].tipo = TOKEN_PALAVRA_CHAVE;

        tamTabela++;
    }
}

/**
 * buscarTabela — Busca um nome na tabela de símbolos.
 * Retorna o índice da entrada se encontrar, ou -1 caso contrário.
 */
int buscarTabela(char *nome) {
    int i;

    for (i = 0; i < tamTabela; i++) {
        if (strcmp(tabelaSimbolos[i].nome, nome) == 0) {
            return i; /* Encontrou: retorna o índice */
        }
    }
    return -1; /* Não encontrou */
}

/**
 * inserirTabela — Insere uma nova entrada na tabela de símbolos.
 * Retorna o índice onde foi inserida, ou -1 se a tabela estiver cheia.
 */
int inserirTabela(char *nome, TipoToken tipo) {
    /* Verifica se a tabela ainda tem espaço */
    if (tamTabela >= TAM_MAX_TABELA) {
        printf("Erro: tabela de simbolos cheia! Nao foi possivel inserir '%s'.\n", nome);
        return -1;
    }

    /* Copia o nome para a nova entrada */
    strncpy(tabelaSimbolos[tamTabela].nome, nome, TAM_MAX_NOME - 1);
    tabelaSimbolos[tamTabela].nome[TAM_MAX_NOME - 1] = '\0';

    /* Define o tipo do token */
    tabelaSimbolos[tamTabela].tipo = tipo;

    tamTabela++;

    /* Retorna o índice da entrada recém-inserida */
    return tamTabela - 1;
}

/**
 * imprimirTabela — Imprime todas as entradas da tabela de símbolos.
 * Mostra o índice, o nome e o tipo de cada entrada.
 */
void imprimirTabela(void) {
    int i;

    printf("\n========================================\n");
    printf("       TABELA DE SIMBOLOS\n");
    printf("========================================\n");
    printf("%-6s %-20s %-20s\n", "Idx", "Nome", "Tipo");
    printf("----------------------------------------\n");

    for (i = 0; i < tamTabela; i++) {
        const char *nomeTipo;

        /* Determina a string descritiva do tipo */
        if (tabelaSimbolos[i].tipo == TOKEN_PALAVRA_CHAVE) {
            nomeTipo = "PALAVRA_CHAVE";
        } else if (tabelaSimbolos[i].tipo == TOKEN_IDENTIFICADOR) {
            nomeTipo = "IDENTIFICADOR";
        } else {
            nomeTipo = "DESCONHECIDO";
        }

        printf("%-6d %-20s %-20s\n", i, tabelaSimbolos[i].nome, nomeTipo);
    }

    printf("========================================\n");
    printf("Total de entradas: %d\n", tamTabela);
    printf("========================================\n");
}

/* ============================================================================
 * Funções auxiliares de classificação de caracteres
 * ============================================================================ */

/**
 * ehDigito — Verifica se o caractere é um dígito (0-9).
 */
int ehDigito(char c) {
    return (c >= '0' && c <= '9');
}

/**
 * ehLetra — Verifica se o caractere é uma letra (a-z, A-Z) ou sublinhado (_).
 */
int ehLetra(char c) {
    return ((c >= 'a' && c <= 'z') ||
            (c >= 'A' && c <= 'Z') ||
            (c == '_'));
}

/**
 * ehEspaco — Verifica se o caractere é um espaço em branco
 * (espaço, tabulação, nova linha ou retorno de carro).
 */
int ehEspaco(char c) {
    return (c == ' ' || c == '\t' || c == '\n' || c == '\r');
}

/**
 * ehOperadorAritmetico — Verifica se o caractere é um operador aritmético.
 */
int ehOperadorAritmetico(char c) {
    return (c == '+' || c == '-' || c == '*' || c == '/');
}

/* ============================================================================
 * Funções de manipulação de espaços e comentários
 * ============================================================================ */

/**
 * pularEspacos — Avança a posição no código-fonte enquanto houver espaços
 * em branco. Atualiza o contador de linhas ao encontrar '\n'.
 */
void pularEspacos(void) {
    while (codigoFonte[posicao] != '\0' && ehEspaco(codigoFonte[posicao])) {
        if (codigoFonte[posicao] == '\n') {
            linha++; /* Incrementa o número da linha ao encontrar quebra de linha */
        }
        posicao++;
    }
}

/**
 * removerComentarioLinha — Remove comentário de linha única (// até \n).
 * Avança a posição até encontrar o final da linha ou o fim do arquivo.
 */
void removerComentarioLinha(void) {
    /* Pula os caracteres '//' */
    posicao += 2;

    /* Avança até o fim da linha ou do código */
    while (codigoFonte[posicao] != '\0' && codigoFonte[posicao] != '\n') {
        posicao++;
    }

    /* Se encontrou '\n', incrementa a linha e avança */
    if (codigoFonte[posicao] == '\n') {
        linha++;
        posicao++;
    }
}

/**
 * removerComentarioBloco — Remove comentário de bloco (delimitado por barra-estrela
 * e estrela-barra). Rastreia linhas dentro do comentário. Reporta erro se o
 * comentário não for fechado antes do fim do arquivo.
 */
void removerComentarioBloco(void) {
    int linhaInicio = linha; /* Guarda a linha onde o comentário começou */

    /* Pula os caracteres de abertura do comentário de bloco */
    posicao += 2;

    /* Avança até encontrar o fechamento do comentário ou o fim do código */
    while (codigoFonte[posicao] != '\0') {
        /* Verifica se encontrou o fechamento do comentário */
        if (codigoFonte[posicao] == '*' && codigoFonte[posicao + 1] == '/') {
            posicao += 2; /* Pula os caracteres de fechamento */
            return;       /* Comentário fechado com sucesso */
        }

        /* Rastreia quebras de linha dentro do comentário de bloco */
        if (codigoFonte[posicao] == '\n') {
            linha++;
        }

        posicao++;
    }

    /* Se chegou aqui, o comentário de bloco não foi fechado */
    printf("Erro: comentario de bloco aberto na linha %d nao foi fechado.\n", linhaInicio);
}

/* ============================================================================
 * Funções de reconhecimento de tokens
 * ============================================================================ */

/**
 * reconhecerNumero — Reconhece um número inteiro ou decimal.
 * Números inteiros: um ou mais dígitos (ex: 42, 100).
 * Números decimais: dígitos, ponto, dígitos (ex: 3.14, 0.5).
 * Retorna um Token com o tipo e o lexema apropriados.
 */
Token reconhecerNumero(void) {
    Token token;
    int inicio = posicao;
    int tamanho;

    token.linha = linha;

    /* Consome os dígitos da parte inteira */
    while (codigoFonte[posicao] != '\0' && ehDigito(codigoFonte[posicao])) {
        posicao++;
    }

    /* Verifica se há um ponto decimal seguido de dígitos */
    if (codigoFonte[posicao] == '.' && ehDigito(codigoFonte[posicao + 1])) {
        posicao++; /* Consome o ponto */

        /* Consome os dígitos da parte decimal */
        while (codigoFonte[posicao] != '\0' && ehDigito(codigoFonte[posicao])) {
            posicao++;
        }

        token.tipo = TOKEN_NUMERO_DECIMAL;
    } else {
        token.tipo = TOKEN_NUMERO_INTEIRO;
    }

    /* Copia o lexema do número para o token */
    tamanho = posicao - inicio;
    if (tamanho >= TAM_MAX_LEXEMA) {
        tamanho = TAM_MAX_LEXEMA - 1;
    }
    strncpy(token.lexema, &codigoFonte[inicio], tamanho);
    token.lexema[tamanho] = '\0';

    return token;
}

/**
 * reconhecerIdentificador — Reconhece um identificador ou palavra-chave.
 * Identificadores começam com letra ou _ e são seguidos por letras, dígitos ou _.
 * Se o identificador corresponder a uma palavra-chave na tabela, o token é
 * classificado como TOKEN_PALAVRA_CHAVE; caso contrário, é TOKEN_IDENTIFICADOR
 * e é inserido na tabela de símbolos (se ainda não estiver lá).
 */
Token reconhecerIdentificador(void) {
    Token token;
    int inicio = posicao;
    int tamanho;
    int indice;

    token.linha = linha;

    /* Consome o primeiro caractere (letra ou _) */
    posicao++;

    /* Consome os caracteres seguintes (letras, dígitos ou _) */
    while (codigoFonte[posicao] != '\0' &&
           (ehLetra(codigoFonte[posicao]) || ehDigito(codigoFonte[posicao]))) {
        posicao++;
    }

    /* Copia o lexema do identificador para o token */
    tamanho = posicao - inicio;
    if (tamanho >= TAM_MAX_LEXEMA) {
        tamanho = TAM_MAX_LEXEMA - 1;
    }
    strncpy(token.lexema, &codigoFonte[inicio], tamanho);
    token.lexema[tamanho] = '\0';

    /* Verifica se o identificador já existe na tabela de símbolos */
    indice = buscarTabela(token.lexema);

    if (indice != -1) {
        /* Já existe na tabela: verifica se é palavra-chave ou identificador */
        token.tipo = (TipoToken)tabelaSimbolos[indice].tipo;
    } else {
        /* Não existe: é um novo identificador — insere na tabela */
        token.tipo = TOKEN_IDENTIFICADOR;
        inserirTabela(token.lexema, TOKEN_IDENTIFICADOR);
    }

    return token;
}

/**
 * reconhecerOperadorRelacional — Reconhece operadores relacionais.
 * Operadores simples: < e >
 * Operadores compostos: <=, >=, ==, !=
 * Retorna um Token com o lexema e tipo apropriados.
 */
Token reconhecerOperadorRelacional(void) {
    Token token;
    char atual = codigoFonte[posicao];
    char proximo = codigoFonte[posicao + 1];

    token.tipo = TOKEN_OP_RELACIONAL;
    token.linha = linha;

    if (atual == '<' && proximo == '=') {
        /* Operador <= (menor ou igual) */
        strcpy(token.lexema, "<=");
        posicao += 2;
    } else if (atual == '<') {
        /* Operador < (menor que) */
        strcpy(token.lexema, "<");
        posicao++;
    } else if (atual == '>' && proximo == '=') {
        /* Operador >= (maior ou igual) */
        strcpy(token.lexema, ">=");
        posicao += 2;
    } else if (atual == '>') {
        /* Operador > (maior que) */
        strcpy(token.lexema, ">");
        posicao++;
    } else if (atual == '=' && proximo == '=') {
        /* Operador == (igual a) */
        strcpy(token.lexema, "==");
        posicao += 2;
    } else if (atual == '!' && proximo == '=') {
        /* Operador != (diferente de) */
        strcpy(token.lexema, "!=");
        posicao += 2;
    } else {
        /* Não deveria chegar aqui, mas trata como erro por segurança */
        token.tipo = TOKEN_ERRO;
        token.lexema[0] = atual;
        token.lexema[1] = '\0';
        posicao++;
    }

    return token;
}

/* ============================================================================
 * Função principal do analisador léxico
 * ============================================================================ */

/**
 * proximoToken — Função principal do lexer. Lê o próximo token do código-fonte.
 * Pula espaços em branco e comentários antes de reconhecer o token.
 * Chama as funções de reconhecimento específicas conforme o caractere atual.
 * Retorna o token reconhecido (ou TOKEN_ERRO para caracteres inválidos).
 */
Token proximoToken(void) {
    Token token;
    char atual;

    /* Loop para pular espaços e comentários antes do próximo token */
    while (1) {
        /* Pula espaços em branco */
        pularEspacos();

        atual = codigoFonte[posicao];

        /* Verifica se é um comentário de linha (//) */
        if (atual == '/' && codigoFonte[posicao + 1] == '/') {
            removerComentarioLinha();
            continue; /* Volta ao início para pular mais espaços/comentários */
        }

        /* Verifica se é um comentário de bloco */
        if (atual == '/' && codigoFonte[posicao + 1] == '*') {
            removerComentarioBloco();
            continue; /* Volta ao início para pular mais espaços/comentários */
        }

        /* Não é espaço nem comentário, sai do loop */
        break;
    }

    /* Atualiza o caractere atual após pular espaços e comentários */
    atual = codigoFonte[posicao];

    /* Verifica fim do código-fonte (caractere '$') */
    if (atual == '$') {
        token.tipo = TOKEN_FIM_CODIGO;
        strcpy(token.lexema, "$");
        token.linha = linha;
        posicao++;
        return token;
    }

    /* Verifica fim do buffer (caractere nulo) */
    if (atual == '\0') {
        token.tipo = TOKEN_FIM_CODIGO;
        strcpy(token.lexema, "EOF");
        token.linha = linha;
        return token;
    }

    /* Reconhece números (inteiros e decimais) */
    if (ehDigito(atual)) {
        return reconhecerNumero();
    }

    /* Reconhece identificadores e palavras-chave */
    if (ehLetra(atual)) {
        return reconhecerIdentificador();
    }

    /* Reconhece operadores aritméticos (+, -, *, /) */
    /* Nota: '/' já foi tratado acima para comentários, mas se chegou aqui
       é um operador de divisão legítimo */
    if (ehOperadorAritmetico(atual)) {
        token.tipo = TOKEN_OP_ARITMETICO;
        token.lexema[0] = atual;
        token.lexema[1] = '\0';
        token.linha = linha;
        posicao++;
        return token;
    }

    /* Reconhece operadores relacionais (<, >, <=, >=, ==, !=) */
    if (atual == '<' || atual == '>' || atual == '=' || atual == '!') {
        /* Para '=' e '!' sozinhos, verificamos se formam '==' ou '!=' */
        if (atual == '=' && codigoFonte[posicao + 1] != '=') {
            /* '=' sozinho não é operador relacional — trata como erro */
            token.tipo = TOKEN_ERRO;
            token.lexema[0] = atual;
            token.lexema[1] = '\0';
            token.linha = linha;
            printf("Erro lexico na linha %d: caractere invalido '%c'\n", linha, atual);
            posicao++;
            return token;
        }
        if (atual == '!' && codigoFonte[posicao + 1] != '=') {
            /* '!' sozinho não é operador relacional — trata como erro */
            token.tipo = TOKEN_ERRO;
            token.lexema[0] = atual;
            token.lexema[1] = '\0';
            token.linha = linha;
            printf("Erro lexico na linha %d: caractere invalido '%c'\n", linha, atual);
            posicao++;
            return token;
        }
        return reconhecerOperadorRelacional();
    }

    /* Reconhece ponto-e-vírgula (delimitador de fim de linha) */
    if (atual == ';') {
        token.tipo = TOKEN_PONTO_VIRGULA;
        strcpy(token.lexema, ";");
        token.linha = linha;
        posicao++;
        return token;
    }

    /* Caractere não reconhecido — erro léxico */
    token.tipo = TOKEN_ERRO;
    token.lexema[0] = atual;
    token.lexema[1] = '\0';
    token.linha = linha;
    printf("Erro lexico na linha %d: caractere invalido '%c'\n", linha, atual);
    posicao++; /* Recuperação de erro: pula o caractere inválido e continua */
    return token;
}

/* ============================================================================
 * Funções de exibição
 * ============================================================================ */

/**
 * tipoTokenParaString — Converte um valor da enumeração TipoToken para
 * a sua representação em string (texto legível).
 */
const char *tipoTokenParaString(TipoToken t) {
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

/* ============================================================================
 * Função principal (main)
 * ============================================================================ */

/**
 * main — Ponto de entrada do programa.
 * 1. Recebe o nome do arquivo-fonte como argumento da linha de comando.
 * 2. Lê o conteúdo do arquivo para o buffer codigoFonte.
 * 3. Inicializa a tabela de símbolos com as palavras-chave.
 * 4. Executa o analisador léxico, imprimindo cada token encontrado.
 * 5. Ao final, imprime a tabela de símbolos completa.
 */
int main(int argc, char *argv[]) {
    FILE *arquivo;
    size_t bytesLidos;
    Token token;

    /* Verifica se o nome do arquivo foi fornecido como argumento */
    if (argc < 2) {
        printf("Uso: %s <arquivo_fonte>\n", argv[0]);
        printf("Erro: nenhum arquivo de entrada fornecido.\n");
        return 1;
    }

    /* Abre o arquivo-fonte para leitura */
    arquivo = fopen(argv[1], "r");
    if (arquivo == NULL) {
        printf("Erro: nao foi possivel abrir o arquivo '%s'.\n", argv[1]);
        return 1;
    }

    /* Lê o conteúdo do arquivo para o buffer */
    bytesLidos = fread(codigoFonte, 1, TAM_MAX_CODIGO - 1, arquivo);
    codigoFonte[bytesLidos] = '\0'; /* Garante terminação nula */
    fclose(arquivo);

    printf("Arquivo '%s' carregado com sucesso (%zu bytes).\n\n", argv[1], bytesLidos);

    /* Inicializa a tabela de símbolos com as palavras-chave */
    inicializarTabela();

    /* Inicializa as variáveis do analisador léxico */
    posicao = 0;
    linha = 1;

    /* ====================================================================
     * Loop principal do analisador léxico
     * Continua reconhecendo tokens até encontrar TOKEN_FIM_CODIGO
     * ==================================================================== */
    printf("========================================\n");
    printf("       TOKENS RECONHECIDOS\n");
    printf("========================================\n");

    do {
        token = proximoToken();

        /* Imprime o token no formato especificado */
        printf("Linha %d: <%s, \"%s\">\n",
               token.linha,
               tipoTokenParaString(token.tipo),
               token.lexema);

    } while (token.tipo != TOKEN_FIM_CODIGO);

    /* Imprime a tabela de símbolos ao final da análise */
    imprimirTabela();

    printf("\nAnalise lexica concluida com sucesso.\n");

    return 0;
}
