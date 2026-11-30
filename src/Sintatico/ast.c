#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

static const char *nomes_nos[NO_QTD] = {
    [NO_PROGRAMA] = "Programa",
    [NO_FUNCAO] = "Funcao",
    [NO_PARAMETRO] = "Parametro",
    [NO_BLOCO] = "Bloco",
    [NO_DECLARACAO] = "Declaracao",
    [NO_ATRIBUICAO] = "Atribuicao",
    [NO_CHAMADA] = "Chamada",
    [NO_SE] = "Se",
    [NO_SENAO_SE] = "SenaoSe",
    [NO_SENAO] = "Senao",
    [NO_ENQUANTO] = "Enquanto",
    [NO_PARA] = "Para",
    [NO_RETORNO] = "Retorno",
    [NO_BREAK] = "Break",
    [NO_CONTINUE] = "Continue",
    [NO_OPERACAO] = "Operacao",
    [NO_OPERACAO_UNARIA] = "OperacaoUnaria",
    [NO_INTEIRO] = "Inteiro",
    [NO_REAL] = "Real",
    [NO_TEXTO] = "Texto",
    [NO_BOOLEANO] = "Booleano",
    [NO_VARIAVEL] = "Variavel",
    [NO_ERRO] = "Erro"
};

static const char *nomes_tipos[TIPO_QTD] = {
    [TIPO_NENHUM] = "Nenhum",
    [TIPO_INVALIDO] = "invalido",
    [TIPO_INT] = "Int",
    [TIPO_FLOAT64] = "Float64",
    [TIPO_BOOL] = "Bool",
    [TIPO_STRING] = "String"
};

const char *ast_nome_tipo(TipoDado tipo) {
    return nomes_tipos[tipo];
}

TipoDado ast_tipo_por_nome(const char *nome) {
    for (int t = TIPO_INT; t < TIPO_QTD; t++) {
        if (strcmp(nomes_tipos[t], nome) == 0) return (TipoDado)t;
    }
    return TIPO_NENHUM;
}

No *ast_criar(TipoNo tipo, const Token *token) {
    No *no = calloc(1, sizeof *no);
    if (no == NULL) {
        fprintf(stderr, "sem memoria\n");
        exit(1);
    }
    no->tipo = tipo;
    no->linha = token->linha;
    no->coluna = token->coluna;
    no->operador = token->tipo;
    snprintf(no->texto, TAM_LEXEMA, "%s", token->lexema);
    return no;
}

void ast_adicionar_filho(No *pai, No *filho) {
    if (pai->qtd_filhos == pai->capacidade) {
        int nova = (pai->capacidade == 0) ? 4 : pai->capacidade * 2;
        No **tmp = realloc(pai->filhos, nova * sizeof *tmp);
        if (tmp == NULL) {
            fprintf(stderr, "sem memoria\n");
            exit(1);
        }
        pai->filhos = tmp;
        pai->capacidade = nova;
    }
    pai->filhos[pai->qtd_filhos++] = filho;
}

const char *ast_simbolo_atribuicao(TipoToken operador) {
    switch (operador) {
        case TOK_MAIS_ATRIB:  return "+=";
        case TOK_MENOS_ATRIB: return "-=";
        case TOK_VEZES_ATRIB: return "*=";
        case TOK_DIV_ATRIB:   return "/=";
        default:              return "=";
    }
}

static void imprimir_detalhes(const No *no) {
    switch (no->tipo) {
    case NO_DECLARACAO:
    case NO_PARAMETRO:
        printf(" %s : %s", no->texto, ast_nome_tipo(no->tipo_dado));
        break;
    case NO_FUNCAO:
        printf(" %s", no->texto);
        if (no->tipo_dado != TIPO_NENHUM) printf(" : %s", ast_nome_tipo(no->tipo_dado));
        break;
    case NO_ATRIBUICAO:
        printf(" %s %s", no->texto, ast_simbolo_atribuicao(no->operador));
        break;
    case NO_CHAMADA:
    case NO_PARA:
    case NO_OPERACAO:
    case NO_OPERACAO_UNARIA:
    case NO_INTEIRO:
    case NO_REAL:
    case NO_TEXTO:
    case NO_BOOLEANO:
    case NO_VARIAVEL:
        printf(" %s", no->texto);
        break;
    default:
        break;
    }
}

static int contem_comandos(TipoNo tipo) {
    return tipo == NO_PROGRAMA || tipo == NO_BLOCO || tipo == NO_SENAO;
}

static void imprimir_no(const No *no, int nivel, int mostrar_linha) {
    printf("%*s%s", nivel * 2, "", nomes_nos[no->tipo]);
    imprimir_detalhes(no);
    if (mostrar_linha) printf(" (linha %d)", no->linha);
    printf("\n");

    for (int i = 0; i < no->qtd_filhos; i++) {
        const No *filho = no->filhos[i];
        int eh_comando = contem_comandos(no->tipo)
                      || filho->tipo == NO_SENAO_SE || filho->tipo == NO_SENAO;
        imprimir_no(filho, nivel + 1, eh_comando);
    }
}

void ast_imprimir(const No *raiz) {
    imprimir_no(raiz, 0, 0);
}

void ast_liberar(No *no) {
    if (no == NULL) return;
    for (int i = 0; i < no->qtd_filhos; i++) {
        ast_liberar(no->filhos[i]);
    }
    free(no->filhos);
    free(no);
}
