#ifndef EXPERIMENT_COMMON_H
#define EXPERIMENT_COMMON_H

/* Utilitarios compartilhados pelos tres programas de experimento.
 * Incluir DEPOIS de definir _POSIX_C_SOURCE 200809L. */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#ifndef BUILD_FLAGS
#define BUILD_FLAGS "nao informado (compile com -DBUILD_FLAGS=\"...\")"
#endif

/* Tempo decorrido (relogio de parede monotonico), em segundos. */
static inline double elapsed_time(struct timespec start, struct timespec end) {
    return (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1000000000.0;
}

static inline void shuffle_ints(int arr[], size_t n) {
    for (size_t i = n; i > 1; i--) {
        size_t j = (size_t)rand() % i;
        int temp = arr[i - 1];
        arr[i - 1] = arr[j];
        arr[j] = temp;
    }
}

/* Inteiro pseudoaleatorio em [lo, hi], tambem para intervalos maiores que RAND_MAX. */
static inline long rand_range(long lo, long hi) {
    unsigned long span = (unsigned long)(hi - lo) + 1UL;
    unsigned long r = ((unsigned long)rand() << 15) ^ (unsigned long)rand();
    return lo + (long)(r % span);
}

/* Registra ambiente e definicoes de medicao em results/<nome>_meta.txt (requisito do protocolo). */
static inline int write_metadata(const char *path, const char *experiment, const char *definitions) {
    FILE *f = fopen(path, "w");
    struct timespec res;
    if (!f) { perror("Nao foi possivel abrir o arquivo de metadados"); return 1; }

    fprintf(f, "experimento: %s\n", experiment);
#ifdef __VERSION__
    fprintf(f, "compilador: %s\n", __VERSION__);
#endif
#ifdef __STDC_VERSION__
    fprintf(f, "padrao C (__STDC_VERSION__): %ld\n", (long)__STDC_VERSION__);
#endif
    fprintf(f, "opcoes de compilacao: %s\n", BUILD_FLAGS);
    fprintf(f, "relogio: CLOCK_MONOTONIC (tempo decorrido de parede, NAO tempo de CPU)\n");
    fprintf(f, "unidade de tempo nos CSVs: segundos (double, 9 casas decimais)\n");
    if (clock_getres(CLOCK_MONOTONIC, &res) == 0)
        fprintf(f, "resolucao do relogio: %ld ns\n", (long)res.tv_sec * 1000000000L + res.tv_nsec);
    fprintf(f, "gerador de numeros aleatorios: rand() com srand(semente) por configuracao; a semente fica na coluna 'seed'\n");
    fprintf(f, "%s", definitions);
    fclose(f);
    return 0;
}

#endif
