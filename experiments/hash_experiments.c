#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "experiment_common.h"
#include "../tad/Hash.h"

#define REPETITIONS 5
#define QUERY_COUNT 1000          /* metade presentes, metade ausentes */
#define QUERY_ROUNDS 50
#define BUILD_ROUNDS 20
#define REMOVE_PERCENT 10         /* % dos registros removidos antes da fase "after_removal" */

/* ---- ADAPTADORES: ajuste aqui se os nomes da sua biblioteca forem diferentes ---- */
#define HASH_TABLE_CAPACITY(t) ((size_t)(t).capacity)   /* M = numero de posicoes/listas da tabela */
/* hash_remove(HashTable *, int id) deve devolver HASH_OK quando removeu a chave */
/* --------------------------------------------------------------------------------- */

enum { DIST_REGULAR = 0, DIST_RANDOM = 1, DIST_CLUSTERED = 2, DIST_FORCED = 3, DIST_COUNT = 4 };
static const char *distribution_names[] = {"regular", "random_sparse", "clustered", "forced_collision"};

static volatile unsigned long long sink;

static int compare_int(const void *a, const void *b) {
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

static int now(struct timespec *t) {
    if (clock_gettime(CLOCK_MONOTONIC, t) != 0) { perror("clock_gettime"); return 1; }
    return 0;
}

/* regular: ids consecutivos 1..n (quase sem colisoes para "id mod M": caso de referencia otimista).
 * random_sparse: ids unicos sorteados em [1, 100*n] (lacunas irregulares; exibe o efeito do fator de carga).
 * clustered: 8 aglomerados de ids consecutivos (passo 2) separados por lacunas de 1.000.000.
 * forced_collision: ids multiplos da capacidade M (id = (i+1)*M), que colidem na mesma posicao
 *   inicial para a funcao hash "id mod M" => caso deliberado de colisao (pior caso). */
static int assign_ids(Movie arr[], size_t n, int dist, size_t capacity) {
    unsigned char *used = NULL;
    if (dist == DIST_RANDOM) {
        used = calloc(100 * n + 2, 1);
        if (!used) return 1;
    }
    for (size_t i = 0; i < n; i++) {
        arr[i] = (Movie){0};
        if (dist == DIST_REGULAR) arr[i].id = (int)i + 1;
        else if (dist == DIST_RANDOM) {
            long v;
            do v = rand_range(1, (long)(100 * n)); while (used[v]);
            used[v] = 1;
            arr[i].id = (int)v;
        }
        else if (dist == DIST_CLUSTERED) arr[i].id = (int)(i % 8) * 1000000 + (int)(i / 8) * 2 + 1;
        else arr[i].id = (int)((i + 1) * capacity);
    }
    free(used);
    return 0;
}

static int movie_index_of(const Movie *movies, size_t n, int id) {   /* referencia de validacao */
    for (size_t i = 0; i < n; i++) if (movies[i].id == id) return (int)i;
    return -1;
}

typedef struct {
    size_t found, expected_found;
    unsigned long long comparisons, steps, comp_present, comp_absent;
    int correct;
} QueryResult;

/* Passada nao cronometrada: confere cada consulta pelo registro devolvido e separa o custo de
 * consultas com chave presente e ausente (diferenca entre contadores antes/depois de cada consulta). */
static QueryResult verify_queries(HashTable *table, const Movie *movies, size_t n,
                                  const int queries[], const unsigned char removed[]) {
    QueryResult res = {0};
    size_t present_q = 0, absent_q = 0;
    res.correct = 1;
    hash_reset_stats(table);
    for (int q = 0; q < QUERY_COUNT; q++) {
        int idx_ref = movie_index_of(movies, n, queries[q]);
        int should_find = idx_ref >= 0 && !removed[idx_ref];
        unsigned long long c0 = table->comparisons;
        ptrdiff_t r = (ptrdiff_t)hash_search(table, queries[q]);
        unsigned long long delta = table->comparisons - c0;
        int ok = should_find ? (r >= 0 && movies[r].id == queries[q]) : (r < 0);
        if (!ok) res.correct = 0;
        if (r >= 0) res.found++;
        if (should_find) { res.expected_found++; res.comp_present += delta; present_q++; }
        else { res.comp_absent += delta; absent_q++; }
    }
    res.comparisons = table->comparisons;
    res.steps = table->steps;
    /* guarda medias em comp_present/comp_absent como totais; divisao feita na impressao */
    (void)present_q; (void)absent_q;
    return res;
}

static double timed_queries(HashTable *table, const int queries[]) {
    struct timespec t0, t1;
    unsigned long long acc = 0;
    if (now(&t0)) return -1.0;
    for (int round = 0; round < QUERY_ROUNDS; round++)
        for (int q = 0; q < QUERY_COUNT; q++)
            acc += (unsigned long long)(hash_search(table, queries[q]) + 2);
    if (now(&t1)) return -1.0;
    sink += acc;
    return elapsed_time(t0, t1) / QUERY_ROUNDS;
}

int main(void) {
    const size_t sizes[] = {500, 2000, 8000};
    const double load_factors[] = {0.25, 0.50, 0.75};
    FILE *file;

    if (write_metadata("results/hash_meta.txt", "hash",
            "tamanhos: 500, 2000, 8000; fatores de carga ALVO: 0.25, 0.50, 0.75 (a capacidade M vem de hash_build; a carga REAL = N/M esta em actual_load_factor); repeticoes: 5\n"
            "distribuicoes de ids: regular (1..n), random_sparse (ids unicos sorteados em [1,100n]), clustered (8 aglomerados com lacunas de 1.000.000), forced_collision (ids multiplos de M => mesma posicao inicial se a funcao hash for id mod M)\n"
            "consultas: 1000 por lote (500 ids presentes + 500 ausentes), mesma sequencia nos tres fatores de carga de uma mesma repeticao/tamanho/distribuicao\n"
            "fases: initial (tabela cheia) e after_removal (10% dos registros removidos com hash_remove; as consultas sao repetidas e devem recusar as chaves removidas e achar as demais)\n"
            "collisions: contador da biblioteca durante a construcao (definicao: insercao cuja posicao inicial ja esta ocupada); comparisons = comparacoes entre chaves; steps = posicoes/nos percorridos (sondagens)\n"
            "average_comparisons: comparacoes por consulta; avg_comp_present / avg_comp_absent separam chave presente de ausente\n"
            "build_seconds: tempo medio de construir a tabela (20 repeticoes); query_batch_seconds: tempo medio de UM lote de 1000 consultas em 50 lotes; remove_seconds: tempo total das remocoes\n"
            "validacao: correct=1 se todas as consultas retornam o registro correto (ou ausencia correta) segundo a referencia\n"
            "build_ok=0: a tabela nao pode ser construida naquele nivel (ex.: sondagem quadratica nao encontra posicao livre); nesse caso as demais colunas ficam em zero\n") != 0)
        return 1;

    file = fopen("results/hash_results.csv", "w");
    if (!file) {
        perror("Could not open results/hash_results.csv");
        return 1;
    }

    fprintf(file, "distribution,size,target_load_factor,repetition,seed,phase,capacity,active,actual_load_factor,build_ok,"
                  "build_rounds,build_seconds,build_collisions,build_comparisons,build_steps,"
                  "queries,found,expected_found,comparisons,steps,average_comparisons,avg_comp_present,avg_comp_absent,"
                  "query_rounds,query_batch_seconds,removed,remove_seconds,correct\n");

    for (int dist = 0; dist < DIST_COUNT; dist++) {
        for (size_t s = 0; s < sizeof(sizes) / sizeof(sizes[0]); s++) {
            size_t n = sizes[s];

            for (size_t a = 0; a < sizeof(load_factors) / sizeof(load_factors[0]); a++) {
                double alpha = load_factors[a];

                for (int rep = 1; rep <= REPETITIONS; rep++) {
                    /* a semente nao depende do fator de carga: consultas identicas nos tres niveis */
                    unsigned int seed = (unsigned int)(3000 + dist * 1000 + s * 100 + rep);
                    srand(seed);

                    Movie *movies = malloc(n * sizeof(Movie));
                    int *ref = malloc(n * sizeof(int));
                    unsigned char *removed = calloc(n, 1);
                    int queries[QUERY_COUNT];
                    HashTable table = {0};

                    if (!movies || !ref || !removed) {
                        fprintf(stderr, "Memory allocation failed.\n");
                        free(movies); free(ref); free(removed);
                        fclose(file);
                        return 1;
                    }

                    Catalog catalog = {movies, n, n};

                    /* caso deliberado de colisao: precisa de M => descobre a capacidade com uma construcao previa */
                    size_t forced_capacity = 0;
                    if (dist == DIST_FORCED) {
                        HashTable probe = {0};
                        if (assign_ids(movies, n, DIST_REGULAR, 0)) { fprintf(stderr, "Memory allocation failed.\n"); return 1; }
                        if (hash_build(&probe, &catalog, alpha) == HASH_OK) forced_capacity = HASH_TABLE_CAPACITY(probe);
                        hash_destroy(&probe);
                        if (forced_capacity == 0) forced_capacity = (size_t)((double)n / alpha) + 1;
                    }
                    if (assign_ids(movies, n, dist, forced_capacity)) { fprintf(stderr, "Memory allocation failed.\n"); return 1; }

                    for (size_t i = 0; i < n; i++) ref[i] = movies[i].id;
                    qsort(ref, n, sizeof(int), compare_int);
                    {
                        long lo = ref[0], hi = ref[n - 1], upper = hi + (hi - lo) / 10 + 1;
                        for (int i = 0; i < QUERY_COUNT / 2; i++) {
                            long v;
                            queries[i] = ref[(size_t)rand() % n];
                            do v = rand_range(lo, upper);
                            while (bsearch(&(int){(int)v}, ref, n, sizeof(int), compare_int) != NULL);
                            queries[QUERY_COUNT / 2 + i] = (int)v;
                        }
                        shuffle_ints(queries, QUERY_COUNT);
                    }

                    /* ---- construcao: tempo medio e estatisticas de colisao ---- */
                    HashStatus status = HASH_OK;
                    double build_seconds = 0.0;
                    for (int r = 0; r < BUILD_ROUNDS && status == HASH_OK; r++) {
                        HashTable tmp = {0};
                        struct timespec t0, t1;
                        if (now(&t0)) return 1;
                        status = hash_build(&tmp, &catalog, alpha);
                        if (now(&t1)) return 1;
                        build_seconds += elapsed_time(t0, t1);
                        hash_destroy(&tmp);
                    }
                    build_seconds /= BUILD_ROUNDS;

                    if (status == HASH_OK) status = hash_build(&table, &catalog, alpha);
                    if (status != HASH_OK) {
                        /* nivel inviavel para esta estrategia: registra e segue (cobertura documentada) */
                        fprintf(file, "%s,%zu,%.2f,%d,%u,initial,0,%zu,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0\n",
                                distribution_names[dist], n, alpha, rep, seed, n);
                        hash_destroy(&table);
                        free(movies); free(ref); free(removed);
                        continue;
                    }

                    size_t capacity = HASH_TABLE_CAPACITY(table);
                    unsigned long long build_collisions = table.collisions;
                    unsigned long long build_comparisons = table.comparisons;
                    unsigned long long build_steps = table.steps;

                    /* ---- fase initial ---- */
                    QueryResult res = verify_queries(&table, movies, n, queries, removed);
                    double qtime = timed_queries(&table, queries);
                    if (qtime < 0) return 1;
                    fprintf(file, "%s,%zu,%.2f,%d,%u,initial,%zu,%zu,%.4f,1,%d,%.9f,%llu,%llu,%llu,%d,%zu,%zu,%llu,%llu,%.3f,%.3f,%.3f,%d,%.9f,0,0,%d\n",
                            distribution_names[dist], n, alpha, rep, seed, capacity, n, (double)n / (double)capacity,
                            BUILD_ROUNDS, build_seconds, build_collisions, build_comparisons, build_steps,
                            QUERY_COUNT, res.found, res.expected_found, res.comparisons, res.steps,
                            (double)res.comparisons / QUERY_COUNT,
                            res.expected_found ? (double)res.comp_present / (double)res.expected_found : 0.0,
                            (QUERY_COUNT - res.expected_found) ? (double)res.comp_absent / (double)(QUERY_COUNT - res.expected_found) : 0.0,
                            QUERY_ROUNDS, qtime, res.correct && res.found == res.expected_found);

                    /* ---- remocao de REMOVE_PERCENT% dos registros ---- */
                    size_t to_remove = n * REMOVE_PERCENT / 100, removed_count = 0;
                    int remove_ok = 1;
                    struct timespec r0, r1;
                    for (size_t k = 0; k < to_remove; k++) {   /* sorteio sem reposicao simples */
                        size_t idx;
                        do idx = (size_t)rand() % n; while (removed[idx]);
                        removed[idx] = 1;
                    }
                    if (now(&r0)) return 1;
                    for (size_t i = 0; i < n; i++) {
                        if (!removed[i]) continue;
                        if (hash_remove(&table, movies[i].id) != HASH_OK) remove_ok = 0;
                        else removed_count++;
                    }
                    if (now(&r1)) return 1;
                    double remove_seconds = elapsed_time(r0, r1);

                    /* ---- fase after_removal: mesmas consultas; removidas devem sumir, as demais continuam achadas ---- */
                    res = verify_queries(&table, movies, n, queries, removed);
                    qtime = timed_queries(&table, queries);
                    if (qtime < 0) return 1;
                    size_t active = n - removed_count;
                    fprintf(file, "%s,%zu,%.2f,%d,%u,after_removal,%zu,%zu,%.4f,1,%d,%.9f,%llu,%llu,%llu,%d,%zu,%zu,%llu,%llu,%.3f,%.3f,%.3f,%d,%.9f,%zu,%.9f,%d\n",
                            distribution_names[dist], n, alpha, rep, seed, capacity, active, (double)active / (double)capacity,
                            BUILD_ROUNDS, build_seconds, build_collisions, build_comparisons, build_steps,
                            QUERY_COUNT, res.found, res.expected_found, res.comparisons, res.steps,
                            (double)res.comparisons / QUERY_COUNT,
                            res.expected_found ? (double)res.comp_present / (double)res.expected_found : 0.0,
                            (QUERY_COUNT - res.expected_found) ? (double)res.comp_absent / (double)(QUERY_COUNT - res.expected_found) : 0.0,
                            QUERY_ROUNDS, qtime, removed_count, remove_seconds,
                            remove_ok && res.correct && res.found == res.expected_found);

                    hash_destroy(&table);
                    free(movies); free(ref); free(removed);
                }
            }
        }
    }

    fclose(file);
    printf("Hash experiments completed.\n");
    return 0;
}
