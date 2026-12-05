#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "experiment_common.h"
#include "../tad/Sort.h"
#include "../tad/Search.h"
#include "../tad/Hash.h"

#define REPETITIONS 5
#define QUERY_COUNT 1000      /* metade presentes, metade ausentes */
#define QUERY_ROUNDS 50       /* o lote e repetido para o tempo nao ficar perto da resolucao do relogio */
#define PREP_ROUNDS 20        /* preparacao (ordenar / construir hash) repetida e tempo medio */
#define HASH_ALPHA 0.50

/* ---- ADAPTADORES: ajuste aqui se os nomes da sua biblioteca forem diferentes ---- */
#define PREP_SORT_KEY SORT_BY_ID                 /* chave de ordenacao por identificador (pre-condicao da binaria/interpolacao) */
#define PREP_SORT(arr, n, stats) heap_sort((arr), (n), PREP_SORT_KEY, (stats))
/* --------------------------------------------------------------------------------- */

enum { ALG_LINEAR = 0, ALG_BINARY = 1, ALG_INTERPOLATION = 2, ALG_HASH = 3, ALG_COUNT = 4 };
enum { DIST_REGULAR = 0, DIST_CLUSTERED = 1, DIST_COUNT = 2 };

static const char *algorithm_names[] = {"linear", "binary", "interpolation", "hash"};
static const char *distribution_names[] = {"regular", "clustered"};

static volatile unsigned long long sink;   /* consome os resultados cronometrados */

static int compare_int(const void *a, const void *b) {
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

static void shuffle_movies(Movie arr[], size_t n) {
    for (size_t i = n; i > 1; i--) {
        size_t j = (size_t)rand() % i;
        Movie temp = arr[i - 1];
        arr[i - 1] = arr[j];
        arr[j] = temp;
    }
}

/* regular: progressao aritmetica (passo 5), espacamento uniforme.
 * clustered: 8 aglomerados de ids consecutivos (passo 2) separados por lacunas de 1.000.000. */
static Movie *generate_movies(size_t n, int dist) {
    Movie *arr = malloc(n * sizeof(Movie));
    if (!arr) return NULL;
    for (size_t i = 0; i < n; i++) {
        arr[i] = (Movie){0};
        if (dist == DIST_REGULAR) arr[i].id = 100 + 5 * (int)i;
        else arr[i].id = (int)(i % 8) * 1000000 + (int)(i / 8) * 2 + 1;
    }
    shuffle_movies(arr, n);   /* colecao principal em ordem arbitraria */
    return arr;
}

/* Metade das consultas usa ids presentes; a outra metade, ids ausentes sorteados DENTRO da faixa
 * [min, max + 10%] (nas lacunas, para a distribuicao aglomerada). 'ref' e o vetor de ids ordenado,
 * usado so para validar ausencia (bsearch = referencia, fora dos metodos avaliados). */
static void generate_queries(int queries[], const int ref[], size_t n) {
    long lo = ref[0], hi = ref[n - 1];
    long upper = hi + (hi - lo) / 10 + 1;
    for (size_t i = 0; i < QUERY_COUNT / 2; i++) {
        long v;
        queries[i] = ref[(size_t)rand() % n];
        do v = rand_range(lo, upper);
        while (bsearch(&(int){(int)v}, ref, n, sizeof(int), compare_int) != NULL);
        queries[QUERY_COUNT / 2 + i] = (int)v;
    }
    shuffle_ints(queries, QUERY_COUNT);
}

static int is_present(const int ref[], size_t n, int id) {
    return bsearch(&id, ref, n, sizeof(int), compare_int) != NULL;
}

/* Devolve o id do registro encontrado (>= 0) ou -1. O resultado e comparado pelo REGISTRO
 * devolvido, nao pela posicao, pois cada metodo opera sobre um vetor diferente. */
static long find_id(int alg, const Movie *unsorted, const Movie *sorted, size_t n,
                    HashTable *table, int key, SearchStats *stats) {
    ptrdiff_t r;
    if (alg == ALG_LINEAR) { r = linear_search(unsorted, n, key, stats); return r < 0 ? -1 : unsorted[r].id; }
    if (alg == ALG_BINARY) { r = binary_search(sorted, n, key, stats); return r < 0 ? -1 : sorted[r].id; }
    if (alg == ALG_INTERPOLATION) { r = interpolation_search(sorted, n, key, stats); return r < 0 ? -1 : sorted[r].id; }
    r = (ptrdiff_t)hash_search(table, key);   /* indice na colecao principal */
    return r < 0 ? -1 : unsorted[r].id;
}

static int now(struct timespec *t) {
    if (clock_gettime(CLOCK_MONOTONIC, t) != 0) { perror("clock_gettime"); return 1; }
    return 0;
}

int main(void) {
    const size_t sizes[] = {500, 2000, 8000};
    FILE *file;

    if (write_metadata("results/search_meta.txt", "busca",
            "tamanhos: 500, 2000, 8000; repeticoes: 5; 1000 consultas por lote (500 presentes + 500 ausentes), MESMA sequencia para todos os metodos\n"
            "distribuicoes de ids: regular (100+5*i) e clustered (8 aglomerados de ids consecutivos separados por lacunas de 1.000.000); ausentes sorteados na faixa [min, max+10%]\n"
            "metodos: linear (colecao desordenada), binary e interpolation (copia ordenada por id), hash (alpha=0.50, indice na colecao principal)\n"
            "comparacoes: comparacoes entre chaves de cada familia, contadas pela biblioteca; contadores zerados a cada execucao\n"
            "prep_seconds: tempo medio de PREPARAR o indice (ordenar copia por id com heapsort / construir a tabela hash) em 20 repeticoes; linear = 0. E tambem o custo de RECONSTRUIR o indice apos uma atualizacao\n"
            "query_batch_seconds: tempo medio de UM lote de 1000 consultas em 50 lotes consecutivos, indices ja preparados\n"
            "validacao: cada consulta e conferida pelo registro devolvido (id) contra a ausencia/presenca de referencia; correct=1 se todas concordam\n") != 0)
        return 1;

    file = fopen("results/search_results.csv", "w");
    if (!file) {
        perror("Could not open results/search_results.csv");
        return 1;
    }

    fprintf(file, "algorithm,distribution,size,repetition,seed,queries,found,expected_found,comparisons,average_comparisons,prep_rounds,prep_seconds,query_rounds,query_batch_seconds,correct\n");

    for (int dist = 0; dist < DIST_COUNT; dist++) {
        for (size_t s = 0; s < sizeof(sizes) / sizeof(sizes[0]); s++) {
            size_t n = sizes[s];

            for (int rep = 1; rep <= REPETITIONS; rep++) {
                unsigned int seed = (unsigned int)(2000 + dist * 1000 + s * 100 + rep);
                srand(seed);

                Movie *unsorted = generate_movies(n, dist);
                Movie *sorted = malloc(n * sizeof(Movie));
                int *ref = malloc(n * sizeof(int));
                int queries[QUERY_COUNT];
                int expected[QUERY_COUNT];

                if (!unsorted || !sorted || !ref) {
                    fprintf(stderr, "Memory allocation failed.\n");
                    free(unsorted); free(sorted); free(ref);
                    fclose(file);
                    return 1;
                }

                for (size_t i = 0; i < n; i++) ref[i] = unsorted[i].id;
                qsort(ref, n, sizeof(int), compare_int);               /* referencia de validacao */
                generate_queries(queries, ref, n);
                size_t expected_found = 0;
                for (int q = 0; q < QUERY_COUNT; q++) {
                    expected[q] = is_present(ref, n, queries[q]);
                    expected_found += (size_t)expected[q];
                }

                /* ---- preparacao do vetor ordenado por id (heapsort proprio), tempo medio ---- */
                double sort_prep = 0.0;
                for (int r = 0; r < PREP_ROUNDS; r++) {
                    SortStats ss = {0};
                    struct timespec t0, t1;
                    for (size_t i = 0; i < n; i++) sorted[i] = unsorted[i];
                    if (now(&t0)) return 1;
                    PREP_SORT(sorted, n, &ss);
                    if (now(&t1)) return 1;
                    sort_prep += elapsed_time(t0, t1);
                }
                sort_prep /= PREP_ROUNDS;
                for (size_t i = 0; i < n; i++)
                    if (sorted[i].id != ref[i]) { fprintf(stderr, "Vetor ordenado por id incorreto.\n"); return 1; }

                /* ---- preparacao da tabela hash (insercoes de todos os registros), tempo medio ---- */
                Catalog catalog = {unsorted, n, n};
                HashTable table = {0};
                double hash_prep = 0.0;
                for (int r = 0; r < PREP_ROUNDS; r++) {
                    HashTable tmp = {0};
                    struct timespec t0, t1;
                    if (now(&t0)) return 1;
                    HashStatus st = hash_build(&tmp, &catalog, HASH_ALPHA);
                    if (now(&t1)) return 1;
                    if (st != HASH_OK) { fprintf(stderr, "Could not build hash table.\n"); hash_destroy(&tmp); return 1; }
                    hash_prep += elapsed_time(t0, t1);
                    hash_destroy(&tmp);
                }
                hash_prep /= PREP_ROUNDS;
                if (hash_build(&table, &catalog, HASH_ALPHA) != HASH_OK) {
                    fprintf(stderr, "Could not build hash table.\n");
                    hash_destroy(&table);
                    return 1;
                }

                for (int alg = 0; alg < ALG_COUNT; alg++) {
                    SearchStats stats = {0};
                    size_t found = 0;
                    int correct = 1;
                    struct timespec t0, t1;

                    /* passada de verificacao + contagem de comparacoes (nao cronometrada) */
                    hash_reset_stats(&table);
                    for (int q = 0; q < QUERY_COUNT; q++) {
                        long id = find_id(alg, unsorted, sorted, n, &table, queries[q], &stats);
                        if (id >= 0) found++;
                        if (expected[q] ? id != queries[q] : id != -1) correct = 0;
                    }
                    unsigned long long comparisons = alg == ALG_HASH ? table.comparisons : stats.comparisons;

                    /* lotes cronometrados, com indices ja preparados */
                    unsigned long long acc = 0;
                    SearchStats scratch_stats = {0};
                    if (now(&t0)) return 1;
                    for (int round = 0; round < QUERY_ROUNDS; round++)
                        for (int q = 0; q < QUERY_COUNT; q++)
                            acc += (unsigned long long)(find_id(alg, unsorted, sorted, n, &table, queries[q], &scratch_stats) + 1);
                    if (now(&t1)) return 1;
                    sink += acc;

                    double prep = alg == ALG_LINEAR ? 0.0
                                : alg == ALG_HASH ? hash_prep : sort_prep;

                    fprintf(file, "%s,%s,%zu,%d,%u,%d,%zu,%zu,%llu,%.3f,%d,%.9f,%d,%.9f,%d\n",
                            algorithm_names[alg], distribution_names[dist], n, rep, seed,
                            QUERY_COUNT, found, expected_found, comparisons,
                            (double)comparisons / QUERY_COUNT,
                            alg == ALG_LINEAR ? 0 : PREP_ROUNDS, prep,
                            QUERY_ROUNDS, elapsed_time(t0, t1) / QUERY_ROUNDS,
                            correct && found == expected_found);
                }

                hash_destroy(&table);
                free(unsorted); free(sorted); free(ref);
            }
        }
    }

    fclose(file);
    printf("Search experiments completed.\n");
    return 0;
}
