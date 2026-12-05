
#ifndef SEARCH_H
#define SEARCH_H

#include <stddef.h>
#include "Movie.h"

typedef struct {
    unsigned long long comparisons;
} SearchStats;

ptrdiff_t linear_search(const Movie arr[], size_t n, int id, SearchStats *stats);
ptrdiff_t linear_search_title_partial(const Movie arr[], size_t n,const char *query,SearchStats *stats);
ptrdiff_t binary_search(const Movie arr[], size_t n, int id, SearchStats *stats);
ptrdiff_t interpolation_search(const Movie arr[], size_t n, int id, SearchStats *stats);
ptrdiff_t linear_search_title(const Movie arr[], size_t n, const char *title, SearchStats *stats);
ptrdiff_t binary_search_title(const Movie arr[], size_t n, const char *title, SearchStats *stats);

#endif
