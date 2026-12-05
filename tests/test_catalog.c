#include <stdio.h>
#include <string.h>
#include "../tad/Catalog.h"

#define MAX 150

static int failed = 0;


static void check(const char *description, int condition) {
    if (!condition) {
        printf("[FALHOU] %s\n", description);
        failed++;
    }
}

static Movie create_movie(int id, const char *title) {
    Movie movie = {0};

    movie.id = id;
    snprintf(movie.title, MAX, "%s", title);
    movie.year = 2025;
    snprintf(movie.certificate, MAX, "PG-13");
    movie.runtime = 120;
    snprintf(movie.genre, MAX, "['Drama']");
    movie.rating = 8.5f;
    snprintf(movie.director, MAX, "teste diretor 12345678910");
    movie.votes = 1000;

    return movie;
}

static void test_empty_catalog(void) {
    Catalog catalog;
    catalogCreate(&catalog);

    check("Catálogo começa vazio", catalog.size == 0);
    check("Catálogo começa com armazenamento NULL",
          catalog.movies == NULL);

    check("Busca em catálogo vazio retorna -1",
          catalogSearchl(&catalog, 1) == -1);

    check("Remoção em catálogo vazio falha",
          catalogRemove(&catalog, 1) == CATALOG_NOT_FOUND);

    Movie movie = create_movie(1, "First Movie");

    check("Inserir em catálogo vazio",
          catalogInsert(&catalog, movie) == CATALOG_OK);

    check("Catálogo agora contém um filme",
          catalog.size == 1);

    check("Primeiro filme é encontrado na busca",
          catalogSearchl(&catalog, 1) == 0);

    catalogDestroy(&catalog);
}

static void test_insert_and_search(void) {
    Catalog catalog;
    catalogCreate(&catalog);

    Movie first = create_movie(10, "Movie A");
    Movie second = create_movie(20, "Movie B");

    check("Inserir primeiro filme",
          catalogInsert(&catalog, first) == CATALOG_OK);

    check("Inserir segundo filme",
          catalogInsert(&catalog, second) == CATALOG_OK);

    check("Catálogo contém dois filmes",
          catalog.size == 2);

    check("Encontrar primeiro filme",
          catalogSearchl(&catalog, 10) == 0);

    check("Encontrar segundo filme",
          catalogSearchl(&catalog, 20) == 1);

    check("ID inexistente retorna -1",
          catalogSearchl(&catalog, 999) == -1);

    size_t old_size = catalog.size;

    check("Rejeitar ID duplicado",
          catalogInsert(&catalog, first)
          == CATALOG_DUPLICATED_ID);

    check("Duplicado não altera o tamanho do catálogo",
          catalog.size == old_size);

    catalogDestroy(&catalog);
}

static void test_update(void) {
    Catalog catalog;
    catalogCreate(&catalog);

    Movie original = create_movie(30, "Original Movie");
    catalogInsert(&catalog, original);

    Movie updated = create_movie(30, "Updated Movie");
    updated.year = 2020;
    updated.rating = 9.2f;
    updated.runtime = 150;
    updated.votes = 5000;

    check("Atualizar filme existente",
          catalogUpdate(&catalog, 30, updated) == CATALOG_OK);

    ptrdiff_t index = catalogSearchl(&catalog, 30);

    check("Título atualizado está correto",
          index != -1 &&
          strcmp(catalog.movies[index].title,
                 "Updated Movie") == 0);

    check("Ano atualizado está correto",
          index != -1 && catalog.movies[index].year == 2020);

    check("Nota atualizada está correta",
          index != -1 && catalog.movies[index].rating == 9.2f);

    check("Duração atualizada está correta",
          index != -1 && catalog.movies[index].runtime == 150);

    check("Votos atualizados estão corretos",
          index != -1 && catalog.movies[index].votes == 5000);

    check("ID permanece inalterado",
          index != -1 && catalog.movies[index].id == 30);

    Movie nonexistent = create_movie(999, "Unknown Movie");

    check("Atualizar ID inexistente falha",
          catalogUpdate(&catalog, 999, nonexistent)
          == CATALOG_NOT_FOUND);

    catalogDestroy(&catalog);
}

static void test_remove_positions(void) {
    Catalog catalog;
    catalogCreate(&catalog);

    catalogInsert(&catalog, create_movie(1, "First"));
    catalogInsert(&catalog, create_movie(2, "Second"));
    catalogInsert(&catalog, create_movie(3, "Third"));
    catalogInsert(&catalog, create_movie(4, "Fourth"));

    /* Remover primeiro elemento */
    check("Remover primeiro filme",
          catalogRemove(&catalog, 1) == CATALOG_OK);

    check("Remoção do primeiro diminui o tamanho",
          catalog.size == 3);

    check("Segundo filme passa para a primeira posição",
          catalog.movies[0].id == 2);

    /* Remover elemento do meio */
    check("Remover filme do meio",
          catalogRemove(&catalog, 3) == CATALOG_OK);

    check("Remoção do meio diminui o tamanho",
          catalog.size == 2);

    check("Quarto filme continua acessível",
          catalogSearchl(&catalog, 4) != -1);

    /* Remover último elemento */
    check("Remover último filme",
          catalogRemove(&catalog, 4) == CATALOG_OK);

    check("Remoção do último diminui o tamanho",
          catalog.size == 1);

    /* Remover o único elemento restante */
    check("Remover único filme restante",
          catalogRemove(&catalog, 2) == CATALOG_OK);

    check("Catálogo fica vazio",
          catalog.size == 0);

    check("Catálogo vazio não tem filme encontrável",
          catalogSearchl(&catalog, 2) == -1);

    catalogDestroy(&catalog);
}

static void test_operations_after_removal(void) {
    Catalog catalog;
    catalogCreate(&catalog);

    catalogInsert(&catalog, create_movie(10, "Movie A"));
    catalogInsert(&catalog, create_movie(20, "Movie B"));

    catalogRemove(&catalog, 10);

    check("Inserir após remoção",
          catalogInsert(&catalog,
                        create_movie(30, "Movie C")) == CATALOG_OK);

    check("Novo filme é encontrado na busca",
          catalogSearchl(&catalog, 30) != -1);

    check("Filme removido continua ausente",
          catalogSearchl(&catalog, 10) == -1);

    check("Rejeitar remoção de ID inexistente",
          catalogRemove(&catalog, 999)
          == CATALOG_NOT_FOUND);

    check("Rejeitar atualização de ID inexistente",
          catalogUpdate(&catalog, 999,
                        create_movie(999, "Unknown"))
          == CATALOG_NOT_FOUND);

    catalogDestroy(&catalog);
}

int main(void) {
    test_empty_catalog();
    test_insert_and_search();
    test_update();
    test_remove_positions();
    test_operations_after_removal();

    return failed == 0 ? 0 : 1;
}