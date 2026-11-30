#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "escopo.h"
#include "../Lexico/simbolos.h"

#define TAM_BALDES_ESCOPO 31

typedef struct Escopo {
    char nome[TAM_NOME_ESCOPO];
    int nivel;
    Declaracao *baldes[TAM_BALDES_ESCOPO];
    struct Escopo *externo;
} Escopo;

static Escopo *topo = NULL;
static Declaracao **declaradas = NULL;
static int qtd = 0;
static int capacidade = 0;

static const char *nomes_categorias[DECL_QTD] = {
    [DECL_VARIAVEL]  = "variavel",
    [DECL_PARAMETRO] = "parametro",
    [DECL_FUNCAO]    = "funcao"
};

static void *alocar_zerado(size_t tamanho) {
    void *p = calloc(1, tamanho);
    if (p == NULL) {
        fprintf(stderr, "sem memoria\n");
        exit(1);
    }
    return p;
}

void escopo_abrir(const char *nome) {
    Escopo *novo = alocar_zerado(sizeof *novo);
    snprintf(novo->nome, TAM_NOME_ESCOPO, "%s", nome);
    novo->nivel = (topo == NULL) ? 0 : topo->nivel + 1;
    novo->externo = topo;
    topo = novo;
}

void escopo_fechar(void) {
    Escopo *fechado = topo;
    topo = fechado->externo;
    free(fechado);
}

static void guardar_para_impressao(Declaracao *declaracao) {
    if (qtd == capacidade) {
        int nova = (capacidade == 0) ? 32 : capacidade * 2;
        Declaracao **tmp = realloc(declaradas, nova * sizeof *tmp);
        if (tmp == NULL) {
            fprintf(stderr, "sem memoria\n");
            exit(1);
        }
        declaradas = tmp;
        capacidade = nova;
    }
    declaradas[qtd++] = declaracao;
}

void escopo_declarar(const No *no, CategoriaDeclaracao categoria, TipoDado tipo) {
    Declaracao *d = alocar_zerado(sizeof *d);
    unsigned long balde = simbolos_hash(no->texto) % TAM_BALDES_ESCOPO;

    d->no = no;
    d->categoria = categoria;
    d->tipo = tipo;
    d->nivel = topo->nivel;
    snprintf(d->escopo, TAM_NOME_ESCOPO, "%s", topo->nome);
    d->proxima = topo->baldes[balde];
    topo->baldes[balde] = d;
    guardar_para_impressao(d);
}

static const Declaracao *buscar_em(const Escopo *escopo, const char *nome) {
    const Declaracao *d = escopo->baldes[simbolos_hash(nome) % TAM_BALDES_ESCOPO];
    while (d != NULL) {
        if (strcmp(d->no->texto, nome) == 0) return d;
        d = d->proxima;
    }
    return NULL;
}

const Declaracao *escopo_buscar(const char *nome) {
    for (const Escopo *e = topo; e != NULL; e = e->externo) {
        const Declaracao *d = buscar_em(e, nome);
        if (d != NULL) return d;
    }
    return NULL;
}

const Declaracao *escopo_buscar_no_atual(const char *nome) {
    return buscar_em(topo, nome);
}

void escopo_imprimir(void) {
    printf("\nTABELA DE SIMBOLOS POR ESCOPO\n");
    printf("%-20s %-10s %-8s %-6s %-6s %s\n",
           "nome", "categoria", "tipo", "linha", "nivel", "escopo");
    for (int i = 0; i < qtd; i++) {
        const Declaracao *d = declaradas[i];
        printf("%-20s %-10s %-8s %-6d %-6d %s\n",
               d->no->texto, nomes_categorias[d->categoria],
               d->tipo == TIPO_NENHUM ? "-" : ast_nome_tipo(d->tipo),
               d->no->linha, d->nivel, d->escopo);
    }
}

void escopo_liberar(void) {
    while (topo != NULL) escopo_fechar();
    for (int i = 0; i < qtd; i++) free(declaradas[i]);
    free(declaradas);
    declaradas = NULL;
    qtd = capacidade = 0;
}
