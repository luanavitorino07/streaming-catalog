#include <stdio.h>
#include <string.h>

#include "../tad/Catalog.h"
#include "../tad/CSV.h"

static int failed = 0;

static void check(const char *description, int condition) {
    if (!condition) {
        printf("[FALHOU] %s\n", description);
        failed++;
    }
}

int main(void) {
    Catalog catalog;
    catalogCreate(&catalog);

    int result = import_csv(&catalog, "data/imdb_clean.csv");

    check("Importação do CSV foi bem-sucedida", result != 0);

    if (!result) {
        catalogDestroy(&catalog);
        return 1;
    }

    check("Exatamente 1000 filmes importados",
          catalog.size == 1000);

    check("Catálogo não está vazio",
          catalog.size > 0);

    if (catalog.size > 0) {
        Movie *first = &catalog.movies[0];

        check("ID do primeiro filme é 1",
              first->id == 1);

        check("Título do primeiro filme está correto",
              strcmp(first->title,
                     "The Shawshank Redemption") == 0);

        check("Ano do primeiro filme está correto",
              first->year == 1994);

        check("Classificação indicativa do primeiro filme está correta",
              strcmp(first->certificate, "NC-17") == 0);

        check("Duração do primeiro filme está correta",
              first->runtime == 142);

        check("Gênero do primeiro filme está correto",
              strcmp(first->genre, "['Drama']") == 0);

        check("Nota do primeiro filme está correta",
              first->rating > 9.29f &&
              first->rating < 9.31f);

        check("Diretor do primeiro filme está correto",
              strcmp(first->director, "Frank Darabont") == 0);
    }

    /* Verifica se todos os IDs importados são positivos */
    int valid_ids = 1;

    for (size_t i = 0; i < catalog.size; i++) {
        if (catalog.movies[i].id <= 0) {
            valid_ids = 0;
            break;
        }
    }

    check("Todos os IDs importados são positivos", valid_ids);

    /* Verifica se os IDs importados são únicos */
    int unique_ids = 1;

    for (size_t i = 0; i < catalog.size; i++) {
        for (size_t j = i + 1; j < catalog.size; j++) {
            if (catalog.movies[i].id == catalog.movies[j].id) {
                unique_ids = 0;
                break;
            }
        }

        if (!unique_ids) {
            break;
        }
    }

    check("Todos os IDs importados são únicos", unique_ids);

    catalogDestroy(&catalog);

    return failed == 0 ? 0 : 1;
}