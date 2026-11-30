#ifndef ERROS_H
#define ERROS_H

typedef enum {
    FASE_LEXICA,
    FASE_SINTATICA,
    FASE_SEMANTICA,
    FASE_QTD
} FaseErro;

typedef enum {
    ERR_CARACTERE_INVALIDO,
    ERR_STRING_NAO_FECHADA,
    ERR_NUMERO_MALFORMADO,
    ERR_OPERADOR_INCOMPLETO,
    ERR_LEXEMA_LONGO,
    ERR_NUMERO_FORA_FAIXA,
    ERR_COMENTARIO_NAO_FECHADO,
    ERR_QTD
} CodigoErro;

void erros_registrar(CodigoErro codigo, int linha, int coluna, const char *trecho);
void erros_adicionar(FaseErro fase, int linha, int coluna, const char *mensagem);
int  erros_quantidade(void);
int  erros_quantidade_fase(FaseErro fase);
void erros_imprimir(FaseErro fase);
void erros_liberar(void);

#endif
