#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>

#include "lexer.h"
#include "parser.h"
#include "token_list.h"

typedef enum {
    EVAL_ERROR,
    EVAL_OK
} eval_result_kind_t;

typedef struct {
    eval_result_kind_t eval_result_kind;
    union {
        double value;
        char const *err_msg;
    };
} eval_result_t;

static char *read_line(char *prompt) {
    if (prompt != NULL) {
        printf("%s", prompt);
    }
    printf(">");
    size_t capacity = 10;
    size_t length = 0;
    char *buff = calloc(capacity, sizeof(char));
    if (buff == NULL) {
        return NULL;
    }
    for (int c = getchar(); c != '\n' && c != EOF; c = getchar()) {
        if (length >= capacity - 1) {
            capacity *= 2;
            char *temp = realloc(buff, capacity);
            if (temp == NULL) {
                free(buff);
                return NULL;
            }
            buff = temp;
        }
        buff[length++] = (char) c;
    }
    buff[length] = 0;
    return buff;
}

static eval_result_t evaluate_ast_node(ast_node_t const *node) {
    if (node == NULL) {
        return (eval_result_t) {
            .eval_result_kind = EVAL_ERROR,
            .err_msg = "Missing AST node"
        };
    }

    switch (node->ast_node_kind) {
        case PARSER_OPERAND: {
            return (eval_result_t) {
                .eval_result_kind = EVAL_OK,
                .value = node->operand.value
            };
        }
        case PARSER_UNARY_OPERATION: {
            eval_result_t const eval = evaluate_ast_node(node->unary_operation.node);
            switch (eval.eval_result_kind) {
                case EVAL_ERROR: {
                    return eval;
                }
                case EVAL_OK: {
                    double const value = eval.value;
                    switch (node->unary_operation.unary_operator) {
                        case PARSER_PLUS: {
                            return (eval_result_t) {
                                .eval_result_kind = EVAL_OK,
                                .value = value
                            };
                        }
                        case PARSER_NEGATE: {
                            return (eval_result_t) {
                                .eval_result_kind = EVAL_OK,
                                .value = -value
                            };
                        }
                    }
                }
            }
            break;
        }
        case PARSER_BINARY_OPERATION: {
            eval_result_t const left_eval = evaluate_ast_node(node->binary_operation.left);
            if (left_eval.eval_result_kind == EVAL_ERROR) {
                return left_eval;
            }

            eval_result_t const right_eval = evaluate_ast_node(node->binary_operation.right);
            if (right_eval.eval_result_kind == EVAL_ERROR) {
                return right_eval;
            }

            double const lhs = left_eval.value;
            double const rhs = right_eval.value;

            switch (node->binary_operation.binary_operator) {
                case PARSER_ADD: {
                    return (eval_result_t) {
                        .eval_result_kind = EVAL_OK,
                        .value = lhs + rhs
                    };
                }
                case PARSER_SUBTRACT: {
                    return (eval_result_t) {
                        .eval_result_kind = EVAL_OK,
                        .value = lhs - rhs
                    };
                }
                case PARSER_MULTIPLY: {
                    return (eval_result_t) {
                        .eval_result_kind = EVAL_OK,
                        .value = lhs * rhs
                    };
                }
                case PARSER_DIVIDE: {
                    if (rhs == 0.0) {
                        return (eval_result_t) {
                            .eval_result_kind = EVAL_ERROR,
                            .err_msg = "Cannot divide by zero"
                        };
                    }

                    return (eval_result_t) {
                        .eval_result_kind = EVAL_OK,
                        .value = lhs / rhs
                    };
                }
                case PARSER_MODULO: {
                    if (rhs == 0.0) {
                        return (eval_result_t) {
                            .eval_result_kind = EVAL_ERROR,
                            .err_msg = "Cannot divide by zero"
                        };
                    }

                    return (eval_result_t) {
                        .eval_result_kind = EVAL_OK,
                        .value = fmod(lhs, rhs)
                    };
                }
                case PARSER_POWER: {
                    return (eval_result_t) {
                        .eval_result_kind = EVAL_OK,
                        .value = powl(lhs, rhs)
                    };
                }
            }
        }
    }

    return (eval_result_t) {
        .eval_result_kind = EVAL_ERROR,
        .err_msg = "???"
    };
}

static eval_result_t evaluate_ast(ast_t const *ast) {
    if (ast == NULL) {
        return (eval_result_t) {
            .eval_result_kind = EVAL_ERROR,
            .err_msg = "Missing AST"
        };
    }
    ast_node_t const *root = parser_get_ast_root(ast);
    if (root == NULL) {
        return (eval_result_t) {
            .eval_result_kind = EVAL_ERROR,
            .err_msg = "Missing root AST node"
        };
    }
    return evaluate_ast_node(root);
}

int main() {
    while (true) {
        char *in = read_line("crepl");
        if (in == NULL) {
            printf("Invalid input!\n");
            continue;
        }
        if (strcmp(in, "exit") == 0) {
            free(in);
            break;
        }
        lex_result_t const lex_result = lexer_tokenize(in);
        switch (lex_result.lex_result_kind) {
            case LEXER_ERROR: {
                printf("Lexer error: %s!\n", lex_result.error_msg);
                break;
            }
            case LEXER_OK: {
                token_list_t *tokens = lex_result.value;
                parse_result_t const parse_result = parser_parse(tokens);
                switch (parse_result.parse_result_kind) {
                    case PARSER_ERROR: {
                        printf("Parser error: %s!\n", parse_result.error_msg);
                        break;
                    }
                    case PARSER_OK: {
                        ast_t *ast = parse_result.value;
                        eval_result_t const eval_result = evaluate_ast(ast);
                        switch (eval_result.eval_result_kind) {
                            case EVAL_ERROR: {
                                printf("%s!\n", eval_result.err_msg);
                                break;
                            }
                            case EVAL_OK: {
                                printf("%f\n", eval_result.value);
                                break;
                            }
                        }
                        parser_destroy_ast(ast);
                        break;
                    }
                }
                token_list_destroy(tokens);
                break;
            }
        }
        free(in);
    }
    return 0;
}
