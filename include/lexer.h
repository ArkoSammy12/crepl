#ifndef CREPL_LEXER_H
#define CREPL_LEXER_H

typedef struct token_list token_list_t;

typedef enum {
    LEXER_PLUS,
    LEXER_MINUS,
    LEXER_TIMES,
    LEXER_DIVIDE,
    LEXER_MODULO,
    LEXER_POWER
} operator_t;

typedef enum {
    LEXER_NUMBER,
    LEXER_OPERATOR,
    LEXER_LEFT_PARENTHESIS,
    LEXER_RIGHT_PARENTHESIS,
    LEXER_EOL
} token_kind_t;

typedef struct token {
    token_kind_t token_kind;
    union {
        double value;
        operator_t operator;
    };
} token_t;

typedef enum {
    LEXER_OK,
    LEXER_ERROR
} lex_result_kind_t;

typedef struct {
    lex_result_kind_t lex_result_kind;
    union {
        token_list_t *value;
        char const *error_msg;
    };
} lex_result_t;

lex_result_t lexer_tokenize(char const *line);

#endif //CREPL_LEXER_H