#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "experiment_common.h"
#include "../tad/Sort.h"

#define REPETITIONS 5

/* Comparador de validacao: criterio principal (nota) e desempate pelo id => ordem total. */
static int compare_movies(const void *a, const void *b) {
    const Movie *x = a;
    const Movie *y = b;
    if (x->rating < y->rating) return -1;
    if (x->rating > y->rating) return 1;
    if (x->id < y->id) return -1;
    if (x->id > y->id) return 1;
    return 0;
}

static void reverse_movies(Movie arr[], size_t n) {
    for (size_t i = 0; i < n / 2; i++) {
        Movie temp = arr[i];
        arr[i] = arr[n - 1 - i];
        arr[n - 1 - i] = temp;
    }
}

static void shuffle_movies(Movie arr[], size_t n) {
    for (size_t i = n; i > 1; i--) {
        size_t j = (size_t)rand() % i;
        Movie temp = arr[i - 1];
        arr[i - 1] = arr[j];
        arr[j] = temp;
    }
}

static int is_sorted(const Movie arr[], size_t n) {
    for (size_t i = 1; i < n; i++) {
        if (compare_movies(&arr[i - 1], &arr[i]) > 0) return 0;
    }
    return 1;
}

/* Como a ordem e total (id unico), a saida correta e UNICA: deve coincidir posicao a posicao
 * com a referencia produzida por qsort (usado so como validacao, fora das rotinas avaliadas).
 * Isso garante que nenhum registro foi perdido, duplicado ou alterado (id e nota). */
static int matches_reference(const Movie arr[], const Movie ref[], size_t n) {
    for (size_t i = 0; i < n; i++) {
        if (arr[i].id != ref[i].id || arr[i].rating != ref[i].rating) return 0;
    }
    return 1;
}

/* input_type: 0 = ordenada, 1 = inversa, 2 = aleatoria, 3 = muitas chaves iguais. */
static Movie *generate_movies(size_t n, int input_type) {
    Movie *arr = malloc(n * sizeof(Movie));
    if (!arr) return NULL;

    for (size_t i = 0; i < n; i++) {
        arr[i] = (Movie){0};
        arr[i].id = (int)i + 1;
        arr[i].rating = input_type == 3 ? 7.5f : (float)(rand() % 91 + 10) / 10.0f;
    }

    qsort(arr, n, sizeof(Movie), compare_movies);
    if (input_type == 1) reverse_movies(arr, n);
    if (input_type == 2) shuffle_movies(arr, n);
    return arr;
}

/* Lote de medicao: tempos de n pequeno ficam proximos da resolucao do relogio, entao cada
 * ordenacao e repetida 'inner_runs' vezes (cada vez sobre uma COPIA nova da entrada, cuja copia
 * nao e cronometrada) e o tempo registrado e a media por execucao. Contadores vem da 1a execucao. */
static int inner_runs_for(size_t n) {
    if (n <= 500) return 20;
    if (n <= 2000) return 5;
    return 1;
}

static void run_algorithm(int algorithm, Movie arr[], size_t n, SortStats *stats) {
    if (algorithm == 0) insertion_sort(arr, n, SORT_BY_RATING, stats);
    if (algorithm == 1) quick_sort_random_pivot(arr, n, SORT_BY_RATING, stats);
    if (algorithm == 2) heap_sort(arr, n, SORT_BY_RATING, stats);
}

int main(void) {
    const size_t sizes[] = {500, 2000, 8000};
    const char *input_names[] = {"sorted", "reverse", "random", "equal_keys"};
    const char *algorithm_names[] = {"insertion", "quick_random", "heap"};
    FILE *file;

    if (write_metadata("results/sorting_meta.txt", "ordenacao",
            "tamanhos: 500, 2000, 8000 (fator 4 entre eles); repeticoes por configuracao: 5\n"
            "entradas: sorted, reverse, random (notas 1.0-10.0 em passos de 0.1), equal_keys (todas as notas iguais); ids unicos\n"
            "ordem: nota crescente, desempate por id crescente (ordem total); todas as ordenacoes usam o mesmo tipo Movie e o mesmo criterio\n"
            "comparacoes: comparacoes entre chaves (nota/id) contadas pela biblioteca Sort; contadores zerados a cada execucao\n"
            "movimentacoes: copia de elemento = 1 unidade; troca por temporario = 3 unidades\n"
            "tempo: media por execucao de 'inner_runs' execucoes (copia da entrada fora do trecho cronometrado); sem leitura/gravacao de arquivos no trecho\n"
            "validacao: sorted_ok (ordem total) e preserved_ok (igual a referencia qsort, posicao a posicao); correct = ambos\n"
            "semente do algoritmo aleatorio (pivo do quick): srand(seed + 100000*(algoritmo+1) + execucao)\n") != 0)
        return 1;

    file = fopen("results/sorting_results.csv", "w");
    if (!file) {
        perror("Could not open results/sorting_results.csv");
        return 1;
    }

    fprintf(file, "algorithm,size,input_type,repetition,seed,inner_runs,comparisons,movements,time_seconds,sorted_ok,preserved_ok,correct\n");

    for (size_t s = 0; s < sizeof(sizes) / sizeof(sizes[0]); s++) {
        size_t n = sizes[s];
        int inner_runs = inner_runs_for(n);

        for (int input = 0; input < 4; input++) {
            for (int rep = 1; rep <= REPETITIONS; rep++) {
                unsigned int seed = (unsigned int)(1000 + s * 100 + input * 10 + rep);
                srand(seed);
                Movie *base = generate_movies(n, input);
                Movie *arr = malloc(n * sizeof(Movie));
                Movie *ref = malloc(n * sizeof(Movie));

                if (!base || !arr || !ref) {
                    fprintf(stderr, "Memory allocation failed.\n");
                    free(base);
                    free(arr);
                    free(ref);
                    fclose(file);
                    return 1;
                }

                for (size_t i = 0; i < n; i++) ref[i] = base[i];
                qsort(ref, n, sizeof(Movie), compare_movies);

                for (int algorithm = 0; algorithm < 3; algorithm++) {
                    SortStats first_stats = {0};
                    double total_time = 0.0;
                    int sorted_ok = 1, preserved_ok = 1;

                    for (int run = 0; run < inner_runs; run++) {
                        SortStats stats = {0};
                        struct timespec start, end;

                        for (size_t i = 0; i < n; i++) arr[i] = base[i];   /* copia fora do cronometro */
                        srand(seed + 100000u * (unsigned int)(algorithm + 1) + (unsigned int)run);

                        if (clock_gettime(CLOCK_MONOTONIC, &start) != 0) {
                            perror("clock_gettime");
                            free(base); free(arr); free(ref); fclose(file);
                            return 1;
                        }
                        run_algorithm(algorithm, arr, n, &stats);
                        if (clock_gettime(CLOCK_MONOTONIC, &end) != 0) {
                            perror("clock_gettime");
                            free(base); free(arr); free(ref); fclose(file);
                            return 1;
                        }

                        total_time += elapsed_time(start, end);
                        if (run == 0) first_stats = stats;
                        /* resultado usado na validacao => o compilador nao pode descartar a ordenacao */
                        if (!is_sorted(arr, n)) sorted_ok = 0;
                        if (!matches_reference(arr, ref, n)) preserved_ok = 0;
                    }

                    fprintf(file, "%s,%zu,%s,%d,%u,%d,%llu,%llu,%.9f,%d,%d,%d\n",
                            algorithm_names[algorithm], n, input_names[input], rep, seed, inner_runs,
                            first_stats.comparisons, first_stats.movements,
                            total_time / inner_runs, sorted_ok, preserved_ok, sorted_ok && preserved_ok);
                }

                free(base);
                free(arr);
                free(ref);
            }
        }
    }

    fclose(file);
    printf("Sorting experiments completed.\n");
    return 0;
}
