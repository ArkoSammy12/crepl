#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#include "lexer.h"

static char *read_line(char *prompt) {
    if (prompt != nullptr) {
        printf("%s", prompt);
    }
    printf(">");
    size_t capacity = 10;
    size_t length = 0;
    char *buff = calloc(capacity, sizeof(char));
    if (buff == nullptr) {
        return nullptr;
    }
    for (int c = getchar(); c != '\n' && c != EOF; c = getchar()) {
         if (length >= capacity - 1) {
             capacity *= 2;
             char *temp = realloc(buff, capacity);
             if (temp == nullptr) {
                 free(buff);
                 return nullptr;
             }
             buff = temp;
         }
        buff[length++] = (char) c;
    }
    buff[length] = 0;
    return buff;
}

int main() {
    while (true) {
        char *in = read_line("crepl");
        if (in == nullptr) {
            free(in);
            continue;
        }
        if (strcmp(in, "exit") == 0) {
            free(in);
            break;
        }
        lex_result_t const lex_result = lexer_tokenize(in);
        switch (lex_result.lex_result_kind) {
            case ERROR: {
                printf("Lexer error: %s!\n", lex_result.error_msg);
                break;
            }
            case OK: {
                token_list_t *tokens = lex_result.value;
                token_list_destroy(tokens);
                break;
            }
        }

        free(in);
    }
    return 0;
}
