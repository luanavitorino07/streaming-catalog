
#include <stdlib.h>
#include <string.h>
#include "../tad/Sort.h"

static int compare_movies(const Movie *a, const Movie *b,SortCriteria criteria, SortStats *stats) {
    stats->comparisons++;

    switch (criteria) {
        case SORT_BY_RATING:
            if (a->rating < b->rating) return -1;
            if (a->rating > b->rating) return 1;
            break;

        case SORT_BY_YEAR:
            if (a->year < b->year) return -1;
            if (a->year > b->year) return 1;
            break;

        case SORT_BY_VOTES:
            if (a->votes < b->votes) return -1;
            if (a->votes > b->votes) return 1;
            break;

        case SORT_BY_TITLE: {
            int result = strcmp(a->title, b->title);
            if (result != 0) return result;
            break;
        }

        case SORT_BY_ID:
            if (a->id < b->id) return -1;
            if (a->id > b->id) return 1;
            break;
    }

    /* Desempate por ID. */
    if (a->id < b->id) return -1;
    if (a->id > b->id) return 1;

    return 0;
}

static void swap_movies(Movie *a, Movie *b, SortStats *stats) {
    Movie temp = *a;
    *a = *b;
    *b = temp;

    stats->movements += 3;
}


void insertion_sort(Movie arr[], size_t n,SortCriteria criteria, SortStats *stats) {
    if (n < 2) return;

    for (size_t i = 1; i < n; i++) {
        Movie key = arr[i];
        stats->movements++;

        size_t j = i;

        while (j > 0 &&
               compare_movies(&arr[j - 1], &key,criteria, stats) > 0) {
            arr[j] = arr[j - 1];
            stats->movements++;
            j--;
        }

        arr[j] = key;
        stats->movements++;
    }
}


static size_t partition(Movie arr[], size_t left, size_t right, SortCriteria criteria, SortStats *stats) {
    Movie pivot = arr[right - 1];
    stats->movements++;

    size_t i = left;

    for (size_t j = left; j < right - 1; j++) {
        if (compare_movies(&arr[j], &pivot,criteria, stats) <= 0) {
            if (i != j) {
                swap_movies(&arr[i], &arr[j], stats);
            }
            i++;
        }
    }

    if (i != right - 1) {
        swap_movies(&arr[i], &arr[right - 1], stats);
    }

    return i;
}

static void quick_sort_recursive(Movie arr[],size_t left, size_t right,SortCriteria criteria,SortStats *stats,int random_pivot) {
    if (right - left <= 1) return;

    size_t pivot_index;

    if (random_pivot) {
        pivot_index = left +
            (size_t)rand() % (right - left);
    } else {
        pivot_index = left;
    }

    if (pivot_index != right - 1) {
        swap_movies(&arr[pivot_index],&arr[right - 1], stats);
    }

    size_t p = partition(arr, left, right,criteria, stats);

    quick_sort_recursive(arr, left, p,criteria, stats, random_pivot);

    quick_sort_recursive(arr, p + 1, right,criteria, stats, random_pivot);
}

void quick_sort_first_pivot(Movie arr[], size_t n,SortCriteria criteria, SortStats *stats) {
    quick_sort_recursive(arr, 0, n, criteria, stats, 0);
}

void quick_sort_random_pivot(Movie arr[], size_t n,SortCriteria criteria, SortStats *stats) {
    quick_sort_recursive(arr, 0, n, criteria, stats, 1);
}



/* Max heap:
   parent = (i - 1) / 2
   left child = 2 * i + 1
   right child = 2 * i + 2
*/

static void sift_down(Movie arr[], size_t start, size_t active, SortCriteria criteria, SortStats *stats) {
    Movie value = arr[start];
    stats->movements++;

    size_t i = start;

    while (2 * i + 1 < active) {
        size_t child = 2 * i + 1;

        if (child + 1 < active &&
            compare_movies(&arr[child + 1], &arr[child], criteria, stats) > 0) {
            child++;
        }

        if (compare_movies(&value, &arr[child],criteria, stats) >= 0) {
            break;
        }

        arr[i] = arr[child];
        stats->movements++;

        i = child;
    }

    arr[i] = value;
    stats->movements++;
}

void heap_build(Movie arr[], size_t n, SortCriteria criteria, SortStats *stats) {
    for (size_t i = n / 2; i > 0; i--) {
        sift_down(arr, i - 1, n, criteria, stats);
    }
}

size_t heap_extract_max(Movie arr[], size_t active,SortCriteria criteria, SortStats *stats) {
    if (active < 2) return active;

    swap_movies(&arr[0], &arr[active - 1], stats);

    sift_down(arr, 0, active - 1, criteria, stats);

    return active - 1;
}

void heap_sort(Movie arr[], size_t n, SortCriteria criteria, SortStats *stats) {
    heap_build(arr, n, criteria, stats);

    size_t active = n;

    while (active > 1) {
        active = heap_extract_max(arr, active, criteria, stats);
    }
}
