
#include <string.h>
#include <ctype.h>
#include "../tad/Search.h"


ptrdiff_t linear_search(
    const Movie arr[],
    size_t n,
    int id,
    SearchStats *stats
) {
    for (size_t i = 0; i < n; i++) {
        if (stats != NULL)
            stats->comparisons++;

        if (arr[i].id == id)
            return (ptrdiff_t)i;
    }

    return -1;
}

ptrdiff_t binary_search(
    const Movie arr[],
    size_t n,
    int id,
    SearchStats *stats
) {
    size_t left = 0;
    size_t right = n;

    while (left < right) {
        size_t mid = left + (right - left) / 2;

        if (stats != NULL)
            stats->comparisons++;

        if (arr[mid].id == id)
            return (ptrdiff_t)mid;

        if (arr[mid].id < id)
            left = mid + 1;
        else
            right = mid;
    }

    return -1;
}

ptrdiff_t interpolation_search(
    const Movie arr[],
    size_t n,
    int id,
    SearchStats *stats
) {
    if (n == 0)
        return -1;

    size_t low = 0;
    size_t high = n - 1;

    while (low <= high) {
        if (stats != NULL)
            stats->comparisons++;

        if (id < arr[low].id)
            return -1;

        if (stats != NULL)
            stats->comparisons++;

        if (id > arr[high].id)
            return -1;

        if (arr[low].id == arr[high].id) {
            if (stats != NULL)
                stats->comparisons++;

            if (arr[low].id == id)
                return (ptrdiff_t)low;

            return -1;
        }

        long double fraction =
            (long double)(id - arr[low].id) /
            (arr[high].id - arr[low].id);

        size_t pos = low +
            (size_t)(fraction * (high - low));

        if (stats != NULL)
            stats->comparisons++;

        if (arr[pos].id == id)
            return (ptrdiff_t)pos;

        if (arr[pos].id < id) {
            low = pos + 1;
        } else {
            if (pos == 0)
                return -1;

            high = pos - 1;
        }
    }

    return -1;
}


ptrdiff_t linear_search_title(
    const Movie arr[],
    size_t n,
    const char *title,
    SearchStats *stats
) {
    if (title == NULL)
        return -1;

    for (size_t i = 0; i < n; i++) {
        if (stats != NULL)
            stats->comparisons++;

        if (strcmp(arr[i].title, title) == 0)
            return (ptrdiff_t)i;
    }

    return -1;
}

ptrdiff_t binary_search_title(
    const Movie arr[],
    size_t n,
    const char *title,
    SearchStats *stats
) {
    if (title == NULL)
        return -1;

    size_t left = 0;
    size_t right = n;

    while (left < right) {
        size_t mid = left + (right - left) / 2;

        if (stats != NULL)
            stats->comparisons++;

        int comparison = strcmp(arr[mid].title, title);

        if (comparison == 0)
            return (ptrdiff_t)mid;

        if (comparison < 0)
            left = mid + 1;
        else
            right = mid;
    }

    return -1;
}

static int contains_case_insensitive(
    const char *text,
    const char *query
) {
    if (text == NULL || query == NULL || *query == '\0')
        return 0;

    size_t text_len = strlen(text);
    size_t query_len = strlen(query);

    if (query_len > text_len)
        return 0;

    for (size_t i = 0; i <= text_len - query_len; i++) {
        size_t j = 0;

        while (
            j < query_len &&
            tolower((unsigned char)text[i + j]) ==
            tolower((unsigned char)query[j])
        ) {
            j++;
        }

        if (j == query_len)
            return 1;
    }

    return 0;
}

ptrdiff_t linear_search_title_partial(const Movie arr[],size_t n,const char *query,SearchStats *stats
) {
    if (arr == NULL || query == NULL || *query == '\0')
        return -1;

    for (size_t i = 0; i < n; i++) {
        if (stats != NULL)
            stats->comparisons++;

        if (contains_case_insensitive(arr[i].title, query))
            return (ptrdiff_t)i;
    }

    return -1;
}
