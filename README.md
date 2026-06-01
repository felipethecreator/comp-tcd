# TCD - Trabalho de Conclusão da Disciplina de Compiladores

## Descrição

Este projeto implementa três programas em linguagem C para a disciplina de Compiladores:

1. **Programa 01** — Conversor de expressões infixas para pós-fixas (Notação Polonesa Reversa)
2. **Programa 02** — Analisador léxico implementado com funções
3. **Programa 03** — Analisador léxico implementado com diagrama de transição (switch/case)

## Pré-requisitos

- Compilador GCC (MinGW no Windows)

## Compilação

```bash
gcc -Wall -o programa1 programa1.c
gcc -Wall -o programa2 programa2.c
gcc -Wall -o programa3 programa3.c
```

## Execução

```bash
./programa1 entrada1.txt
./programa2 entrada2.txt
./programa3 entrada2.txt
```

---

## Programa 01 — Conversor Infixa → Pós-fixa

### Funcionalidades
- Converte expressões aritméticas infixas para notação pós-fixa
- Suporta números inteiros de um ou mais dígitos
- Suporta operadores aritméticos: `+`, `-`, `*`, `/`
- Suporta parênteses: `(` e `)`
- Ignora espaços em branco
- Usa `;` como delimitador de expressão e `$` como fim da entrada

### Algoritmo
Utiliza o algoritmo **Shunting-yard** (Dijkstra) implementado através de um **diagrama de transição com switch/case**.

### Tabela de Símbolos
Vetor estático (sem ponteiros) contendo operadores e suas precedências:
| Símbolo | Precedência | Tipo |
|---------|-------------|------|
| `+` | 1 | Operador |
| `-` | 1 | Operador |
| `*` | 2 | Operador |
| `/` | 2 | Operador |
| `(` | 0 | Parêntese Esquerdo |
| `)` | 0 | Parêntese Direito |

### Estados do Diagrama de Transição
| Estado | Descrição |
|--------|-----------|
| 0 | Inicial — classifica o caractere |
| 1 | Lendo número (acumulando dígitos) |
| 2 | Operador encontrado — verifica precedência |
| 3 | Parêntese esquerdo — empilha |
| 4 | Parêntese direito — desempilha até `(` |
| 5 | Espaço — ignora |
| 6 | Ponto-e-vírgula — fim da expressão |
| 7 | Fim da entrada ($) |
| 99 | Erro — caractere inválido |

### DHE (Diagrama Hierárquico de Estrutura)
```
main()
├── inicializarTabela()
├── converterInfixaPosFixa(expressao, saida)
│   ├── inicializarPilha(&pilha)
│   ├── consultarPrecedencia(operador)  → int
│   ├── empilhar(&pilha, c)            → int
│   ├── desempilhar(&pilha)            → char
│   ├── topoPilha(&pilha)              → char
│   ├── pilhaVazia(&pilha)             → int
│   └── adicionarSaida(saida, token, &primeiro)
└── consultarTipo(caractere)            → int
```

### Exemplo de Saída
```
Expressao 1 (infixa):   3 + 4 * 2;
Expressao 1 (pos-fixa): 3 4 2 * +

Expressao 2 (infixa):   (1 + 2) * 3;
Expressao 2 (pos-fixa): 1 2 + 3 *
```

---

## Programa 02 — Analisador Léxico (Funções)

### Funcionalidades
- Reconhece **palavras-chave**: if, else, while, for, int, float, return, void, char, double
- Reconhece **identificadores** e armazena na tabela de símbolos
- Reconhece **números inteiros** (ex: 42, 100) e **decimais** (ex: 3.14)
- Reconhece **operadores aritméticos**: `+`, `-`, `*`, `/`
- Reconhece **operadores relacionais**: `<`, `>`, `<=`, `>=`, `==`, `!=`
- Remove **comentários de linha** (`//`)
- Remove **comentários de bloco** (`/* */`)
- **Tratamento de erros**: reporta caracteres inválidos com número da linha
- **Recuperação de erros**: ignora caractere inválido e continua análise

### Tabela de Símbolos
Vetor estático `EntradaTabela tabelaSimbolos[200]` pré-inicializado com 10 palavras-chave. Identificadores novos são inseridos automaticamente durante a análise.

### DHE (Diagrama Hierárquico de Estrutura)
```
main()
├── inicializarTabela()
├── proximoToken()  → Token
│   ├── pularEspacos()
│   ├── removerComentarioLinha()
│   ├── removerComentarioBloco()
│   ├── reconhecerNumero()          → Token
│   │   └── ehDigito(c)             → int
│   ├── reconhecerIdentificador()   → Token
│   │   ├── ehLetra(c)              → int
│   │   ├── ehDigito(c)             → int
│   │   ├── buscarTabela(nome)      → int
│   │   └── inserirTabela(nome, tipo) → int
│   ├── reconhecerOperadorRelacional() → Token
│   ├── ehOperadorAritmetico(c)     → int
│   └── ehEspaco(c)                 → int
├── tipoTokenParaString(tipo)       → const char*
├── buscarTabela(nome)              → int
├── inserirTabela(nome, tipo)       → int
└── imprimirTabela()
```

### Formato de Saída
```
Linha 1: <PALAVRA_CHAVE, "int">
Linha 1: <IDENTIFICADOR, "x">
Linha 1: <PONTO_VIRGULA, ";">
```

---

## Programa 03 — Analisador Léxico (Diagrama de Transição)

### Funcionalidades
Mesmas do Programa 02, mas implementado como uma **máquina de estados explícita** com `switch/case`.

### Estados do Diagrama de Transição
| Estado | Descrição |
|--------|-----------|
| 0 | Inicial — classifica caractere e decide próximo estado |
| 1 | Lendo número inteiro (acumulando dígitos) |
| 2 | Lendo parte decimal (após `.`) |
| 3 | Lendo identificador / palavra-chave |
| 4 | Operador relacional `<` (pode ser `<` ou `<=`) |
| 5 | Operador relacional `>` (pode ser `>` ou `>=`) |
| 6 | Operador `=` (verifica se é `==`) |
| 7 | Operador `!` (deve ser `!=`) |
| 8 | Possível início de comentário (`/` lido) |
| 9 | Dentro de comentário de linha (`//`) |
| 10 | Dentro de comentário de bloco (`/* */`) |
| 11 | Possível fim de comentário de bloco (`*` lido) |
| 12 | Operador aritmético reconhecido (`+`, `-`, `*`) |
| 13 | Ponto-e-vírgula reconhecido |
| 14 | Fim do código fonte (`$`) |
| 99 | Erro — caractere inválido |

### DHE (Diagrama Hierárquico de Estrutura)
```
main()
├── inicializarTabela()
├── analisadorLexico()
│   ├── buscarTabela(nome)          → int
│   ├── inserirTabela(nome, tipo)
│   └── adicionarToken(tipo, lexema, linha)
├── tipoTokenParaString(tipo)       → const char*
└── imprimirTabela()
```

### Formato de Saída
```
Linha 1: <PALAVRA_CHAVE, "int">
Linha 1: <IDENTIFICADOR, "x">
Linha 1: <PONTO_VIRGULA, ";">
```

---

## Convenções

- **Fim de linha de código**: `;` (ponto-e-vírgula)
- **Fim do código fonte**: `$` (cifrão)
- **Tabela de símbolos**: vetor estático (sem ponteiros), versão 1
- **Linguagem**: C99, compilável com `gcc -Wall`
- **Comentários e mensagens**: em Português Brasileiro

## Estrutura dos Arquivos

```
├── programa1.c    # Conversor infixa → pós-fixa
├── programa2.c    # Analisador léxico (funções)
├── programa3.c    # Analisador léxico (switch/case)
├── entrada1.txt   # Entrada de teste para Programa 1
├── entrada2.txt   # Entrada de teste para Programas 2 e 3
└── README.md      # Este arquivo
```
