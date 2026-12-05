
#include <stdio.h>

#include "../tad/Catalog.h"
#include "../tad/CSV.h"

void gui_start(int argc, char **argv, Catalog *catalog);

int main(int argc, char **argv) {
    Catalog catalog;

    catalogCreate(&catalog);

    const char *filename = argc > 1
        ? argv[1]
        : "data/imdb_clean.csv";

    if (!import_csv(&catalog, filename)) {
        fprintf(stderr, "Erro ao importar: %s\n", filename);
        catalogDestroy(&catalog);
        return 1;
    }

    gui_start(argc, argv, &catalog);

    catalogDestroy(&catalog);

    return 0;
}
