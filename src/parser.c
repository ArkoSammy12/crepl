#include "parser.h"

#include <stdlib.h>

struct ast {
    ast_node_t *root;
};

typedef enum {
    AST_NODE_ERROR,
    AST_NODE_OK
} ast_node_result_kind_t;

typedef struct {
    ast_node_result_kind_t ast_node_result_kind;
    union {
        ast_node_t *ast_node;
        char const *err_msg;
    };
} ast_node_result_t;

typedef enum {
    OPT_BIN_OP_NONE = -1,
    OPT_BIN_OP_ADD = PARSER_ADD,
    OPT_BIN_OP_SUBTRACT = PARSER_SUBTRACT,
    OPT_BIN_OP_MULTIPLY = PARSER_MULTIPLY,
    OPT_BIN_OP_DIVIDE = PARSER_DIVIDE,
    OPT_BIN_OP_MODULO = PARSER_MODULO,
    OPT_BIN_OP_POWER = PARSER_POWER
} optional_binary_operator_t;

static ast_node_result_t parse_expression(token_list_t *tokens);

static ast_node_result_t parse_term(token_list_t *tokens);

static ast_node_result_t parse_factor(token_list_t *tokens);

static void destroy_ast_node(ast_node_t *ast_node) {
    if (ast_node == NULL) {
        return;
    }

    switch (ast_node->ast_node_kind) {
        case PARSER_OPERAND: {
            break;
        }
        case PARSER_UNARY_OPERATION: {
            ast_node->unary_operation.node = NULL;
            break;
        }
        case PARSER_BINARY_OPERATION: {
            ast_node->binary_operation.left = NULL;
            ast_node->binary_operation.right = NULL;
            break;
        }
    }

    free(ast_node);
}

static void destroy_ast_nodes(ast_node_t *ast_node) {
    if (ast_node == NULL) {
        return;
    }

    switch (ast_node->ast_node_kind) {
        case PARSER_OPERAND: {
            break;
        }
        case PARSER_UNARY_OPERATION: {
            if (ast_node->unary_operation.node != NULL) {
                destroy_ast_nodes(ast_node->unary_operation.node);
            }
            break;
        }
        case PARSER_BINARY_OPERATION: {
            if (ast_node->binary_operation.left != NULL) {
                destroy_ast_nodes(ast_node->binary_operation.left);
            }
            if (ast_node->binary_operation.right != NULL) {
                destroy_ast_nodes(ast_node->binary_operation.right);
            }
            break;
        }
    }

    destroy_ast_node(ast_node);
}

static ast_node_result_t make_ast_node(ast_node_t const ast_node) {
    ast_node_t *node = calloc(1, sizeof(ast_node_t));
    if (node == NULL) {
        switch (ast_node.ast_node_kind) {
            case PARSER_OPERAND: {
                break;
            }
            case PARSER_UNARY_OPERATION: {
                destroy_ast_nodes(ast_node.unary_operation.node);
                break;
            }
            case PARSER_BINARY_OPERATION: {
                destroy_ast_nodes(ast_node.binary_operation.left);
                destroy_ast_nodes(ast_node.binary_operation.right);
                break;
            }
        }

        return (ast_node_result_t) {
            .ast_node_result_kind = AST_NODE_ERROR,
            .err_msg = "Failed to allocate AST node"
        };
    }
    *node = ast_node;
    return (ast_node_result_t) {
        .ast_node_result_kind = AST_NODE_OK,
        .ast_node = node
    };
}

parse_result_t parser_parse(token_list_t *tokens) {
    ast_node_result_t const root = parse_expression(tokens);
    switch (root.ast_node_result_kind) {
        case AST_NODE_ERROR: {
            return (parse_result_t) {
                .parse_result_kind = PARSER_ERROR,
                .error_msg = root.err_msg
            };
        }
        case AST_NODE_OK: {
            if (token_list_peek(tokens).token_kind != LEXER_EOL) {
                destroy_ast_nodes(root.ast_node);
                return (parse_result_t) {
                    .parse_result_kind = PARSER_ERROR,
                    .error_msg = "Found trailing tokens"
                };
            }

            ast_t *ast = calloc(1, sizeof(ast_t));
            if (ast == NULL) {
                destroy_ast_nodes(root.ast_node);
                return (parse_result_t) {
                    .parse_result_kind = PARSER_ERROR,
                    .error_msg = "Could not allocate AST"
                };
            }

            ast->root = root.ast_node;
            return (parse_result_t) {
                .parse_result_kind = PARSER_OK,
                .value = ast
            };
        }
    }

    return (parse_result_t) {
        .parse_result_kind = PARSER_ERROR,
        .error_msg = "Could not parser tokens"
    };
}

ast_node_t *parser_get_ast_root(ast_t const *ast) {
    if (ast == NULL) {
        return NULL;
    }
    return ast->root;
}

void parser_destroy_ast(ast_t *ast) {
    if (ast == NULL) {
        return;
    }
    if (ast->root != NULL) {
        destroy_ast_nodes(ast->root);
    }
    free(ast);
}

static ast_node_result_t parse_expression_rest(token_list_t *tokens, ast_node_t *lhs) {
    if (tokens == NULL) {
        return (ast_node_result_t) {
            .ast_node_result_kind = AST_NODE_ERROR,
            .err_msg = "No token list provided"
        };
    }

    token_t const peeked = token_list_peek(tokens);
    optional_binary_operator_t optional_binary_operator = OPT_BIN_OP_NONE;
    if (peeked.token_kind == LEXER_OPERATOR) {
        switch (peeked.operator) {
            case LEXER_PLUS: {
                optional_binary_operator = OPT_BIN_OP_ADD;
                break;
            }
            case LEXER_MINUS: {
                optional_binary_operator = OPT_BIN_OP_SUBTRACT;
                break;
            }
            default: {
                break;
            }
        }
    }

    if (optional_binary_operator == OPT_BIN_OP_NONE) {
        return (ast_node_result_t) {
            .ast_node_result_kind = AST_NODE_OK,
            .ast_node = lhs
        };
    }

    token_list_poll(tokens);
    ast_node_result_t const rhs = parse_term(tokens);

    switch (rhs.ast_node_result_kind) {
        case AST_NODE_ERROR: {
            destroy_ast_nodes(lhs);
            return rhs;
        }
        case AST_NODE_OK: {
            ast_node_result_t const new_lhs = make_ast_node((ast_node_t) {
                .ast_node_kind = PARSER_BINARY_OPERATION,
                .binary_operation = {
                    .binary_operator = (binary_operator_t) optional_binary_operator,
                    .left = lhs,
                    .right = rhs.ast_node
                }
            });
            switch (new_lhs.ast_node_result_kind) {
                case AST_NODE_ERROR: {
                    return new_lhs;
                }
                case AST_NODE_OK: {
                    return parse_expression_rest(tokens, new_lhs.ast_node);
                }
            }
        }
    }

    return (ast_node_result_t) {
        .ast_node_result_kind = AST_NODE_ERROR,
        .err_msg = "Could not parse rest of term"
    };
}

static ast_node_result_t parse_expression(token_list_t *tokens) {
    if (tokens == NULL) {
        return (ast_node_result_t) {
            .ast_node_result_kind = AST_NODE_ERROR,
            .err_msg = "No token list provided"
        };
    }

    ast_node_result_t const lhs = parse_term(tokens);
    switch (lhs.ast_node_result_kind) {
        case AST_NODE_ERROR: {
            return lhs;
        }
        case AST_NODE_OK: {
            return parse_expression_rest(tokens, lhs.ast_node);
        }
    }

    return (ast_node_result_t) {
        .ast_node_result_kind = AST_NODE_ERROR,
        .err_msg = "Could not parse expression"
    };
}

static ast_node_result_t parse_term_rest(token_list_t *tokens, ast_node_t *lhs) {
    if (tokens == NULL) {
        return (ast_node_result_t) {
            .ast_node_result_kind = AST_NODE_ERROR,
            .err_msg = "No token list provided"
        };
    }

    token_t const peeked = token_list_peek(tokens);
    optional_binary_operator_t optional_binary_operator = OPT_BIN_OP_NONE;
    if (peeked.token_kind == LEXER_OPERATOR) {
        switch (peeked.operator) {
            case LEXER_TIMES: {
                optional_binary_operator = OPT_BIN_OP_MULTIPLY;
                break;
            }
            case LEXER_DIVIDE: {
                optional_binary_operator = OPT_BIN_OP_DIVIDE;
                break;
            }
            case LEXER_MODULO: {
                optional_binary_operator = OPT_BIN_OP_MODULO;
                break;
            }
            default: {
                break;
            }
        }
    }

    if (optional_binary_operator == OPT_BIN_OP_NONE) {
        return (ast_node_result_t) {
            .ast_node_result_kind = AST_NODE_OK,
            .ast_node = lhs
        };
    }

    token_list_poll(tokens);
    ast_node_result_t const rhs = parse_factor(tokens);

    switch (rhs.ast_node_result_kind) {
        case AST_NODE_ERROR: {
            destroy_ast_nodes(lhs);
            return rhs;
        }
        case AST_NODE_OK: {
            ast_node_result_t const new_lhs = make_ast_node((ast_node_t) {
                .ast_node_kind = PARSER_BINARY_OPERATION,
                .binary_operation = {
                    .binary_operator = (binary_operator_t) optional_binary_operator,
                    .left = lhs,
                    .right = rhs.ast_node
                }
            });
            switch (new_lhs.ast_node_result_kind) {
                case AST_NODE_ERROR: {
                    return new_lhs;
                }
                case AST_NODE_OK: {
                    return parse_term_rest(tokens, new_lhs.ast_node);
                }
            }
        }
    }

    return (ast_node_result_t) {
        .ast_node_result_kind = AST_NODE_ERROR,
        .err_msg = "Could not parse rest of term"
    };
}

static ast_node_result_t parse_term(token_list_t *tokens) {
    if (tokens == NULL) {
        return (ast_node_result_t) {
            .ast_node_result_kind = AST_NODE_ERROR,
            .err_msg = "No token list provided"
        };
    }

    ast_node_result_t const lhs = parse_factor(tokens);
    switch (lhs.ast_node_result_kind) {
        case AST_NODE_ERROR: {
            return lhs;
        }
        case AST_NODE_OK: {
            return parse_term_rest(tokens, lhs.ast_node);
        }
    }

    return (ast_node_result_t) {
        .ast_node_result_kind = AST_NODE_ERROR,
        .err_msg = "Could not parse factor"
    };
}

ast_node_result_t parse_factor(token_list_t *tokens) {
    if (tokens == NULL) {
        return (ast_node_result_t) {
            .ast_node_result_kind = AST_NODE_ERROR,
            .err_msg = "No token list provided"
        };
    }

    token_t const peeked_token = token_list_peek(tokens);
    if (peeked_token.token_kind == LEXER_OPERATOR) {
        switch (peeked_token.operator) {
            case LEXER_PLUS: {
                token_list_poll(tokens);
                ast_node_result_t const node_result = parse_factor(tokens);
                switch (node_result.ast_node_result_kind) {
                    case AST_NODE_ERROR: {
                        return node_result;
                    }
                    case AST_NODE_OK: {
                        return make_ast_node((ast_node_t) {
                            .ast_node_kind = PARSER_UNARY_OPERATION,
                            .unary_operation = {
                                .unary_operator = PARSER_PLUS,
                                .node = node_result.ast_node
                            }
                        });
                    }
                }
            }
            case LEXER_MINUS: {
                token_list_poll(tokens);
                ast_node_result_t const node_result = parse_factor(tokens);
                switch (node_result.ast_node_result_kind) {
                    case AST_NODE_ERROR: {
                        return node_result;
                    }
                    case AST_NODE_OK: {
                        return make_ast_node((ast_node_t) {
                            .ast_node_kind = PARSER_UNARY_OPERATION,
                            .unary_operation = {
                                .unary_operator = PARSER_NEGATE,
                                .node = node_result.ast_node
                            }
                        });
                    }
                }
            }
            default: {
                break;
            }
        }
    }

    token_t const polled_token = token_list_poll(tokens);
    ast_node_t *lhs = NULL;
    switch (polled_token.token_kind) {
        case LEXER_NUMBER: {
            ast_node_result_t const operand_node = make_ast_node((ast_node_t) {
                .ast_node_kind = PARSER_OPERAND,
                .operand = {
                    .value = polled_token.value
                }
            });

            switch (operand_node.ast_node_result_kind) {
                case AST_NODE_ERROR: {
                    return operand_node;
                }
                case AST_NODE_OK: {
                    lhs = operand_node.ast_node;
                    break;
                }
            }
            break;
        }
        case LEXER_LEFT_PARENTHESIS: {
            ast_node_result_t const expression = parse_expression(tokens);

            switch (expression.ast_node_result_kind) {
                case AST_NODE_ERROR: {
                    return expression;
                }
                case AST_NODE_OK: {
                    if (token_list_expect(tokens, (token_t) { .token_kind = LEXER_RIGHT_PARENTHESIS })) {
                        lhs = expression.ast_node;
                    } else {
                        destroy_ast_nodes(expression.ast_node);
                        return (ast_node_result_t) {
                            .ast_node_result_kind = AST_NODE_ERROR,
                            .err_msg = "Missing closing parenthesis"
                        };
                    }
                    break;
                }
            }
            break;
        }
        case LEXER_OPERATOR: {
            return (ast_node_result_t) {
                .ast_node_result_kind = AST_NODE_ERROR,
                .err_msg = "Expected number or expression, found operator"
            };
        }
        case LEXER_RIGHT_PARENTHESIS: {
            return (ast_node_result_t) {
                .ast_node_result_kind = AST_NODE_ERROR,
                .err_msg = "Expected number or expression, found ')'"
            };
        }
        case LEXER_EOL: {
            return (ast_node_result_t) {
                .ast_node_result_kind = AST_NODE_ERROR,
                .err_msg = "Expected number or expression, found End-of-Line"
            };
        }
    }

    if (lhs == NULL) {
        return (ast_node_result_t) {
            .ast_node_result_kind = AST_NODE_ERROR,
            .err_msg = "Unable to determine lhs"
        };
    }

    token_t const peeked_next = token_list_peek(tokens);
    if (peeked_next.token_kind == LEXER_OPERATOR && peeked_next.operator == LEXER_POWER) {
        token_list_poll(tokens);

        ast_node_result_t const rhs = parse_factor(tokens);

        switch (rhs.ast_node_result_kind) {
            case AST_NODE_ERROR: {
                destroy_ast_nodes(lhs);
                return rhs;
            }
            case AST_NODE_OK: {
                return make_ast_node((ast_node_t) {
                    .ast_node_kind = PARSER_BINARY_OPERATION,
                    .binary_operation = {
                        .binary_operator = PARSER_POWER,
                        .left = lhs,
                        .right = rhs.ast_node
                    }
                });
            }
        }
    }

    return (ast_node_result_t) {
        .ast_node_result_kind = AST_NODE_OK,
        .ast_node = lhs
    };
}