/* Desenvolvido por Bruno Domene e Thiago Polycarpo */

/*
 * Gerenciamento de livros de uma biblioteca com indice hash estatico.
 *  - livros.bin: cabecalho com 3 contadores (insercao, remocao, busca) seguido dos registros
 *  - hash.bin:   tabela de 31 posicoes (ISBN + RRN), colisao por overflow progressivo
 * Os arquivos de entrada (biblioteca.bin, buscar.bin, remover.bin) sao gerados por biblioteca.cpp.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "registros.h"

#ifdef _WIN32
#define LIMPAR() system("cls")
#else
#define LIMPAR() system("clear")
#endif

/* Posicoes dos contadores no inicio de livros.bin */
#define OFF_INSERIR 0
#define OFF_REMOVER ((long)sizeof(int))
#define OFF_BUSCAR  ((long)(2 * sizeof(int)))
#define CABECALHO   ((long)(3 * sizeof(int)))

/* Dados carregados em memoria pela opcao 4 */
static struct Livro cadastro[MAX_REG];
static struct Chave lista_busca[MAX_REG];
static struct Chave lista_remocao[MAX_REG];
static int total_cadastro = 0, total_busca = 0, total_remocao = 0;

/* ---------- utilidades ---------- */

static void limpar_entrada(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

static void pausar(void) {
    printf("\nPressione Enter para continuar...");
    fflush(stdout);
    limpar_entrada();
}

static FILE *abrir(const char *nome, const char *modo) {
    FILE *f = fopen(nome, modo);
    if (!f) printf("\nErro: nao foi possivel abrir %s\n", nome);
    return f;
}

/* Metodo da divisao: soma dos digitos do ISBN (como inteiro) mod 31 */
static int divisao_inteira(const char chave[]) {
    unsigned long long n = 0;
    const char *p;
    for (p = chave; *p; p++)
        if (*p >= '0' && *p <= '9') n = n * 10 + (unsigned long long)(*p - '0');
    return (int)(n % TAM_HASH);
}

/* Cria livros.bin e hash.bin somente se ainda nao existirem */
static int garantir_arquivos(void) {
    FILE *f = fopen(ARQ_LIVROS, "rb");
    if (f) fclose(f);
    else {
        int cont[3] = {0, 0, 0};
        f = abrir(ARQ_LIVROS, "wb");
        if (!f) return 0;
        fwrite(cont, sizeof(int), 3, f);
        fclose(f);
    }

    f = fopen(ARQ_HASH, "rb");
    if (f) fclose(f);
    else {
        struct Entrada e;
        int i;
        f = abrir(ARQ_HASH, "wb");
        if (!f) return 0;
        for (i = 0; i < TAM_HASH; i++) {
            strcpy(e.isbn, VAZIO);
            e.rrn = RRN_NULO;
            fwrite(&e, sizeof(struct Entrada), 1, f);
        }
        fclose(f);
    }
    return 1;
}

static int ler_entrada(FILE *h, int pos, struct Entrada *e) {
    fseek(h, (long)pos * (long)sizeof(struct Entrada), SEEK_SET);
    return fread(e, sizeof(struct Entrada), 1, h) == 1;
}

static void gravar_entrada(FILE *h, int pos, const struct Entrada *e) {
    fseek(h, (long)pos * (long)sizeof(struct Entrada), SEEK_SET);
    fwrite(e, sizeof(struct Entrada), 1, h);
}

static int ler_contador(FILE *lv, long off) {
    int v = 0;
    fseek(lv, off, SEEK_SET);
    fread(&v, sizeof(int), 1, lv);
    return v;
}

static void gravar_contador(FILE *lv, long off, int v) {
    fseek(lv, off, SEEK_SET);
    fwrite(&v, sizeof(int), 1, lv);
}

/* Procura a chave seguindo a sequencia de overflow progressivo.
 * Devolve 1 se achou (preenche endereco, rrn e acessos) ou 0 se nao existe.
 * Uma posicao REMOVIDA nao encerra a busca; so uma posicao VAZIA encerra. */
static int localizar(FILE *h, const char chave[], int *endereco, int *rrn, int *acessos) {
    int home = divisao_inteira(chave), i;
    struct Entrada e;

    *acessos = 0;
    for (i = 0; i < TAM_HASH; i++) {
        int pos = (home + i) % TAM_HASH;
        (*acessos)++;
        if (!ler_entrada(h, pos, &e)) return 0;
        if (strcmp(e.isbn, VAZIO) == 0) return 0;
        if (strcmp(e.isbn, chave) == 0) {
            *endereco = pos;
            *rrn = e.rrn;
            return 1;
        }
    }
    return 0;
}

/* Procura a primeira posicao livre (vazia ou removida) a partir do endereco home.
 * Imprime "Colisao" e "Tentativa N" para cada posicao ocupada encontrada. */
static int procurar_vaga(FILE *h, const char chave[]) {
    int home = divisao_inteira(chave), i, tentativa = 0;
    struct Entrada e;

    for (i = 0; i < TAM_HASH; i++) {
        int pos = (home + i) % TAM_HASH;
        if (!ler_entrada(h, pos, &e)) return -1;
        if (strcmp(e.isbn, VAZIO) == 0 || strcmp(e.isbn, REMOVIDO) == 0) return pos;
        printf("\nColisao");
        printf("\nTentativa %d", ++tentativa);
    }
    return -1;
}

/* ---------- carga de arquivos (opcao 4) ---------- */

static int carregar_chaves(const char *nome, struct Chave *lista) {
    FILE *f = fopen(nome, "rb");
    int n = 0;
    if (!f) {
        printf("\nArquivo %s nao encontrado\n", nome);
        return 0;
    }
    while (n < MAX_REG && fread(&lista[n], sizeof(struct Chave), 1, f) == 1) n++;
    fclose(f);
    return n;
}

static int carregar_livros(void) {
    FILE *f = fopen(ARQ_BIBLIOTECA, "rb");
    int n = 0;
    if (!f) {
        printf("\nArquivo %s nao encontrado\n", ARQ_BIBLIOTECA);
        return 0;
    }
    while (n < MAX_REG && fread(&cadastro[n], sizeof(struct Livro), 1, f) == 1) n++;
    fclose(f);
    return n;
}

static void carregar_arquivos(void) {
    LIMPAR();
    total_cadastro = carregar_livros();
    total_busca = carregar_chaves(ARQ_BUSCAR, lista_busca);
    total_remocao = carregar_chaves(ARQ_REMOVER, lista_remocao);
    printf("\nRegistros carregados: %d livros, %d buscas, %d remocoes\n",
           total_cadastro, total_busca, total_remocao);
    printf("\nArquivos Carregados\n");
    pausar();
}

/* ---------- operacoes ---------- */

static void inserir(void) {
    FILE *lv, *h;
    struct Livro *l;
    struct Entrada e;
    int cont, pos, endereco, rrn, acessos;

    LIMPAR();
    if (total_cadastro == 0) {
        printf("\nCarregue os arquivos (opcao 4) antes de inserir.\n");
        pausar();
        return;
    }
    lv = abrir(ARQ_LIVROS, "r+b");
    h = abrir(ARQ_HASH, "r+b");
    if (!lv || !h) {
        if (lv) fclose(lv);
        if (h) fclose(h);
        pausar();
        return;
    }

    cont = ler_contador(lv, OFF_INSERIR);
    printf("\nContador insercao: %d\n", cont);

    if (cont >= total_cadastro) {
        printf("\nNao ha mais livros a serem inseridos\n");
    } else {
        l = &cadastro[cont];
        printf("\nEndereco %d", divisao_inteira(l->isbn));

        if (localizar(h, l->isbn, &endereco, &rrn, &acessos)) {
            printf("\nChave %s ja existe no arquivo, nao foi inserida\n", l->isbn);
        } else if ((pos = procurar_vaga(h, l->isbn)) < 0) {
            printf("\nNao ha mais espaco para insercao na tabela hash\n");
        } else {
            /* registro primeiro, depois o indice, por ultimo o contador */
            fseek(lv, 0, SEEK_END);
            rrn = (int)(((long)ftell(lv) - CABECALHO) / (long)sizeof(struct Livro));
            fwrite(l, sizeof(struct Livro), 1, lv);

            strcpy(e.isbn, l->isbn);
            e.rrn = rrn;
            gravar_entrada(h, pos, &e);
            printf("\nChave %s inserida com sucesso\n", l->isbn);
        }
        gravar_contador(lv, OFF_INSERIR, cont + 1);
    }

    fclose(lv);
    fclose(h);
    pausar();
}

static void remover(void) {
    FILE *lv, *h;
    struct Entrada e;
    const char *chave;
    int cont, endereco, rrn, acessos;

    LIMPAR();
    if (total_remocao == 0) {
        printf("\nCarregue os arquivos (opcao 4) antes de remover.\n");
        pausar();
        return;
    }
    lv = abrir(ARQ_LIVROS, "r+b");
    h = abrir(ARQ_HASH, "r+b");
    if (!lv || !h) {
        if (lv) fclose(lv);
        if (h) fclose(h);
        pausar();
        return;
    }

    cont = ler_contador(lv, OFF_REMOVER);
    printf("\nContador remocao: %d\n", cont);

    if (cont >= total_remocao) {
        printf("\nNao ha mais livros a serem removidos\n");
    } else {
        chave = lista_remocao[cont].isbn;
        if (localizar(h, chave, &endereco, &rrn, &acessos)) {
            /* so o indice muda: o registro continua em livros.bin */
            strcpy(e.isbn, REMOVIDO);
            e.rrn = RRN_NULO;
            gravar_entrada(h, endereco, &e);
            printf("\nChave %s excluida\n", chave);
        } else {
            printf("\nChave %s nao existe no arquivo\n", chave);
        }
        gravar_contador(lv, OFF_REMOVER, cont + 1);
    }

    fclose(lv);
    fclose(h);
    pausar();
}

static void buscar(void) {
    FILE *lv, *h;
    struct Livro l;
    const char *chave;
    int cont, endereco, rrn, acessos;

    LIMPAR();
    if (total_busca == 0) {
        printf("\nCarregue os arquivos (opcao 4) antes de buscar.\n");
        pausar();
        return;
    }
    lv = abrir(ARQ_LIVROS, "r+b");
    h = abrir(ARQ_HASH, "rb");
    if (!lv || !h) {
        if (lv) fclose(lv);
        if (h) fclose(h);
        pausar();
        return;
    }

    cont = ler_contador(lv, OFF_BUSCAR);
    printf("\nContador busca: %d\n", cont);

    if (cont >= total_busca) {
        printf("\nNao ha mais livros a serem buscados\n");
    } else {
        chave = lista_busca[cont].isbn;
        if (localizar(h, chave, &endereco, &rrn, &acessos)) {
            fseek(lv, CABECALHO + (long)rrn * (long)sizeof(struct Livro), SEEK_SET);
            if (fread(&l, sizeof(struct Livro), 1, lv) == 1) {
                printf("\nChave %s encontrada, endereco %d, %d %s\n",
                       chave, endereco, acessos, acessos == 1 ? "acesso" : "acessos");
                printf("ISBN: %s\nTitulo: %s\nAutor: %s\nAno: %s\n",
                       l.isbn, l.titulo, l.autor, l.ano);
            }
        } else {
            printf("\nChave %s nao encontrada\n", chave);
        }
        gravar_contador(lv, OFF_BUSCAR, cont + 1);
    }

    fclose(lv);
    fclose(h);
    pausar();
}

/* ---------- menu ---------- */

int main(void) {
    int opcao = 0, sair = 0;

    if (!garantir_arquivos()) {
        printf("Erro ao preparar os arquivos.\n");
        return 1;
    }

    do {
        LIMPAR();
        printf("\n        Menu");
        printf("\n1 - Inserir");
        printf("\n2 - Remover");
        printf("\n3 - Buscar");
        printf("\n4 - Carregar Arquivos");
        printf("\n5 - Sair ");
        printf("\nOpcao: ");

        if (scanf("%d", &opcao) != 1) {
            if (feof(stdin)) break;
            opcao = 0;
        }
        limpar_entrada();

        switch (opcao) {
            case 1: inserir(); break;
            case 2: remover(); break;
            case 3: buscar(); break;
            case 4: carregar_arquivos(); break;
            case 5: sair = 1; break;
            default:
                printf("\nOpcao invalida!");
                pausar();
                break;
        }
    } while (!sair);

    return 0;
}
