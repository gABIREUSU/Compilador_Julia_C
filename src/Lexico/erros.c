#include <stdio.h>
#include <stdlib.h>
#include "erros.h"

#define TAM_MENSAGEM 200

typedef struct {
    FaseErro fase;
    int linha;
    int coluna;
    char mensagem[TAM_MENSAGEM];
} RegistroErro;

static RegistroErro *lista = NULL;
static int qtd = 0;
static int capacidade = 0;

static const char *titulos[FASE_QTD] = {
    [FASE_LEXICA]    = "ERROS LEXICOS",
    [FASE_SINTATICA] = "ERROS SINTATICOS",
    [FASE_SEMANTICA] = "ERROS SEMANTICOS"
};

static const char *mensagens[ERR_QTD] = {
    [ERR_CARACTERE_INVALIDO]  = "caractere invalido",
    [ERR_STRING_NAO_FECHADA]  = "string nao fechada",
    [ERR_NUMERO_MALFORMADO]   = "numero malformado",
    [ERR_OPERADOR_INCOMPLETO] = "operador incompleto",
    [ERR_LEXEMA_LONGO]        = "lexema maior que o limite",
    [ERR_NUMERO_FORA_FAIXA]   = "numero inteiro fora da faixa",
    [ERR_COMENTARIO_NAO_FECHADO] = "comentario de bloco nao fechado"
};

void erros_adicionar(FaseErro fase, int linha, int coluna, const char *mensagem) {
    if (qtd == capacidade) {
        int nova = (capacidade == 0) ? 8 : capacidade * 2;
        RegistroErro *tmp = realloc(lista, nova * sizeof *lista);
        if (tmp == NULL) {
            fprintf(stderr, "sem memoria\n");
            exit(1);
        }
        lista = tmp;
        capacidade = nova;
    }
    RegistroErro *r = &lista[qtd++];
    r->fase = fase;
    r->linha = linha;
    r->coluna = coluna;
    snprintf(r->mensagem, TAM_MENSAGEM, "%s", mensagem);
}

void erros_registrar(CodigoErro codigo, int linha, int coluna, const char *trecho) {
    char mensagem[TAM_MENSAGEM];
    snprintf(mensagem, sizeof mensagem, "%s ('%.63s')", mensagens[codigo], trecho);
    erros_adicionar(FASE_LEXICA, linha, coluna, mensagem);
}

int erros_quantidade(void) { return qtd; }

int erros_quantidade_fase(FaseErro fase) {
    int total = 0;
    for (int i = 0; i < qtd; i++) {
        if (lista[i].fase == fase) total++;
    }
    return total;
}

void erros_imprimir(FaseErro fase) {
    printf("\n%s (%d)\n", titulos[fase], erros_quantidade_fase(fase));
    for (int i = 0; i < qtd; i++) {
        if (lista[i].fase != fase) continue;
        printf("linha %d, coluna %d: %s\n",
               lista[i].linha, lista[i].coluna, lista[i].mensagem);
    }
}

void erros_liberar(void) {
    free(lista);
    lista = NULL;
    qtd = capacidade = 0;
}
