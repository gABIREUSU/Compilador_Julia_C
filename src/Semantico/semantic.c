#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "semantic.h"
#include "escopo.h"
#include "../Lexico/erros.h"

#define TAM_AVISO 200

static const No *funcao_atual;
static int lacos_abertos;

static TipoDado analisar_expressao(const No *no);
static void analisar_comandos(const No *pai);

static void erro(const No *no, const char *formato, ...) {
    char mensagem[TAM_AVISO];
    va_list argumentos;
    va_start(argumentos, formato);
    vsnprintf(mensagem, sizeof mensagem, formato, argumentos);
    va_end(argumentos);
    erros_adicionar(FASE_SEMANTICA, no->linha, no->coluna, mensagem);
}

static int eh_embutida(const char *nome) {
    return strcmp(nome, "print") == 0 || strcmp(nome, "println") == 0;
}

static int eh_numero(TipoDado tipo) {
    return tipo == TIPO_INT || tipo == TIPO_FLOAT64;
}

static int pode_atribuir(TipoDado destino, TipoDado origem) {
    if (destino == TIPO_INVALIDO || origem == TIPO_INVALIDO) return 1;
    if (destino == origem) return 1;
    return destino == TIPO_FLOAT64 && origem == TIPO_INT;
}

static void declarar(const No *no, CategoriaDeclaracao categoria, TipoDado tipo) {
    if (eh_embutida(no->texto)) {
        erro(no, "'%s' e uma funcao embutida e nao pode ser declarada", no->texto);
        return;
    }
    const Declaracao *anterior = escopo_buscar_no_atual(no->texto);
    if (anterior != NULL) {
        erro(no, "'%s' ja foi declarado neste escopo, na linha %d",
             no->texto, anterior->no->linha);
        return;
    }
    escopo_declarar(no, categoria, tipo);
}

static TipoDado analisar_valor(const No *no) {
    TipoDado tipo = analisar_expressao(no);
    if (tipo == TIPO_NENHUM) {
        erro(no, "'%s' nao retorna um valor", no->texto);
        return TIPO_INVALIDO;
    }
    return tipo;
}

static TipoDado resultado_numerico(TipoDado esquerda, TipoDado direita) {
    if (esquerda == TIPO_INT && direita == TIPO_INT) return TIPO_INT;
    return TIPO_FLOAT64;
}

static TipoDado tipo_da_operacao(TipoToken operador, TipoDado esquerda, TipoDado direita) {
    int numeros = eh_numero(esquerda) && eh_numero(direita);

    switch (operador) {
    case TOK_VEZES:
        if (esquerda == TIPO_STRING && direita == TIPO_STRING) return TIPO_STRING;
        return numeros ? resultado_numerico(esquerda, direita) : TIPO_INVALIDO;
    case TOK_MAIS:
    case TOK_MENOS:
    case TOK_RESTO:
    case TOK_POTENCIA:
        return numeros ? resultado_numerico(esquerda, direita) : TIPO_INVALIDO;
    case TOK_DIV:
        return numeros ? TIPO_FLOAT64 : TIPO_INVALIDO;
    case TOK_IGUAL:
    case TOK_DIFERENTE:
        return (numeros || esquerda == direita) ? TIPO_BOOL : TIPO_INVALIDO;
    case TOK_MENOR:
    case TOK_MENOR_IGUAL:
    case TOK_MAIOR:
    case TOK_MAIOR_IGUAL:
        return numeros ? TIPO_BOOL : TIPO_INVALIDO;
    case TOK_E_LOGICO:
    case TOK_OU_LOGICO:
        return (esquerda == TIPO_BOOL && direita == TIPO_BOOL) ? TIPO_BOOL : TIPO_INVALIDO;
    default:
        return TIPO_INVALIDO;
    }
}

static TipoDado conferir_operacao(const No *no, TipoToken operador, const char *simbolo,
                                  TipoDado esquerda, TipoDado direita) {
    if (esquerda == TIPO_INVALIDO || direita == TIPO_INVALIDO) return TIPO_INVALIDO;

    TipoDado resultado = tipo_da_operacao(operador, esquerda, direita);
    if (resultado == TIPO_INVALIDO) {
        erro(no, "operador '%s' nao se aplica a %s e %s",
             simbolo, ast_nome_tipo(esquerda), ast_nome_tipo(direita));
    }
    return resultado;
}

static TipoDado analisar_operacao(const No *no) {
    TipoDado esquerda = analisar_valor(no->filhos[0]);
    TipoDado direita = analisar_valor(no->filhos[1]);
    return conferir_operacao(no, no->operador, no->texto, esquerda, direita);
}

static TipoDado analisar_operacao_unaria(const No *no) {
    TipoDado tipo = analisar_valor(no->filhos[0]);
    if (tipo == TIPO_INVALIDO) return TIPO_INVALIDO;

    int valido = (no->operador == TOK_NAO) ? tipo == TIPO_BOOL : eh_numero(tipo);
    if (!valido) {
        erro(no, "operador '%s' nao se aplica a %s", no->texto, ast_nome_tipo(tipo));
        return TIPO_INVALIDO;
    }
    return tipo;
}

static TipoDado analisar_variavel(const No *no) {
    const Declaracao *d = escopo_buscar(no->texto);
    if (d == NULL) {
        erro(no, "variavel '%s' usada sem ter sido declarada", no->texto);
        return TIPO_INVALIDO;
    }
    if (d->categoria == DECL_FUNCAO) {
        erro(no, "'%s' e uma funcao: para usa-la, chame '%s(...)'", no->texto, no->texto);
        return TIPO_INVALIDO;
    }
    return d->tipo;
}

static void analisar_argumentos_sem_assinatura(const No *chamada) {
    for (int i = 0; i < chamada->qtd_filhos; i++) {
        analisar_valor(chamada->filhos[i]);
    }
}

static int contar_parametros(const No *funcao) {
    int total = 0;
    while (total < funcao->qtd_filhos && funcao->filhos[total]->tipo == NO_PARAMETRO) {
        total++;
    }
    return total;
}

static void conferir_argumentos(const No *chamada, const No *funcao) {
    int esperados = contar_parametros(funcao);
    if (chamada->qtd_filhos != esperados) {
        erro(chamada, "funcao '%s' espera %d argumento(s), mas recebeu %d",
             chamada->texto, esperados, chamada->qtd_filhos);
    }
    for (int i = 0; i < chamada->qtd_filhos; i++) {
        const No *argumento = chamada->filhos[i];
        TipoDado recebido = analisar_valor(argumento);
        if (i >= esperados) continue;

        TipoDado esperado = funcao->filhos[i]->tipo_dado;
        if (!pode_atribuir(esperado, recebido)) {
            erro(argumento, "o argumento %d de '%s' deve ser %s, mas e %s",
                 i + 1, chamada->texto, ast_nome_tipo(esperado), ast_nome_tipo(recebido));
        }
    }
}

static TipoDado analisar_chamada(const No *chamada) {
    if (eh_embutida(chamada->texto)) {
        analisar_argumentos_sem_assinatura(chamada);
        return TIPO_NENHUM;
    }

    const Declaracao *d = escopo_buscar(chamada->texto);
    if (d == NULL || d->categoria != DECL_FUNCAO) {
        if (d == NULL) {
            erro(chamada, "funcao '%s' nao foi declarada", chamada->texto);
        } else {
            erro(chamada, "'%s' nao e uma funcao", chamada->texto);
        }
        analisar_argumentos_sem_assinatura(chamada);
        return TIPO_INVALIDO;
    }

    conferir_argumentos(chamada, d->no);
    return d->tipo;
}

static TipoDado analisar_expressao(const No *no) {
    switch (no->tipo) {
    case NO_INTEIRO:          return TIPO_INT;
    case NO_REAL:             return TIPO_FLOAT64;
    case NO_TEXTO:            return TIPO_STRING;
    case NO_BOOLEANO:         return TIPO_BOOL;
    case NO_VARIAVEL:         return analisar_variavel(no);
    case NO_CHAMADA:          return analisar_chamada(no);
    case NO_OPERACAO:         return analisar_operacao(no);
    case NO_OPERACAO_UNARIA:  return analisar_operacao_unaria(no);
    default:                  return TIPO_INVALIDO;
    }
}

static void conferir_atribuicao(const No *no, TipoDado destino, TipoDado origem) {
    if (!pode_atribuir(destino, origem)) {
        erro(no, "nao e possivel guardar um valor %s em '%s', que e do tipo %s",
             ast_nome_tipo(origem), no->texto, ast_nome_tipo(destino));
    }
}

static void analisar_declaracao(const No *no) {
    TipoDado valor = analisar_valor(no->filhos[0]);
    conferir_atribuicao(no, no->tipo_dado, valor);
    declarar(no, DECL_VARIAVEL, no->tipo_dado);
}

static TipoToken operador_da_atribuicao(TipoToken atribuicao) {
    switch (atribuicao) {
    case TOK_MAIS_ATRIB:  return TOK_MAIS;
    case TOK_MENOS_ATRIB: return TOK_MENOS;
    case TOK_VEZES_ATRIB: return TOK_VEZES;
    default:              return TOK_DIV;
    }
}

static void analisar_atribuicao(const No *no) {
    TipoDado valor = analisar_valor(no->filhos[0]);
    const Declaracao *d = escopo_buscar(no->texto);

    if (d == NULL) {
        erro(no, "variavel '%s' usada sem ter sido declarada", no->texto);
        return;
    }
    if (d->categoria == DECL_FUNCAO) {
        erro(no, "'%s' e uma funcao e nao pode receber um valor", no->texto);
        return;
    }
    if (no->operador != TOK_ATRIB) {
        valor = conferir_operacao(no, operador_da_atribuicao(no->operador),
                                  ast_simbolo_atribuicao(no->operador), d->tipo, valor);
    }
    conferir_atribuicao(no, d->tipo, valor);
}

static void analisar_condicao(const No *condicao, const char *comando) {
    TipoDado tipo = analisar_valor(condicao);
    if (tipo != TIPO_BOOL && tipo != TIPO_INVALIDO) {
        erro(condicao, "a condicao do '%s' deve ser Bool, mas e %s",
             comando, ast_nome_tipo(tipo));
    }
}

static void analisar_se(const No *se) {
    analisar_condicao(se->filhos[0], "if");
    analisar_comandos(se->filhos[1]);

    for (int i = 2; i < se->qtd_filhos; i++) {
        const No *ramo = se->filhos[i];
        if (ramo->tipo == NO_SENAO_SE) {
            analisar_condicao(ramo->filhos[0], "elseif");
            analisar_comandos(ramo->filhos[1]);
        } else {
            analisar_comandos(ramo);
        }
    }
}

static void abrir_escopo_de_laco(const char *palavra, const No *laco) {
    char nome[TAM_NOME_ESCOPO];
    snprintf(nome, sizeof nome, "%s da linha %d", palavra, laco->linha);
    escopo_abrir(nome);
    lacos_abertos++;
}

static void fechar_escopo_de_laco(void) {
    lacos_abertos--;
    escopo_fechar();
}

static void analisar_enquanto(const No *enquanto) {
    analisar_condicao(enquanto->filhos[0], "while");
    abrir_escopo_de_laco("while", enquanto);
    analisar_comandos(enquanto->filhos[1]);
    fechar_escopo_de_laco();
}

static void analisar_limite(const No *limite) {
    TipoDado tipo = analisar_valor(limite);
    if (tipo != TIPO_INT && tipo != TIPO_INVALIDO) {
        erro(limite, "os limites do 'for' devem ser Int, mas este e %s", ast_nome_tipo(tipo));
    }
}

static void analisar_para(const No *para) {
    analisar_limite(para->filhos[0]);
    analisar_limite(para->filhos[1]);
    abrir_escopo_de_laco("for", para);
    declarar(para, DECL_VARIAVEL, TIPO_INT);
    analisar_comandos(para->filhos[2]);
    fechar_escopo_de_laco();
}

static void analisar_funcao(const No *funcao) {
    const Declaracao *registrada = escopo_buscar_no_atual(funcao->texto);
    if (registrada == NULL || registrada->no != funcao) {
        declarar(funcao, DECL_FUNCAO, funcao->tipo_dado);
    }

    char nome[TAM_NOME_ESCOPO];
    snprintf(nome, sizeof nome, "funcao %.40s", funcao->texto);
    escopo_abrir(nome);
    funcao_atual = funcao;

    int parametros = contar_parametros(funcao);
    for (int i = 0; i < parametros; i++) {
        declarar(funcao->filhos[i], DECL_PARAMETRO, funcao->filhos[i]->tipo_dado);
    }
    analisar_comandos(funcao->filhos[parametros]);

    funcao_atual = NULL;
    escopo_fechar();
}

static void analisar_retorno(const No *retorno) {
    TipoDado valor = TIPO_NENHUM;
    if (retorno->qtd_filhos > 0) valor = analisar_valor(retorno->filhos[0]);

    if (funcao_atual == NULL) {
        erro(retorno, "'return' so pode ser usado dentro de uma funcao");
        return;
    }

    const char *nome = funcao_atual->texto;
    TipoDado esperado = funcao_atual->tipo_dado;

    if (esperado == TIPO_NENHUM) {
        if (retorno->qtd_filhos > 0) {
            erro(retorno, "a funcao '%s' nao declara tipo de retorno, "
                          "entao nao pode devolver um valor", nome);
        }
    } else if (retorno->qtd_filhos == 0) {
        erro(retorno, "a funcao '%s' deve retornar um valor do tipo %s",
             nome, ast_nome_tipo(esperado));
    } else if (!pode_atribuir(esperado, valor)) {
        erro(retorno, "a funcao '%s' deve retornar %s, mas o return devolve %s",
             nome, ast_nome_tipo(esperado), ast_nome_tipo(valor));
    }
}

static void analisar_comando(const No *no) {
    switch (no->tipo) {
    case NO_FUNCAO:     analisar_funcao(no); break;
    case NO_DECLARACAO: analisar_declaracao(no); break;
    case NO_ATRIBUICAO: analisar_atribuicao(no); break;
    case NO_CHAMADA:    analisar_chamada(no); break;
    case NO_SE:         analisar_se(no); break;
    case NO_ENQUANTO:   analisar_enquanto(no); break;
    case NO_PARA:       analisar_para(no); break;
    case NO_RETORNO:    analisar_retorno(no); break;
    case NO_BREAK:
    case NO_CONTINUE:
        if (lacos_abertos == 0) {
            erro(no, "'%s' so pode ser usado dentro de um laco", no->texto);
        }
        break;
    default:
        break;
    }
}

static void analisar_comandos(const No *pai) {
    for (int i = 0; i < pai->qtd_filhos; i++) {
        analisar_comando(pai->filhos[i]);
    }
}

static void registrar_funcoes(const No *programa) {
    for (int i = 0; i < programa->qtd_filhos; i++) {
        const No *item = programa->filhos[i];
        if (item->tipo == NO_FUNCAO && !eh_embutida(item->texto)
                && escopo_buscar_no_atual(item->texto) == NULL) {
            escopo_declarar(item, DECL_FUNCAO, item->tipo_dado);
        }
    }
}

void semantic_analisar(const No *programa) {
    funcao_atual = NULL;
    lacos_abertos = 0;

    escopo_abrir("global");
    registrar_funcoes(programa);
    analisar_comandos(programa);
    escopo_fechar();
}
