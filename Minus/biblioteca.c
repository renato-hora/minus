#include <stdlib.h>
#include <string.h>
#include "biblioteca.h"

char *dup_str(const char *str) {
    if (!str) return NULL;
    size_t tamanho = strlen(str) + 1;
    char *copia = (char *) malloc(tamanho);
    if (!copia) return NULL;
    memcpy(copia, str, tamanho);
    return copia;
}
