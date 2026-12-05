#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../tad/Sort.h"
#include "../tad/Search.h"

static int failed = 0;


static SortStats sort_stats;
static SearchStats search_stats;

static void check(const char *description, int condition) {
    if (!condition) {
        printf("[FALHOU] %s\n", description);
        failed++;
    }
}

static Movie create_movie(int id, const char *title, float rating, int year) {
    Movie movie = {0};

    movie.id = id;
    snprintf(movie.title, MAX_STR, "%s", title);
    movie.rating = rating;
    movie.year = year;
    movie.votes = id * 100;

    return movie;
}

static int is_sorted_by_id(const Movie arr[], size_t n) {
    for (size_t i = 1; i < n; i++) {
        if (arr[i - 1].id > arr[i].id)
            return 0;
    }

    return 1;
}

static int is_sorted_by_rating(const Movie arr[], size_t n) {
    for (size_t i = 1; i < n; i++) {
        if (arr[i - 1].rating > arr[i].rating)
            return 0;

        if (arr[i - 1].rating == arr[i].rating &&
            arr[i - 1].id > arr[i].id)
            return 0;
    }

    return 1;
}

static int same_records(const Movie a[], const Movie b[], size_t n) {
    int found;

    for (size_t i = 0; i < n; i++) {
        found = 0;

        for (size_t j = 0; j < n; j++) {
            if (a[i].id == b[j].id &&
                strcmp(a[i].title, b[j].title) == 0) {
                found = 1;
                break;
            }
        }

        if (!found)
            return 0;
    }

    return 1;
}

static void test_searches(void) {
    Movie arr[] = {
        create_movie(30, "C", 8.0f, 2000),
        create_movie(10, "A", 9.0f, 2001),
        create_movie(50, "E", 7.0f, 2002),
        create_movie(20, "B", 8.5f, 2003),
        create_movie(40, "D", 9.5f, 2004)
    };

    size_t n = sizeof(arr) / sizeof(arr[0]);

    check("Busca linear encontra ID em vetor não ordenado",
          linear_search(arr, n, 30, &search_stats) == 0);

    check("Busca linear retorna -1 para ID inexistente",
          linear_search(arr, n, 999, &search_stats) == -1);

    Movie sorted[5];
    memcpy(sorted, arr, sizeof(arr));

    insertion_sort(sorted, n, SORT_BY_ID, &sort_stats);

    check("Vetor está ordenado por ID",
          is_sorted_by_id(sorted, n));

    check("Busca binária encontra ID existente",
          binary_search(sorted, n, 30, &search_stats) >= 0);

    check("Busca binária retorna -1 para ID inexistente",
          binary_search(sorted, n, 999, &search_stats) == -1);

    check("Busca por interpolação encontra ID existente",
          interpolation_search(sorted, n, 40, &search_stats) >= 0);

    check("Busca por interpolação retorna -1 para ID inexistente",
          interpolation_search(sorted, n, 999, &search_stats) == -1);
}

static void test_sorting(void) {
    Movie original[] = {
        create_movie(5, "E", 8.0f, 2000),
        create_movie(2, "B", 9.0f, 2001),
        create_movie(4, "D", 8.0f, 2002),
        create_movie(1, "A", 7.0f, 2003),
        create_movie(3, "C", 9.0f, 2004)
    };

    size_t n = sizeof(original) / sizeof(original[0]);

    Movie insertion[5];
    Movie quick[5];
    Movie heap[5];

    memcpy(insertion, original, sizeof(original));
    memcpy(quick, original, sizeof(original));
    memcpy(heap, original, sizeof(original));

    insertion_sort(insertion, n, SORT_BY_RATING, &sort_stats);
    quick_sort_first_pivot(quick, n, SORT_BY_RATING, &sort_stats);
    heap_sort(heap, n, SORT_BY_RATING, &sort_stats);

    check("Insertion Sort ordena por nota",
          is_sorted_by_rating(insertion, n));

    check("Quick Sort ordena por nota",
          is_sorted_by_rating(quick, n));

    check("Heap Sort ordena por nota",
          is_sorted_by_rating(heap, n));

    check("Insertion Sort preserva todos os registros",
          same_records(original, insertion, n));

    check("Quick Sort preserva todos os registros",
          same_records(original, quick, n));

    check("Heap Sort preserva todos os registros",
          same_records(original, heap, n));

    check("Insertion Sort desempata notas iguais pelo ID",
          insertion[1].id == 4 && insertion[2].id == 5);

    check("Quick Sort desempata notas iguais pelo ID",
          quick[1].id == 4 && quick[2].id == 5);

    check("Heap Sort desempata notas iguais pelo ID",
          heap[1].id == 4 && heap[2].id == 5);
}

static void test_edge_cases(void) {
    Movie empty[1];
    Movie single[] = {
        create_movie(1, "Only", 8.0f, 2000)
    };

    insertion_sort(empty, 0, SORT_BY_ID, &sort_stats);
    quick_sort_first_pivot(empty, 0, SORT_BY_ID, &sort_stats);
    heap_sort(empty, 0, SORT_BY_ID, &sort_stats);

    insertion_sort(single, 1, SORT_BY_ID, &sort_stats);
    quick_sort_first_pivot(single, 1, SORT_BY_ID, &sort_stats);
    heap_sort(single, 1, SORT_BY_ID, &sort_stats);

    check("Ordenar um único elemento o preserva",
          single[0].id == 1);

    check("Busca linear lida com vetor vazio",
          linear_search(empty, 0, 1, &search_stats) == -1);

    check("Busca binária lida com vetor vazio",
          binary_search(empty, 0, 1, &search_stats) == -1);

    check("Busca por interpolação lida com vetor vazio",
          interpolation_search(empty, 0, 1, &search_stats) == -1);
}

int main(void) {
    test_searches();
    test_sorting();
    test_edge_cases();

    return failed == 0 ? 0 : 1;
}