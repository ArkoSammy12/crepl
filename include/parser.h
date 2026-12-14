#ifndef CREPL_PARSER_H
#define CREPL_PARSER_H

typedef struct token_list token_list_t;

typedef enum unary_operator {
    PARSER_PLUS,
    PARSER_NEGATE
} unary_operator_t;

typedef enum binary_operator {
    PARSER_ADD,
    PARSER_SUBTRACT,
    PARSER_MULTIPLY,
    PARSER_DIVIDE,
    PARSER_MODULO,
    PARSER_POWER
} binary_operator_t;

typedef enum ast_node_kind {
    PARSER_OPERAND,
    PARSER_UNARY_OPERATION,
    PARSER_BINARY_OPERATION
} ast_node_kind_t;

typedef struct ast ast_t;

typedef struct ast_node {
    ast_node_kind_t ast_node_kind;
    union {
        struct {
            double value;
        } operand;
        struct {
            unary_operator_t unary_operator;
            struct ast_node *node;
        } unary_operation;
        struct {
            binary_operator_t binary_operator;
            struct ast_node *left;
            struct ast_node *right;
        } binary_operation;
    };
} ast_node_t;

typedef enum {
    PARSER_OK,
    PARSER_ERROR
} parse_result_kind_t;

typedef struct {
    parse_result_kind_t parse_result_kind;
    union {
        ast_t *value;
        char const *error_msg;
    };
} parse_result_t;

parse_result_t parser_parse(token_list_t *tokens);

ast_node_t *parser_get_ast_root(ast_t const *ast);

void parser_destroy_ast(ast_t *ast);

#endif //CREPL_PARSER_H