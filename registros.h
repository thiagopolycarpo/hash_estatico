/* Estruturas e constantes compartilhadas por hash.cpp e biblioteca.cpp */
#ifndef REGISTROS_H
#define REGISTROS_H

#define TAM_ISBN    14   /* 13 caracteres + '\0' */
#define TAM_TITULO  51   /* 50 caracteres + '\0' */
#define TAM_AUTOR   51   /* 50 caracteres + '\0' */
#define TAM_ANO      5   /* 4 caracteres + '\0' */

#define TAM_HASH    31   /* posicoes da tabela hash */
#define MAX_REG    100   /* registros carregados em memoria por arquivo */

#define VAZIO      "@@"  /* posicao nunca usada */
#define REMOVIDO   "**"  /* posicao com chave removida (continua na cadeia de colisao) */
#define RRN_NULO   -1

#define ARQ_LIVROS      "livros.bin"
#define ARQ_HASH        "hash.bin"
#define ARQ_BIBLIOTECA  "biblioteca.bin"
#define ARQ_BUSCAR      "buscar.bin"
#define ARQ_REMOVER     "remover.bin"

struct Livro {
    char isbn[TAM_ISBN];
    char titulo[TAM_TITULO];
    char autor[TAM_AUTOR];
    char ano[TAM_ANO];
};

struct Chave {
    char isbn[TAM_ISBN];
};

struct Entrada {          /* um endereco do indice hash */
    char isbn[TAM_ISBN];
    int rrn;              /* posicao do livro em livros.bin (contando a partir do primeiro registro) */
};

#endif
