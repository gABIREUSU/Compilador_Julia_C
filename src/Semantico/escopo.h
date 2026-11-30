#ifndef ESCOPO_H
#define ESCOPO_H

#include "../Sintatico/ast.h"

#define TAM_NOME_ESCOPO 64

typedef enum {
    DECL_VARIAVEL,
    DECL_PARAMETRO,
    DECL_FUNCAO,
    DECL_QTD
} CategoriaDeclaracao;

typedef struct Declaracao {
    const No *no;
    CategoriaDeclaracao categoria;
    TipoDado tipo;
    int nivel;
    char escopo[TAM_NOME_ESCOPO];
    struct Declaracao *proxima;
} Declaracao;

void              escopo_abrir(const char *nome);
void              escopo_fechar(void);
void              escopo_declarar(const No *no, CategoriaDeclaracao categoria, TipoDado tipo);
const Declaracao *escopo_buscar(const char *nome);
const Declaracao *escopo_buscar_no_atual(const char *nome);
void              escopo_imprimir(void);
void              escopo_liberar(void);

#endif
