/* Gera os arquivos de teste: biblioteca.bin, buscar.bin e remover.bin.
   ISBNs com 13 caracteres: prefixo fixo de 11 digitos + 2 digitos do caso de teste. */
#include <stdio.h>
#include <stddef.h>
#include "registros.h"

#define PREFIXO "97800000000"

static void gravar(const char *nome, const void *dados, size_t tam, size_t qtd) {
    FILE *f = fopen(nome, "wb");
    if (!f) {
        printf("Erro: nao foi possivel criar %s\n", nome);
        return;
    }
    fwrite(dados, tam, qtd, f);
    fclose(f);
    printf("%s criado (%u registros)\n", nome, (unsigned)qtd);
}

int main(void) {
    struct Livro livros[] = {
        {PREFIXO "03", "TiT-3",     "Autor-A-1.3", "3333"},
        {PREFIXO "02", "TiT-2",     "Autor-B",     "2222"},
        {PREFIXO "10", "TiT-1",     "Autor-A-1.3", "1111"},
        {PREFIXO "41", "Titulo-6",  "Autor-A-1.3", "6666"},
        {PREFIXO "55", "T-5",       "Autor-B",     "5555"},
        {PREFIXO "89", "T-8",       "Autor-B",     "5555"},
        {PREFIXO "11", "T-9",       "Autor-B",     "5555"},
        {PREFIXO "13", "T-10",      "Autor-B",     "5555"},
        {PREFIXO "51", "T-11",      "Autor-B",     "5555"},
        {PREFIXO "15", "T-12",      "Autor-B",     "5555"},
        {PREFIXO "06", "T-13",      "Autor-B",     "5555"},
        {PREFIXO "32", "T-4",       "Autor-B",     "5555"},
    };

    /* 33, 73 e 22 nao existem na biblioteca: servem para testar "nao encontrada" */
    struct Chave buscar[] = {
        {PREFIXO "33"}, {PREFIXO "41"}, {PREFIXO "73"},
        {PREFIXO "06"}, {PREFIXO "51"}, {PREFIXO "22"},
    };

    /* 43 e 36 nao existem: servem para testar "nao existe no arquivo" */
    struct Chave remover[] = {
        {PREFIXO "02"}, {PREFIXO "43"}, {PREFIXO "41"},
        {PREFIXO "15"}, {PREFIXO "06"}, {PREFIXO "36"},
    };

    gravar(ARQ_BIBLIOTECA, livros, sizeof livros[0], sizeof livros / sizeof livros[0]);
    gravar(ARQ_BUSCAR, buscar, sizeof buscar[0], sizeof buscar / sizeof buscar[0]);
    gravar(ARQ_REMOVER, remover, sizeof remover[0], sizeof remover / sizeof remover[0]);
    return 0;
}
