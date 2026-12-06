#include "lexer.h"

#include <ctype.h>
#include <stdlib.h>

lex_result_t lexer_tokenize(char const *line) {
    token_list_t *tokens = token_list_create();
    if (tokens == nullptr) {
        return (lex_result_t) {
            .lex_result_kind = ERROR,
            .error_msg = "Failed to create token list"
        };
    }
    for (int i = 0; line[i] != 0; i++) {
        char const c = line[i];
        if (c >= '0' && c <= '9') {
            size_t num_capacity = 5;
            size_t num_length = 0;
            char *num = calloc(num_capacity, sizeof(char));
            if (num == nullptr) {
                return (lex_result_t) {
                    .lex_result_kind = ERROR,
                    .error_msg = "Failed to allocate number token"
                };
            }
            num[0] = c;
            num_length++;

            bool dot = false;
            while (line[i + 1] != 0) {
                char const next = line[i + 1];
                bool add_next = false;
                if (next >= '0' && next <= '9') {
                    add_next = true;
                } else if (next == '.' && !dot) {
                    dot = true;
                    add_next = true;
                }

                if (!add_next) {
                    break;
                }

                i++;
                if (num_length >= num_capacity - 1) {
                    num_capacity *= 2;
                    char *temp = realloc(num, num_capacity);
                    if (temp == nullptr) {
                        free(num);
                        token_list_destroy(tokens);
                        return (lex_result_t) {
                            .lex_result_kind = ERROR,
                            .error_msg = "Failed to re-allocate number token"
                        };
                    }
                    num = temp;
                }
                num[num_length++] = next;
            }
            num[num_length] = 0;

            char *trailing;
            double const value = strtod(num, &trailing);
            if (value == 0.0) {
                free(num);
                token_list_destroy(tokens);
                return (lex_result_t) {
                    .lex_result_kind = ERROR,
                    .error_msg = "Invalid number token"
                };
            }
            token_list_offer(tokens, (token_t) {
                .token_kind = NUMBER,
                .value = value
            });
            free(num);
        } else {
            switch (c) {
                case '-': {
                    token_list_offer(tokens, (token_t) {
                        .token_kind = OPERATOR,
                        .operator = MINUS
                    });
                    break;
                }
                case '+': {
                    token_list_offer(tokens, (token_t) {
                        .token_kind = OPERATOR,
                        .operator = PLUS
                    });
                    break;
                }
                case '*': {
                    token_list_offer(tokens, (token_t) {
                        .token_kind = OPERATOR,
                        .operator = TIMES
                    });
                    break;
                }
                case '/': {
                    token_list_offer(tokens, (token_t) {
                        .token_kind = OPERATOR,
                        .operator = DIVIDE
                    });
                    break;
                }
                case '%': {
                    token_list_offer(tokens, (token_t) {
                        .token_kind = OPERATOR,
                        .operator = MODULO
                    });
                    break;
                }
                case '^': {
                    token_list_offer(tokens, (token_t) {
                        .token_kind = OPERATOR,
                        .operator = POWER
                    });
                    break;
                }
                case '(': {
                    token_list_offer(tokens, (token_t) {
                        .token_kind = LEFT_PARENTHESIS,
                    });
                    break;
                }
                case ')': {
                    token_list_offer(tokens, (token_t) {
                        .token_kind = RIGHT_PARENTHESIS,
                    });
                    break;
                }
                default: {
                    if (!isspace(c)) {
                        token_list_destroy(tokens);
                        return (lex_result_t) {
                            .lex_result_kind = ERROR,
                            .error_msg = "Invalid token"
                        };
                    }
                }
            }
        }
    }
    return (lex_result_t) {
        .lex_result_kind = OK,
        .value = tokens
    };
}