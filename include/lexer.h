#ifndef CREPL_LEXER_H
#define CREPL_LEXER_H

#include "token_list.h"

typedef enum {
    PLUS,
    MINUS,
    TIMES,
    DIVIDE,
    MODULO,
    POWER
} operator_t;

typedef enum {
    NUMBER,
    OPERATOR,
    LEFT_PARENTHESIS,
    RIGHT_PARENTHESIS,
    EOL
} token_kind_t;

typedef struct token {
    token_kind_t token_kind;
    union {
        double value;
        operator_t operator;
    };
} token_t;

typedef enum {
    OK,
    ERROR
} lex_result_kind_t;

typedef struct {
    lex_result_kind_t lex_result_kind;
    union {
        token_list_t *value;
        char *error_msg;
    };
} lex_result_t;

lex_result_t lexer_tokenize(char const *line);

#endif //CREPL_LEXER_H