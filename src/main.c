/*
 * Compiladores - AAI - Grupo Julia
 * Gabriel Andrade Martins Aguiar
 * Gabrielle de Souza Costa
 * Julia Vitoria Silva
 * Taylor Junio Ferreira Almeida
 */
#include <stdio.h>
#include "Lexico/token.h"
#include "Lexico/entrada.h"
#include "Lexico/lexico.h"
#include "Lexico/simbolos.h"
#include "Lexico/erros.h"
#include "Sintatico/parser.h"
#include "Semantico/semantic.h"
#include "Semantico/escopo.h"

static void imprimir_token(const Token *t) {
    printf("%-14s %3d:%-3d  %-12s", token_nome(t->tipo), t->linha, t->coluna, t->lexema);
    switch (t->tipo) {
        case TOK_ID:    printf("simbolo=%d", t->indice_simbolo); break;
        case TOK_INT:   printf("valor=%lld", t->valor_inteiro); break;
        case TOK_FLOAT: printf("valor=%g", t->valor_real); break;
        default: break;
    }
    printf("\n");
}

static ListaTokens executar_lexico(void) {
    ListaTokens tokens = {NULL, 0, 0};
    Token t;

    printf("=== TOKENS ===\n");
    do {
        t = lexico_proximo_token();
        imprimir_token(&t);
        lista_tokens_adicionar(&tokens, &t);
    } while (t.tipo != TOK_EOF);

    simbolos_imprimir();
    erros_imprimir(FASE_LEXICA);
    return tokens;
}

static No *executar_sintatico(const ListaTokens *tokens) {
    No *arvore = parser_analisar(tokens);

    printf("\n=== ARVORE SINTATICA ===\n");
    if (erros_quantidade_fase(FASE_SINTATICA) == 0) {
        ast_imprimir(arvore);
    } else {
        printf("arvore nao exibida: o programa tem erros sintaticos\n");
    }
    erros_imprimir(FASE_SINTATICA);
    if (erros_quantidade() == 0) printf("\nO programa pertence a gramatica.\n");
    return arvore;
}

static void executar_semantico(const No *arvore) {
    printf("\n=== ANALISE SEMANTICA ===\n");
    if (erros_quantidade_fase(FASE_SINTATICA) > 0) {
        printf("nao executada: corrija primeiro os erros sintaticos\n");
        return;
    }
    semantic_analisar(arvore);
    escopo_imprimir();
    erros_imprimir(FASE_SEMANTICA);
}

static void imprimir_resultado(void) {
    int total = erros_quantidade();
    if (total == 0) {
        printf("\nAnalise concluida sem erros.\n");
    } else {
        printf("\nAnalise concluida com %d erro(s).\n", total);
    }
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "uso: %s arquivo.jl\n", argv[0]);
        return 1;
    }
    if (!entrada_abrir(argv[1])) {
        perror(argv[1]);
        return 1;
    }

    simbolos_inicializar();
    lexico_iniciar();

    ListaTokens tokens = executar_lexico();
    No *arvore = executar_sintatico(&tokens);

    executar_semantico(arvore);
    imprimir_resultado();

    int tem_erros = erros_quantidade() > 0;
    escopo_liberar();
    ast_liberar(arvore);
    lista_tokens_liberar(&tokens);
    simbolos_liberar();
    erros_liberar();
    entrada_fechar();
    return tem_erros ? 1 : 0;
}
