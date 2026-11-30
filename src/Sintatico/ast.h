#ifndef AST_H
#define AST_H

#include "../Lexico/token.h"

typedef enum {
    TIPO_NENHUM,
    TIPO_INVALIDO,
    TIPO_INT,
    TIPO_FLOAT64,
    TIPO_BOOL,
    TIPO_STRING,
    TIPO_QTD
} TipoDado;

typedef enum {
    NO_PROGRAMA, NO_FUNCAO, NO_PARAMETRO, NO_BLOCO,
    NO_DECLARACAO, NO_ATRIBUICAO, NO_CHAMADA,
    NO_SE, NO_SENAO_SE, NO_SENAO, NO_ENQUANTO, NO_PARA,
    NO_RETORNO, NO_BREAK, NO_CONTINUE,
    NO_OPERACAO, NO_OPERACAO_UNARIA,
    NO_INTEIRO, NO_REAL, NO_TEXTO, NO_BOOLEANO, NO_VARIAVEL,
    NO_ERRO,
    NO_QTD
} TipoNo;

typedef struct No {
    TipoNo tipo;
    int linha;
    int coluna;
    char texto[TAM_LEXEMA];
    TipoToken operador;
    TipoDado tipo_dado;
    struct No **filhos;
    int qtd_filhos;
    int capacidade;
} No;

No         *ast_criar(TipoNo tipo, const Token *token);
void        ast_adicionar_filho(No *pai, No *filho);
void        ast_imprimir(const No *raiz);
void        ast_liberar(No *no);
const char *ast_nome_tipo(TipoDado tipo);
TipoDado    ast_tipo_por_nome(const char *nome);
const char *ast_simbolo_atribuicao(TipoToken operador);

#endif
