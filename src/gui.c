
#include <gtk/gtk.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <limits.h>
#include <errno.h>

#include "../tad/Catalog.h"
#include "../tad/Movie.h"
#include "../tad/Sort.h"
#include "../tad/Search.h"

enum {
    COL_ID,
    COL_TITLE,
    COL_YEAR,
    COL_GENRE,
    COL_RATING,
    COL_DIRECTOR,
    NUM_COLS
};

typedef struct {
    Catalog *catalog;
    GtkWidget *window;
    GtkWidget *tree;
    GtkListStore *store;
    GtkWidget *search_entry;
    GtkWidget *search_mode;
    GtkWidget *search_algorithm;
    GtkWidget *sort_algorithm;
    GtkWidget *sort_criteria;
} App;

/* =========================================================
   COMPARATORS
   ========================================================= */

static int compare_id(const void *a, const void *b) {
    const Movie *x = a;
    const Movie *y = b;

    return (x->id > y->id) - (x->id < y->id);
}



/* =========================================================
   CATALOG HELPERS
   ========================================================= */

static Movie *copy_catalog(Catalog *catalog) {
    if (catalog->size == 0)
        return NULL;

    Movie *copy = malloc(catalog->size * sizeof(Movie));

    if (copy == NULL)
        return NULL;

    memcpy(
        copy,
        catalog->movies,
        catalog->size * sizeof(Movie)
    );

    return copy;
}

/* =========================================================
   MESSAGE DIALOG
   ========================================================= */

static void show_message(
    GtkWindow *parent,
    const char *message
) {
    GtkWidget *dialog = gtk_message_dialog_new(
        parent,
        GTK_DIALOG_MODAL,
        GTK_MESSAGE_INFO,
        GTK_BUTTONS_OK,
        "%s",
        message
    );

    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

/* =========================================================
   TABLE DISPLAY
   ========================================================= */

static void refresh_table(App *app) {
    gtk_list_store_clear(app->store);

    for (size_t i = 0; i < app->catalog->size; i++) {
        Movie *movie = &app->catalog->movies[i];
        GtkTreeIter iter;

        gtk_list_store_append(app->store, &iter);

        gtk_list_store_set(
            app->store,
            &iter,
            COL_ID, movie->id,
            COL_TITLE, movie->title,
            COL_YEAR, movie->year,
            COL_GENRE, movie->genre,
            COL_RATING, movie->rating,
            COL_DIRECTOR, movie->director,
            -1
        );
    }
}

static void display_movies(
    App *app,
    const Movie *movies,
    size_t n
) {
    gtk_list_store_clear(app->store);

    for (size_t i = 0; i < n; i++) {
        GtkTreeIter iter;

        gtk_list_store_append(app->store, &iter);

        gtk_list_store_set(
            app->store,
            &iter,
            COL_ID, movies[i].id,
            COL_TITLE, movies[i].title,
            COL_YEAR, movies[i].year,
            COL_GENRE, movies[i].genre,
            COL_RATING, movies[i].rating,
            COL_DIRECTOR, movies[i].director,
            -1
        );
    }
}

/* =========================================================
   TABLE COLUMNS
   ========================================================= */

static void add_column(
    GtkWidget *tree,
    const char *title,
    int column
) {
    GtkCellRenderer *renderer = gtk_cell_renderer_text_new();

    GtkTreeViewColumn *view_column =
        gtk_tree_view_column_new_with_attributes(
            title,
            renderer,
            "text", column,
            NULL
        );

    gtk_tree_view_column_set_resizable(view_column, TRUE);
    gtk_tree_view_column_set_sort_column_id(view_column, column);

    gtk_tree_view_append_column(
        GTK_TREE_VIEW(tree),
        view_column
    );
}

/* =========================================================
   SELECTED MOVIE
   ========================================================= */

static gboolean get_selected_movie(
    App *app,
    Movie *movie
) {
    GtkTreeSelection *selection =
        gtk_tree_view_get_selection(GTK_TREE_VIEW(app->tree));

    GtkTreeModel *model;
    GtkTreeIter iter;

    if (!gtk_tree_selection_get_selected(
            selection, &model, &iter))
        return FALSE;

    gint id;

    gtk_tree_model_get(
        model,
        &iter,
        COL_ID,
        &id,
        -1
    );

    ptrdiff_t pos = catalogSearchl(app->catalog, id);

    if (pos < 0)
        return FALSE;

    *movie = app->catalog->movies[pos];

    return TRUE;
}

/* =========================================================
   MOVIE FORM
   ========================================================= */

static GtkWidget *create_movie_form(
    GtkWindow *parent,
    Movie *movie,
    gboolean editing
) {
    GtkWidget *dialog = gtk_dialog_new_with_buttons(
        editing ? "Editar filme" : "Cadastrar filme",
        parent,
        GTK_DIALOG_MODAL,
        "Cancelar", GTK_RESPONSE_CANCEL,
        "Salvar", GTK_RESPONSE_ACCEPT,
        NULL
    );

    GtkWidget *content =
        gtk_dialog_get_content_area(GTK_DIALOG(dialog));

    GtkWidget *grid = gtk_grid_new();

    gtk_grid_set_row_spacing(GTK_GRID(grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 12);
    gtk_container_set_border_width(GTK_CONTAINER(grid), 12);

    gtk_container_add(GTK_CONTAINER(content), grid);

    const char *labels[] = {
        "Titulo",
        "Genero",
        "Certificado",
        "Diretor",
        "Ano",
        "Duracao",
        "Votos",
        "Nota IMDb"
    };

    GtkWidget **entries = g_new0(GtkWidget *, 8);

    for (int i = 0; i < 8; i++) {
        GtkWidget *label = gtk_label_new(labels[i]);
        entries[i] = gtk_entry_new();

        gtk_widget_set_hexpand(entries[i], TRUE);

        gtk_grid_attach(
            GTK_GRID(grid),
            label,
            0, i, 1, 1
        );

        gtk_grid_attach(
            GTK_GRID(grid),
            entries[i],
            1, i, 1, 1
        );
    }

    if (editing) {
        gtk_entry_set_text(
            GTK_ENTRY(entries[0]), movie->title
        );

        gtk_entry_set_text(
            GTK_ENTRY(entries[1]), movie->genre
        );

        gtk_entry_set_text(
            GTK_ENTRY(entries[2]), movie->certificate
        );

        gtk_entry_set_text(
            GTK_ENTRY(entries[3]), movie->director
        );

        char buffer[64];

        snprintf(buffer, sizeof(buffer), "%d", movie->year);
        gtk_entry_set_text(GTK_ENTRY(entries[4]), buffer);

        snprintf(buffer, sizeof(buffer), "%d", movie->runtime);
        gtk_entry_set_text(GTK_ENTRY(entries[5]), buffer);

        snprintf(buffer, sizeof(buffer), "%d", movie->votes);
        gtk_entry_set_text(GTK_ENTRY(entries[6]), buffer);

        snprintf(buffer, sizeof(buffer), "%.1f", movie->rating);
        gtk_entry_set_text(GTK_ENTRY(entries[7]), buffer);
    }

    g_object_set_data_full(
        G_OBJECT(dialog),
        "entries",
        entries,
        g_free
    );

    gtk_widget_show_all(dialog);

    return dialog;
}

static gboolean read_movie_form(
    GtkWidget *dialog,
    Movie *movie
) {
    GtkWidget **entries =
        g_object_get_data(G_OBJECT(dialog), "entries");

    if (entries == NULL)
        return FALSE;

    const char *values[4];

    for (int i = 0; i < 4; i++) {
        values[i] = gtk_entry_get_text(GTK_ENTRY(entries[i]));

        if (strlen(values[i]) == 0)
            return FALSE;

        if (strlen(values[i]) >= MAX_STR)
            return FALSE;
    }

    strcpy(movie->title, values[0]);
    strcpy(movie->genre, values[1]);
    strcpy(movie->certificate, values[2]);
    strcpy(movie->director, values[3]);

    char *end;

    const char *year =
        gtk_entry_get_text(GTK_ENTRY(entries[4]));

    const char *runtime =
        gtk_entry_get_text(GTK_ENTRY(entries[5]));

    const char *votes =
        gtk_entry_get_text(GTK_ENTRY(entries[6]));

    const char *rating =
        gtk_entry_get_text(GTK_ENTRY(entries[7]));

    errno = 0;
    long y = strtol(year, &end, 10);

    if (*year == '\0' || *end != '\0' ||
        errno == ERANGE || y < 0 || y > 9999)
        return FALSE;

    errno = 0;
    long r = strtol(runtime, &end, 10);

    if (*runtime == '\0' || *end != '\0' ||
        errno == ERANGE || r < 0 || r > 10000)
        return FALSE;

    errno = 0;
    long v = strtol(votes, &end, 10);

    if (*votes == '\0' || *end != '\0' ||
        errno == ERANGE || v < 0 || v > INT_MAX)
        return FALSE;

    errno = 0;
    float rating_value = strtof(rating, &end);

    if (*rating == '\0' || *end != '\0' ||
        errno == ERANGE ||
        rating_value < 0 || rating_value > 10)
        return FALSE;

    movie->year = (int)y;
    movie->runtime = (int)r;
    movie->votes = (int)v;
    movie->rating = rating_value;

    return TRUE;
}

/* =========================================================
   ADD MOVIE
   ========================================================= */

static void on_add(GtkButton *button, gpointer data) {
    (void)button;

    App *app = data;
    Movie movie = {0};

    int max_id = 0;

    for (size_t i = 0; i < app->catalog->size; i++) {
        if (app->catalog->movies[i].id > max_id)
            max_id = app->catalog->movies[i].id;
    }

    if (max_id == INT_MAX) {
        show_message(
            GTK_WINDOW(app->window),
            "Nao ha IDs disponiveis para um novo filme."
        );
        return;
    }

    movie.id = max_id + 1;

    GtkWidget *dialog =
        create_movie_form(GTK_WINDOW(app->window), &movie, FALSE);

    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        if (!read_movie_form(dialog, &movie)) {
            show_message(
                GTK_WINDOW(app->window),
                "Dados invalidos. Verifique os campos."
            );
        } else if (catalogInsert(app->catalog, movie) == CATALOG_OK) {
            refresh_table(app);
        } else {
            show_message(
                GTK_WINDOW(app->window),
                "Nao foi possivel cadastrar o filme."
            );
        }
    }

    gtk_widget_destroy(dialog);
}

/* =========================================================
   EDIT MOVIE
   ========================================================= */

static void on_edit(GtkButton *button, gpointer data) {
    (void)button;

    App *app = data;
    Movie movie;

    if (!get_selected_movie(app, &movie)) {
        show_message(
            GTK_WINDOW(app->window),
            "Selecione um filme primeiro."
        );
        return;
    }

    GtkWidget *dialog =
        create_movie_form(GTK_WINDOW(app->window), &movie, TRUE);

    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        if (!read_movie_form(dialog, &movie)) {
            show_message(
                GTK_WINDOW(app->window),
                "Dados invalidos. Verifique os campos."
            );
        } else if (
            catalogUpdate(app->catalog, movie.id, movie) == CATALOG_OK
        ) {
            refresh_table(app);
        } else {
            show_message(
                GTK_WINDOW(app->window),
                "Nao foi possivel atualizar o filme."
            );
        }
    }

    gtk_widget_destroy(dialog);
}

/* =========================================================
   DELETE MOVIE
   ========================================================= */

static void on_delete(GtkButton *button, gpointer data) {
    (void)button;

    App *app = data;
    Movie movie;

    if (!get_selected_movie(app, &movie)) {
        show_message(
            GTK_WINDOW(app->window),
            "Selecione um filme primeiro."
        );
        return;
    }

    GtkWidget *dialog = gtk_message_dialog_new(
        GTK_WINDOW(app->window),
        GTK_DIALOG_MODAL,
        GTK_MESSAGE_QUESTION,
        GTK_BUTTONS_YES_NO,
        "Deseja remover \"%s\"?",
        movie.title
    );

    int response = gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);

    if (response == GTK_RESPONSE_YES) {
        if (catalogRemove(app->catalog, movie.id) == CATALOG_OK) {
            refresh_table(app);
        } else {
            show_message(
                GTK_WINDOW(app->window),
                "Nao foi possivel remover o filme."
            );
        }
    }
}

/* =========================================================
   SEARCH
   ========================================================= */

static void on_search(GtkButton *button, gpointer user_data) {
    (void)button;

    App *app = user_data;

    const char *query = gtk_entry_get_text(
        GTK_ENTRY(app->search_entry)
    );

    if (query == NULL || query[0] == '\0') {
        show_message(
            GTK_WINDOW(app->window),
            "Digite um titulo ou ID para pesquisar."
        );
        return;
    }

    gchar *mode = gtk_combo_box_text_get_active_text(
        GTK_COMBO_BOX_TEXT(app->search_mode)
    );

    gchar *algorithm = gtk_combo_box_text_get_active_text(
        GTK_COMBO_BOX_TEXT(app->search_algorithm)
    );

    if (mode == NULL || algorithm == NULL) {
        g_free(mode);
        g_free(algorithm);
        return;
    }

    SearchStats stats = {0};

    /* -----------------------------------------------------
       SEARCH BY TITLE: PARTIAL AND CASE-INSENSITIVE
       ----------------------------------------------------- */

    if (strcmp(mode, "Titulo") == 0) {
        size_t n = app->catalog->size;

        if (n == 0) {
            display_movies(app, NULL, 0);
            show_message(
                GTK_WINDOW(app->window),
                "Catalogo vazio."
            );

            g_free(mode);
            g_free(algorithm);
            return;
        }

        Movie *matches = malloc(n * sizeof(Movie));

        if (matches == NULL) {
            show_message(
                GTK_WINDOW(app->window),
                "Erro de memoria durante a busca."
            );

            g_free(mode);
            g_free(algorithm);
            return;
        }

        size_t count = 0;
        size_t start = 0;

        /*
         * Search repeatedly from the position after
         * the previous match, collecting every result.
         */
        while (start < n) {
            ptrdiff_t found = linear_search_title_partial(
                &app->catalog->movies[start],
                n - start,
                query,
                &stats
            );

            if (found < 0)
                break;

            size_t position = start + (size_t)found;

            matches[count++] = app->catalog->movies[position];

            start = position + 1;
        }

        display_movies(app, matches, count);

        if (count == 0) {
            show_message(
                GTK_WINDOW(app->window),
                "Nenhum filme encontrado."
            );
        } else {
            char message[200];

            snprintf(
                message,
                sizeof(message),
                "%zu filme(s) encontrado(s).\nComparacoes: %llu",
                count,
                stats.comparisons
            );

            show_message(GTK_WINDOW(app->window), message);
        }

        free(matches);
    }

    /* -----------------------------------------------------
       SEARCH BY ID
       ----------------------------------------------------- */

    else {
        char *end;
        errno = 0;

        long id_value = strtol(query, &end, 10);

        if (*query == '\0' || *end != '\0' ||
            errno == ERANGE || id_value < 0 ||
            id_value > INT_MAX) {

            show_message(
                GTK_WINDOW(app->window),
                "Digite um ID numerico valido."
            );

            g_free(mode);
            g_free(algorithm);
            return;
        }

        int id = (int)id_value;
        ptrdiff_t pos = -1;

        Movie *sorted = NULL;
        const Movie *search_array = app->catalog->movies;
        size_t n = app->catalog->size;

        /*
         * Binary and interpolation search require
         * the array to be sorted by ID.
         */
        if (strcmp(algorithm, "Binaria") == 0 ||
            strcmp(algorithm, "Interpolacao") == 0) {

            sorted = copy_catalog(app->catalog);

            if (n > 0 && sorted == NULL) {
                show_message(
                    GTK_WINDOW(app->window),
                    "Erro de memoria durante a busca."
                );

                g_free(mode);
                g_free(algorithm);
                return;
            }

            if (sorted != NULL) {
                qsort(
                    sorted,
                    n,
                    sizeof(Movie),
                    compare_id
                );
            }

            search_array = sorted;
        }

        if (strcmp(algorithm, "Binaria") == 0) {
            pos = binary_search(
                search_array,
                n,
                id,
                &stats
            );
        } else if (strcmp(algorithm, "Interpolacao") == 0) {
            pos = interpolation_search(
                search_array,
                n,
                id,
                &stats
            );
        } else {
            pos = linear_search(
                search_array,
                n,
                id,
                &stats
            );
        }

        if (pos >= 0) {
            Movie result = search_array[pos];

            display_movies(app, &result, 1);

            char message[200];

            snprintf(
                message,
                sizeof(message),
                "Filme encontrado.\nComparacoes: %llu",
                stats.comparisons
            );

            show_message(GTK_WINDOW(app->window), message);
        } else {
            display_movies(app, NULL, 0);

            show_message(
                GTK_WINDOW(app->window),
                "Nenhum filme encontrado."
            );
        }

        free(sorted);
    }

    g_free(mode);
    g_free(algorithm);
}

/* =========================================================
   SHOW ALL MOVIES
   ========================================================= */

static void on_show_all(GtkButton *button, gpointer data) {
    (void)button;

    refresh_table(data);
}

/* =========================================================
   SORT
   ========================================================= */

static void on_sort(GtkButton *button, gpointer data) {
    (void)button;

    App *app = data;

    if (app->catalog->size == 0)
        return;

    gchar *algorithm =
        gtk_combo_box_text_get_active_text(
            GTK_COMBO_BOX_TEXT(app->sort_algorithm)
        );

    gchar *criterion =
        gtk_combo_box_text_get_active_text(
            GTK_COMBO_BOX_TEXT(app->sort_criteria)
        );

    if (algorithm == NULL || criterion == NULL) {
        g_free(algorithm);
        g_free(criterion);
        return;
    }

    SortCriteria criteria = SORT_BY_ID;

    if (strcmp(criterion, "Nota") == 0)
        criteria = SORT_BY_RATING;
    else if (strcmp(criterion, "Ano") == 0)
        criteria = SORT_BY_YEAR;
    else if (strcmp(criterion, "Votos") == 0)
        criteria = SORT_BY_VOTES;
    else if (strcmp(criterion, "Titulo") == 0)
        criteria = SORT_BY_TITLE;

    Movie *copy = copy_catalog(app->catalog);

    if (copy == NULL) {
        g_free(algorithm);
        g_free(criterion);
        return;
    }

    SortStats stats = {0};

    if (strcmp(algorithm, "Insertion Sort") == 0) {
        insertion_sort(
            copy,
            app->catalog->size,
            criteria,
            &stats
        );
    } else if (strcmp(algorithm, "Quick Sort") == 0) {
        quick_sort_random_pivot(
            copy,
            app->catalog->size,
            criteria,
            &stats
        );
    } else if (strcmp(algorithm, "Heap Sort") == 0) {
        heap_sort(
            copy,
            app->catalog->size,
            criteria,
            &stats
        );
    }

    display_movies(app, copy, app->catalog->size);

    char message[200];

    snprintf(
        message,
        sizeof(message),
        "Ordenacao concluida.\nComparacoes: %llu\nMovimentacoes: %llu",
        stats.comparisons,
        stats.movements
    );

    show_message(GTK_WINDOW(app->window), message);

    free(copy);
    g_free(algorithm);
    g_free(criterion);
}

/* =========================================================
   SEARCH MODE
   ========================================================= */

static void on_search_mode_changed(
    GtkComboBox *combo,
    gpointer data
) {
    App *app = data;

    gchar *mode = gtk_combo_box_text_get_active_text(
        GTK_COMBO_BOX_TEXT(combo)
    );

    if (mode == NULL)
        return;

    gtk_combo_box_text_remove_all(
        GTK_COMBO_BOX_TEXT(app->search_algorithm)
    );

    if (strcmp(mode, "ID") == 0) {
        gtk_combo_box_text_append_text(
            GTK_COMBO_BOX_TEXT(app->search_algorithm),
            "Linear"
        );

        gtk_combo_box_text_append_text(
            GTK_COMBO_BOX_TEXT(app->search_algorithm),
            "Binaria"
        );

        gtk_combo_box_text_append_text(
            GTK_COMBO_BOX_TEXT(app->search_algorithm),
            "Interpolacao"
        );
    } else {
        gtk_combo_box_text_append_text(
            GTK_COMBO_BOX_TEXT(app->search_algorithm),
            "Linear"
        );
    }

    gtk_combo_box_set_active(
        GTK_COMBO_BOX(app->search_algorithm),
        0
    );

    g_free(mode);
}

/* =========================================================
   BUTTON CREATION
   ========================================================= */

static GtkWidget *make_button(
    const char *label,
    GCallback callback,
    App *app
) {
    GtkWidget *button = gtk_button_new_with_label(label);

    g_signal_connect(
        button,
        "clicked",
        callback,
        app
    );

    return button;
}

/* =========================================================
   GUI INITIALIZATION
   ========================================================= */

void gui_start(int argc, char **argv, Catalog *catalog) {
    gtk_init(&argc, &argv);

    App app = {0};
    app.catalog = catalog;

    app.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);

    gtk_window_set_title(
        GTK_WINDOW(app.window),
        "Streaming Catalog"
    );

    gtk_window_set_default_size(
        GTK_WINDOW(app.window),
        1050,
        650
    );

    gtk_container_set_border_width(
        GTK_CONTAINER(app.window),
        12
    );

    g_signal_connect(
        app.window,
        "destroy",
        G_CALLBACK(gtk_main_quit),
        NULL
    );

    GtkWidget *main_box =
        gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);

    gtk_container_add(
        GTK_CONTAINER(app.window),
        main_box
    );

    /* TITLE */

    GtkWidget *title = gtk_label_new(NULL);

    gtk_label_set_markup(
        GTK_LABEL(title),
        "<span size='xx-large' weight='bold'>Streaming Catalog</span>"
    );

    gtk_box_pack_start(
        GTK_BOX(main_box),
        title,
        FALSE,
        FALSE,
        5
    );

    /* SEARCH AREA */

    GtkWidget *search_box =
        gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);

    app.search_entry = gtk_entry_new();

    gtk_entry_set_placeholder_text(
        GTK_ENTRY(app.search_entry),
        "Pesquisar filme..."
    );

    app.search_mode = gtk_combo_box_text_new();

    gtk_combo_box_text_append_text(
        GTK_COMBO_BOX_TEXT(app.search_mode),
        "ID"
    );

    gtk_combo_box_text_append_text(
        GTK_COMBO_BOX_TEXT(app.search_mode),
        "Titulo"
    );

    gtk_combo_box_set_active(
        GTK_COMBO_BOX(app.search_mode),
        0
    );

    app.search_algorithm = gtk_combo_box_text_new();

    gtk_combo_box_text_append_text(
        GTK_COMBO_BOX_TEXT(app.search_algorithm),
        "Linear"
    );

    gtk_combo_box_text_append_text(
        GTK_COMBO_BOX_TEXT(app.search_algorithm),
        "Binaria"
    );

    gtk_combo_box_text_append_text(
        GTK_COMBO_BOX_TEXT(app.search_algorithm),
        "Interpolacao"
    );

    gtk_combo_box_set_active(
        GTK_COMBO_BOX(app.search_algorithm),
        0
    );

    g_signal_connect(
        app.search_mode,
        "changed",
        G_CALLBACK(on_search_mode_changed),
        &app
    );

    gtk_box_pack_start(
        GTK_BOX(search_box),
        app.search_entry,
        TRUE,
        TRUE,
        0
    );

    gtk_box_pack_start(
        GTK_BOX(search_box),
        app.search_mode,
        FALSE,
        FALSE,
        0
    );

    gtk_box_pack_start(
        GTK_BOX(search_box),
        app.search_algorithm,
        FALSE,
        FALSE,
        0
    );

    gtk_box_pack_start(
        GTK_BOX(search_box),
        make_button(
            "Buscar",
            G_CALLBACK(on_search),
            &app
        ),
        FALSE,
        FALSE,
        0
    );

    gtk_box_pack_start(
        GTK_BOX(search_box),
        make_button(
            "Mostrar todos",
            G_CALLBACK(on_show_all),
            &app
        ),
        FALSE,
        FALSE,
        0
    );

    gtk_box_pack_start(
        GTK_BOX(main_box),
        search_box,
        FALSE,
        FALSE,
        0
    );

    /* MOVIE TABLE */

    app.store = gtk_list_store_new(
        NUM_COLS,
        G_TYPE_INT,
        G_TYPE_STRING,
        G_TYPE_INT,
        G_TYPE_STRING,
        G_TYPE_FLOAT,
        G_TYPE_STRING
    );

    app.tree = gtk_tree_view_new_with_model(
        GTK_TREE_MODEL(app.store)
    );

    add_column(app.tree, "ID", COL_ID);
    add_column(app.tree, "Titulo", COL_TITLE);
    add_column(app.tree, "Ano", COL_YEAR);
    add_column(app.tree, "Genero", COL_GENRE);
    add_column(app.tree, "Nota", COL_RATING);
    add_column(app.tree, "Diretor", COL_DIRECTOR);

    GtkWidget *scroll =
        gtk_scrolled_window_new(NULL, NULL);

    gtk_widget_set_vexpand(scroll, TRUE);

    gtk_container_add(
        GTK_CONTAINER(scroll),
        app.tree
    );

    gtk_box_pack_start(
        GTK_BOX(main_box),
        scroll,
        TRUE,
        TRUE,
        0
    );

    /* CRUD BUTTONS */

    GtkWidget *actions =
        gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);

    gtk_box_pack_start(
        GTK_BOX(actions),
        make_button("Adicionar", G_CALLBACK(on_add), &app),
        FALSE,
        FALSE,
        0
    );

    gtk_box_pack_start(
        GTK_BOX(actions),
        make_button("Editar", G_CALLBACK(on_edit), &app),
        FALSE,
        FALSE,
        0
    );

    gtk_box_pack_start(
        GTK_BOX(actions),
        make_button("Excluir", G_CALLBACK(on_delete), &app),
        FALSE,
        FALSE,
        0
    );

    gtk_box_pack_start(
        GTK_BOX(main_box),
        actions,
        FALSE,
        FALSE,
        0
    );

    /* SORT AREA */

    GtkWidget *sort_box =
        gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);

    app.sort_algorithm = gtk_combo_box_text_new();

    gtk_combo_box_text_append_text(
        GTK_COMBO_BOX_TEXT(app.sort_algorithm),
        "Insertion Sort"
    );

    gtk_combo_box_text_append_text(
        GTK_COMBO_BOX_TEXT(app.sort_algorithm),
        "Quick Sort"
    );

    gtk_combo_box_text_append_text(
        GTK_COMBO_BOX_TEXT(app.sort_algorithm),
        "Heap Sort"
    );

    gtk_combo_box_set_active(
        GTK_COMBO_BOX(app.sort_algorithm),
        0
    );

    app.sort_criteria = gtk_combo_box_text_new();

    const char *criteria[] = {
        "Nota",
        "Ano",
        "Votos",
        "Titulo",
        "ID"
    };

    for (size_t i = 0; i < 5; i++) {
        gtk_combo_box_text_append_text(
            GTK_COMBO_BOX_TEXT(app.sort_criteria),
            criteria[i]
        );
    }

    gtk_combo_box_set_active(
        GTK_COMBO_BOX(app.sort_criteria),
        0
    );

    gtk_box_pack_start(
        GTK_BOX(sort_box),
        gtk_label_new("Ordenar por:"),
        FALSE,
        FALSE,
        0
    );

    gtk_box_pack_start(
        GTK_BOX(sort_box),
        app.sort_criteria,
        FALSE,
        FALSE,
        0
    );

    gtk_box_pack_start(
        GTK_BOX(sort_box),
        app.sort_algorithm,
        FALSE,
        FALSE,
        0
    );

    gtk_box_pack_start(
        GTK_BOX(sort_box),
        make_button(
            "Ordenar",
            G_CALLBACK(on_sort),
            &app
        ),
        FALSE,
        FALSE,
        0
    );

    gtk_box_pack_start(
        GTK_BOX(main_box),
        sort_box,
        FALSE,
        FALSE,
        0
    );

    /* START */

    refresh_table(&app);

    gtk_widget_show_all(app.window);

    gtk_main();

    g_object_unref(app.store);
}
