#include "token_list.h"

#include <stdlib.h>

#include "lexer.h"

typedef struct token_list_node {
    token_t token;
    struct token_list_node *next;
} token_list_node_t;

struct token_list {
    token_list_node_t *first;
};

static void token_list_destroy_node(token_list_node_t *node) {
    if (node == nullptr) {
        return;
    }
    node->next = nullptr;
    free(node);
}

static void token_list_destroy_nodes(token_list_node_t *node) {
    if (node == nullptr) {
        return;
    }
    if (node->next != nullptr) {
        token_list_destroy_nodes(node->next);
    }
    token_list_destroy_node(node);
}

token_list_t *token_list_create() {
    token_list_t *list = calloc(1, sizeof(token_list_t));
    if (list == nullptr) {
        return nullptr;
    }
    list->first = nullptr;
    return list;
}

void token_list_destroy(token_list_t *token_list) {
    if (token_list == nullptr) {
        return;
    }
    token_list_destroy_nodes(token_list->first);
    free(token_list);
}

token_t token_list_peek(token_list_t const *token_list) {
    if (token_list == nullptr || token_list->first == nullptr) {
        return (token_t) {
            .token_kind = LEXER_EOL,
        };
    }

    return token_list->first->token;
}

token_t token_list_poll(token_list_t *token_list) {
    if (token_list == nullptr || token_list->first == nullptr) {
        return (token_t) {
            .token_kind = LEXER_EOL,
        };
    }

    token_list_node_t *polled = token_list->first;
    token_t const polled_token = polled->token;

    token_list->first = polled->next;

    token_list_destroy_node(polled);

    return polled_token;
}

void token_list_offer(token_list_t *token_list, token_t const token) {
    if (token_list == nullptr) {
        return;
    }

    token_list_node_t *new = calloc(1, sizeof(token_list_node_t));
    if (new == nullptr) {
        return;
    }
    new->token = token;
    new->next = nullptr;

    token_list_node_t *last = token_list->first;
    while (last != nullptr && last->next != nullptr) {
        last = last->next;
    }

    if (last == nullptr) {
        token_list->first = new;
    } else {
        last->next = new;
    }
}

bool token_list_expect(token_list_t *token_list, const token_t expected) {
    if (token_list == nullptr) {
        return false;
    }
    token_t const polled = token_list_poll(token_list);
    switch (polled.token_kind) {
        case LEXER_NUMBER: {
            return expected.token_kind == LEXER_NUMBER;
        }
        case LEXER_OPERATOR: {
            return expected.token_kind == LEXER_OPERATOR;
        }
        case LEXER_LEFT_PARENTHESIS: {
            return expected.token_kind == LEXER_LEFT_PARENTHESIS;
        }
        case LEXER_RIGHT_PARENTHESIS: {
            return expected.token_kind == LEXER_RIGHT_PARENTHESIS;
        }
        case LEXER_EOL: {
            return expected.token_kind == LEXER_EOL;
        }
    }
    return false;
}