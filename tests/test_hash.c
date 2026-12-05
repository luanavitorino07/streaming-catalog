#include <stdio.h>
#include "../tad/Hash.h"

static int failed = 0;


static void check(const char *description, int condition) {
    if (!condition) {
        printf("[FALHOU] %s\n", description);
        failed++;
    }
}

static Movie create_movie(int id) {
    Movie movie = {0};
    movie.id = id;
    return movie;
}

static void test_hash_basic(void) {
    HashTable table = HASH_TABLE_INIT;

    check("Criar tabela hash",
          hash_create(&table, 10) == HASH_OK);

    check("Contagem inicial é zero", table.count == 0);

    check("Inserir primeiro ID",
          hash_insert(&table, 10, 0) == HASH_OK);

    check("Inserir segundo ID",
          hash_insert(&table, 20, 1) == HASH_OK);

    check("Contagem aumenta após inserção",
          table.count == 2);

    check("Buscar primeiro ID",
          hash_search(&table, 10) == 0);

    check("Buscar segundo ID",
          hash_search(&table, 20) == 1);

    check("ID inexistente retorna -1",
          hash_search(&table, 999) == -1);

    check("Rejeitar ID duplicado",
          hash_insert(&table, 10, 5) == HASH_DUPLICATED_ID);

    check("Duplicado não altera a contagem",
          table.count == 2);

    check("Remover ID existente",
          hash_remove(&table, 10) == HASH_OK);

    check("ID removido não é mais encontrado",
          hash_search(&table, 10) == -1);

    check("Contagem diminui após remoção",
          table.count == 1);

    check("Rejeitar remoção de ID inexistente",
          hash_remove(&table, 999) == HASH_NOT_FOUND);

    hash_destroy(&table);

    check("Destruir tabela reinicia seus campos",
          table.buckets == NULL &&
          table.capacity == 0 &&
          table.count == 0);
}

static void test_collisions(void) {
    HashTable table = HASH_TABLE_INIT;

    hash_create(&table, 1);

    check("Inserir primeiro elemento",
          hash_insert(&table, 1, 0) == HASH_OK);

    check("Inserir segundo elemento em bucket ocupado",
          hash_insert(&table, 2, 1) == HASH_OK);

    check("Inserir terceiro elemento em bucket ocupado",
          hash_insert(&table, 3, 2) == HASH_OK);

    check("Colisões são contadas",
          table.collisions == 2);

    check("Todos os elementos em colisão continuam encontráveis",
          hash_search(&table, 1) == 0 &&
          hash_search(&table, 2) == 1 &&
          hash_search(&table, 3) == 2);

    hash_destroy(&table);
}

static void test_load_factor(void) {
    Catalog catalog;
    catalogCreate(&catalog);

    for (int i = 1; i <= 100; i++) {
        catalogInsert(&catalog, create_movie(i));
    }

    const double factors[] = {0.25, 0.50, 0.75};

    for (size_t i = 0; i < 3; i++) {
        HashTable table = HASH_TABLE_INIT;

        HashStatus status = hash_build(
            &table, &catalog, factors[i]
        );

        check("Construir hash com fator de carga válido",
              status == HASH_OK);

        check("Hash contém todos os elementos do catálogo",
              table.count == catalog.size);

        check("Fator de carga real não excede o fator alvo",
              hash_load_factor(&table) <= factors[i] + 0.000001);

        hash_destroy(&table);
    }

    hash_destroy(&(HashTable)HASH_TABLE_INIT);
    catalogDestroy(&catalog);
}

static void test_invalid_arguments(void) {
    HashTable table = HASH_TABLE_INIT;

    check("Rejeitar capacidade zero",
          hash_create(&table, 0) == HASH_INVALID_ARGUMENT);

    check("Rejeitar ID negativo",
          hash_create(&table, 10) == HASH_OK &&
          hash_insert(&table, -1, 0) == HASH_INVALID_ARGUMENT);

    check("Rejeitar fator de carga inválido",
          hash_build(&table, &(Catalog){0}, 0.0)
          == HASH_INVALID_ARGUMENT);

    hash_destroy(&table);
}

static void test_rebuild_after_catalog_change(void) {
    Catalog catalog;
    catalogCreate(&catalog);

    catalogInsert(&catalog, create_movie(10));
    catalogInsert(&catalog, create_movie(20));
    catalogInsert(&catalog, create_movie(30));

    HashTable table = HASH_TABLE_INIT;

    check("Construir hash a partir do catálogo",
          hash_build(&table, &catalog, 0.75) == HASH_OK);

    check("Terceiro filme está na posição 2",
          hash_search(&table, 30) == 2);

    catalogRemove(&catalog, 20);

   
    check("Reconstruir hash após remoção",
          hash_build(&table, &catalog, 0.75) == HASH_OK);

    check("Terceiro filme agora está na posição 1",
          hash_search(&table, 30) == 1);

    check("ID removido está ausente",
          hash_search(&table, 20) == -1);

    hash_destroy(&table);
    catalogDestroy(&catalog);
}

int main(void) {
    test_hash_basic();
    test_collisions();
    test_load_factor();
    test_invalid_arguments();
    test_rebuild_after_catalog_change();

    return failed == 0 ? 0 : 1;
}