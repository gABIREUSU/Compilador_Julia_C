#include <stdio.h>
#include "parser.h"
#include "../Lexico/erros.h"

#define TAM_DESCRICAO 80
#define TAM_AVISO 200
#define MAX_BLOCOS_ANINHADOS 100
#define MAX_ELEMENTOS_POR_LINHA 1000

static const ListaTokens *lista;
static int posicao;
static int em_panico;
static int abortado;
static int blocos_abertos;
static int elementos_na_linha;

static No *analisar_expressao(void);
static No *analisar_unario(void);
static No *analisar_comando(void);

static const Token *atual(void) { return &lista->itens[posicao]; }

static int verificar(TipoToken tipo) { return atual()->tipo == tipo; }

static int eh_separador(void) {
    return verificar(TOK_NEWLINE) || verificar(TOK_PONTO_VIRGULA);
}

static int eh_fim_de_bloco(void) {
    return verificar(TOK_END) || verificar(TOK_ELSE)
        || verificar(TOK_ELSEIF) || verificar(TOK_EOF);
}

static const Token *avancar(void) {
    const Token *token = atual();
    if (eh_separador()) elementos_na_linha = 0;
    if (token->tipo != TOK_EOF) posicao++;
    return token;
}

static int consumir(TipoToken tipo) {
    if (!verificar(tipo)) return 0;
    avancar();
    return 1;
}

static void erro(const char *mensagem) {
    if (em_panico || abortado) return;
    erros_adicionar(FASE_SINTATICA, atual()->linha, atual()->coluna, mensagem);
    em_panico = 1;
}

static void descrever_atual(char *saida) {
    if (verificar(TOK_NEWLINE)) {
        snprintf(saida, TAM_DESCRICAO, "fim de linha");
    } else if (verificar(TOK_EOF)) {
        snprintf(saida, TAM_DESCRICAO, "fim de arquivo");
    } else {
        snprintf(saida, TAM_DESCRICAO, "'%.60s'", atual()->lexema);
    }
}

static void erro_esperado(const char *esperado) {
    char encontrado[TAM_DESCRICAO];
    char mensagem[TAM_AVISO];
    descrever_atual(encontrado);
    snprintf(mensagem, sizeof mensagem, "esperado %s, encontrado %s", esperado, encontrado);
    erro(mensagem);
}

static int esperar(TipoToken tipo, const char *esperado) {
    if (consumir(tipo)) return 1;
    erro_esperado(esperado);
    return 0;
}

static void pular_resto_da_linha(void) {
    while (!eh_separador() && !verificar(TOK_EOF)) avancar();
}

static void sincronizar(void) {
    pular_resto_da_linha();
    em_panico = 0;
}

static void ler_nome(No *no, const char *esperado) {
    if (verificar(TOK_ID)) {
        snprintf(no->texto, TAM_LEXEMA, "%s", avancar()->lexema);
    } else {
        erro_esperado(esperado);
    }
}

static TipoDado analisar_tipo(void) {
    TipoDado tipo = verificar(TOK_ID) ? ast_tipo_por_nome(atual()->lexema) : TIPO_NENHUM;
    if (tipo == TIPO_NENHUM) {
        erro_esperado("um tipo (Int, Float64, Bool ou String)");
    } else {
        avancar();
    }
    return tipo;
}

static No *criar_operacao(const Token *operador, No *esquerda, No *direita) {
    No *no = ast_criar(NO_OPERACAO, operador);
    ast_adicionar_filho(no, esquerda);
    ast_adicionar_filho(no, direita);
    return no;
}

static void analisar_argumentos(No *chamada) {
    if (consumir(TOK_FECHA_PAR)) return;
    do {
        ast_adicionar_filho(chamada, analisar_expressao());
    } while (consumir(TOK_VIRGULA));
    esperar(TOK_FECHA_PAR, "')' ou ','");
}

static No *analisar_primario(void) {
    switch (atual()->tipo) {
    case TOK_INT:
        return ast_criar(NO_INTEIRO, avancar());
    case TOK_FLOAT:
        return ast_criar(NO_REAL, avancar());
    case TOK_STRING:
        return ast_criar(NO_TEXTO, avancar());
    case TOK_TRUE:
    case TOK_FALSE:
        return ast_criar(NO_BOOLEANO, avancar());
    case TOK_ID: {
        const Token *nome = avancar();
        if (!consumir(TOK_ABRE_PAR)) return ast_criar(NO_VARIAVEL, nome);
        No *chamada = ast_criar(NO_CHAMADA, nome);
        analisar_argumentos(chamada);
        return chamada;
    }
    case TOK_ABRE_PAR: {
        avancar();
        No *interna = analisar_expressao();
        esperar(TOK_FECHA_PAR, "')'");
        return interna;
    }
    case TOK_ABRE_COL:
        erro("vetores nao fazem parte da sublinguagem");
        return ast_criar(NO_ERRO, atual());
    default:
        erro_esperado("um valor ou uma expressao");
        return ast_criar(NO_ERRO, atual());
    }
}

static No *analisar_potencia(void) {
    No *base = analisar_primario();
    if (!verificar(TOK_POTENCIA)) return base;
    const Token *operador = avancar();
    return criar_operacao(operador, base, analisar_unario());
}

static No *analisar_unario(void) {
    if (++elementos_na_linha > MAX_ELEMENTOS_POR_LINHA) {
        erro("expressao longa demais");
        pular_resto_da_linha();
        return ast_criar(NO_ERRO, atual());
    }
    if (verificar(TOK_MENOS) || verificar(TOK_NAO)) {
        No *no = ast_criar(NO_OPERACAO_UNARIA, avancar());
        ast_adicionar_filho(no, analisar_unario());
        return no;
    }
    return analisar_potencia();
}

static No *analisar_termo(void) {
    No *no = analisar_unario();
    while (verificar(TOK_VEZES) || verificar(TOK_DIV) || verificar(TOK_RESTO)) {
        const Token *operador = avancar();
        no = criar_operacao(operador, no, analisar_unario());
    }
    return no;
}

static No *analisar_soma(void) {
    No *no = analisar_termo();
    while (verificar(TOK_MAIS) || verificar(TOK_MENOS)) {
        const Token *operador = avancar();
        no = criar_operacao(operador, no, analisar_termo());
    }
    return no;
}

static int eh_comparacao(void) {
    return verificar(TOK_IGUAL) || verificar(TOK_DIFERENTE)
        || verificar(TOK_MENOR) || verificar(TOK_MENOR_IGUAL)
        || verificar(TOK_MAIOR) || verificar(TOK_MAIOR_IGUAL);
}

static No *analisar_comparacao(void) {
    No *no = analisar_soma();
    if (!eh_comparacao()) return no;
    const Token *operador = avancar();
    no = criar_operacao(operador, no, analisar_soma());
    if (eh_comparacao()) {
        erro("comparacao encadeada nao e permitida: use && entre as comparacoes");
    }
    return no;
}

static No *analisar_e_logico(void) {
    No *no = analisar_comparacao();
    while (verificar(TOK_E_LOGICO)) {
        const Token *operador = avancar();
        no = criar_operacao(operador, no, analisar_comparacao());
    }
    return no;
}

static No *analisar_expressao(void) {
    No *no = analisar_e_logico();
    while (verificar(TOK_OU_LOGICO)) {
        const Token *operador = avancar();
        no = criar_operacao(operador, no, analisar_e_logico());
    }
    return no;
}

static void analisar_comandos(No *pai) {
    while (!eh_fim_de_bloco()) {
        if (eh_separador()) {
            avancar();
            continue;
        }
        ast_adicionar_filho(pai, analisar_comando());
        if (!eh_separador() && !eh_fim_de_bloco()) erro_esperado("fim de linha ou ';'");
        if (em_panico) sincronizar();
    }
}

static void analisar_corpo(No *pai) {
    if (blocos_abertos == MAX_BLOCOS_ANINHADOS) {
        erro("blocos aninhados demais");
        abortado = 1;
        posicao = lista->quantidade - 1;
        return;
    }
    blocos_abertos++;
    analisar_comandos(pai);
    blocos_abertos--;
}

static void adicionar_bloco(No *pai) {
    No *bloco = ast_criar(NO_BLOCO, atual());
    analisar_corpo(bloco);
    ast_adicionar_filho(pai, bloco);
}

static void encerrar_cabecalho(void) {
    if (!eh_separador() && !verificar(TOK_EOF)) erro_esperado("fim de linha ou ';'");
    if (em_panico) sincronizar();
}

static void fechar_bloco(const char *abertura, int linha) {
    if (consumir(TOK_END)) return;
    char esperado[TAM_DESCRICAO];
    snprintf(esperado, sizeof esperado,
             "'end' para fechar o '%s' da linha %d", abertura, linha);
    erro_esperado(esperado);
}

static void analisar_parametros(No *funcao) {
    if (consumir(TOK_FECHA_PAR)) return;
    do {
        if (!verificar(TOK_ID)) {
            erro_esperado("o nome de um parametro");
            return;
        }
        No *parametro = ast_criar(NO_PARAMETRO, avancar());
        esperar(TOK_ANOTACAO_TIPO, "'::' e o tipo do parametro");
        parametro->tipo_dado = analisar_tipo();
        ast_adicionar_filho(funcao, parametro);
    } while (consumir(TOK_VIRGULA));
    esperar(TOK_FECHA_PAR, "')' ou ','");
}

static No *analisar_funcao(void) {
    No *funcao = ast_criar(NO_FUNCAO, avancar());
    ler_nome(funcao, "o nome da funcao");
    if (esperar(TOK_ABRE_PAR, "'('")) analisar_parametros(funcao);
    if (consumir(TOK_ANOTACAO_TIPO)) funcao->tipo_dado = analisar_tipo();
    encerrar_cabecalho();
    adicionar_bloco(funcao);
    fechar_bloco("function", funcao->linha);
    return funcao;
}

static void analisar_condicao_e_bloco(No *no) {
    ast_adicionar_filho(no, analisar_expressao());
    encerrar_cabecalho();
    adicionar_bloco(no);
}

static No *analisar_se(void) {
    No *se = ast_criar(NO_SE, avancar());
    analisar_condicao_e_bloco(se);
    while (verificar(TOK_ELSEIF)) {
        No *senao_se = ast_criar(NO_SENAO_SE, avancar());
        analisar_condicao_e_bloco(senao_se);
        ast_adicionar_filho(se, senao_se);
    }
    if (verificar(TOK_ELSE)) {
        No *senao = ast_criar(NO_SENAO, avancar());
        analisar_corpo(senao);
        ast_adicionar_filho(se, senao);
    }
    fechar_bloco("if", se->linha);
    return se;
}

static No *analisar_enquanto(void) {
    No *enquanto = ast_criar(NO_ENQUANTO, avancar());
    analisar_condicao_e_bloco(enquanto);
    fechar_bloco("while", enquanto->linha);
    return enquanto;
}

static No *analisar_para(void) {
    No *para = ast_criar(NO_PARA, avancar());
    ler_nome(para, "o nome da variavel do 'for'");
    esperar(TOK_IN, "'in'");
    ast_adicionar_filho(para, analisar_soma());
    esperar(TOK_DOIS_PONTOS, "':' no intervalo do 'for'");
    ast_adicionar_filho(para, analisar_soma());
    encerrar_cabecalho();
    adicionar_bloco(para);
    fechar_bloco("for", para->linha);
    return para;
}

static No *analisar_retorno(void) {
    No *retorno = ast_criar(NO_RETORNO, avancar());
    if (!eh_separador() && !eh_fim_de_bloco()) {
        ast_adicionar_filho(retorno, analisar_expressao());
    }
    return retorno;
}

static int eh_atribuicao(void) {
    return verificar(TOK_ATRIB) || verificar(TOK_MAIS_ATRIB)
        || verificar(TOK_MENOS_ATRIB) || verificar(TOK_VEZES_ATRIB)
        || verificar(TOK_DIV_ATRIB);
}

static No *analisar_comando_id(void) {
    const Token *nome = avancar();

    if (consumir(TOK_ANOTACAO_TIPO)) {
        No *declaracao = ast_criar(NO_DECLARACAO, nome);
        declaracao->tipo_dado = analisar_tipo();
        esperar(TOK_ATRIB, "'=' e um valor inicial");
        ast_adicionar_filho(declaracao, analisar_expressao());
        return declaracao;
    }
    if (eh_atribuicao()) {
        No *atribuicao = ast_criar(NO_ATRIBUICAO, nome);
        atribuicao->operador = avancar()->tipo;
        ast_adicionar_filho(atribuicao, analisar_expressao());
        return atribuicao;
    }
    if (consumir(TOK_ABRE_PAR)) {
        No *chamada = ast_criar(NO_CHAMADA, nome);
        analisar_argumentos(chamada);
        return chamada;
    }

    char esperado[TAM_DESCRICAO];
    snprintf(esperado, sizeof esperado,
             "'::', '=' ou '(' depois de '%.40s'", nome->lexema);
    erro_esperado(esperado);
    return ast_criar(NO_ERRO, nome);
}

static No *analisar_comando(void) {
    switch (atual()->tipo) {
    case TOK_FUNCTION:
        if (blocos_abertos > 0) erro("funcao so pode ser declarada fora de outros blocos");
        return analisar_funcao();
    case TOK_IF:
        return analisar_se();
    case TOK_WHILE:
        return analisar_enquanto();
    case TOK_FOR:
        return analisar_para();
    case TOK_RETURN:
        return analisar_retorno();
    case TOK_BREAK:
        return ast_criar(NO_BREAK, avancar());
    case TOK_CONTINUE:
        return ast_criar(NO_CONTINUE, avancar());
    case TOK_ID:
        return analisar_comando_id();
    default:
        erro_esperado("um comando");
        return ast_criar(NO_ERRO, atual());
    }
}

No *parser_analisar(const ListaTokens *tokens) {
    lista = tokens;
    posicao = 0;
    em_panico = 0;
    abortado = 0;
    blocos_abertos = 0;
    elementos_na_linha = 0;

    No *programa = ast_criar(NO_PROGRAMA, atual());
    for (;;) {
        analisar_comandos(programa);
        if (verificar(TOK_EOF)) break;

        char mensagem[TAM_AVISO];
        snprintf(mensagem, sizeof mensagem,
                 "'%s' sem um bloco aberto correspondente", atual()->lexema);
        erro(mensagem);
        avancar();
        sincronizar();
    }
    return programa;
}
