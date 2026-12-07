#ifndef CREPL_TOKEN_LIST_H
#define CREPL_TOKEN_LIST_H

#include <stdbool.h>

typedef struct token_list token_list_t;

typedef struct token token_t;

token_list_t *token_list_create();

void token_list_destroy(token_list_t *token_list);

token_t token_list_peek(token_list_t const *token_list);

token_t token_list_poll(token_list_t *token_list);

void token_list_offer(token_list_t *token_list, token_t token);

bool token_list_expect(token_list_t *token_list, token_t expected);

#endif //CREPL_TOKEN_LIST_H