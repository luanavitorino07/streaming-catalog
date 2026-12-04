
#include <stdint.h>
#include <stdlib.h>
#include <math.h>

#include "../tad/Hash.h"

size_t hash_bucket(const HashTable *t, int id) {
    uint32_t h = (uint32_t)id * 2654435761u;
    return (size_t)(h % t->capacity);
}

HashStatus hash_create(HashTable *t, size_t capacity) {
    if (t == NULL || capacity == 0)
        return HASH_INVALID_ARGUMENT;

    HashNode **buckets = calloc(capacity, sizeof(HashNode *));

    if (buckets == NULL)
        return HASH_MEMORY_ERROR;

    t->buckets = buckets;
    t->capacity = capacity;
    t->count = 0;
    t->collisions = 0;
    t->steps = 0;

    return HASH_OK;
}

void hash_destroy(HashTable *t) {
    if (t == NULL)
        return;

    if (t->buckets != NULL) {
        for (size_t i = 0; i < t->capacity; i++) {
            HashNode *node = t->buckets[i];

            while (node != NULL) {
                HashNode *next = node->next;
                free(node);
                node = next;
            }
        }

        free(t->buckets);
    }

    *t = (HashTable)HASH_TABLE_INIT;
}

HashStatus hash_insert(HashTable *t, int id, size_t pos) {
    if (t == NULL || t->buckets == NULL ||
        t->capacity == 0 || id < 0)
        return HASH_INVALID_ARGUMENT;

    size_t bucket = hash_bucket(t, id);

    for (HashNode *node = t->buckets[bucket];
         node != NULL;
         node = node->next) {

        if (node->id == id)
            return HASH_DUPLICATED_ID;
    }

    HashNode *new_node = malloc(sizeof(HashNode));

    if (new_node == NULL)
        return HASH_MEMORY_ERROR;

    if (t->buckets[bucket] != NULL)
        t->collisions++;

    new_node->id = id;
    new_node->pos = pos;
    new_node->next = t->buckets[bucket];

    t->buckets[bucket] = new_node;
    t->count++;

    return HASH_OK;
}

HashStatus hash_remove(HashTable *t, int id) {
    if (t == NULL || t->buckets == NULL ||
        t->capacity == 0 || id < 0)
        return HASH_INVALID_ARGUMENT;

    HashNode **current = &t->buckets[hash_bucket(t, id)];

    while (*current != NULL) {
        if ((*current)->id == id) {
            HashNode *removed = *current;

            *current = removed->next;
            free(removed);

            t->count--;
            return HASH_OK;
        }

        current = &(*current)->next;
    }

    return HASH_NOT_FOUND;
}

ptrdiff_t hash_search(HashTable *t, int id) {
    if (t == NULL || t->buckets == NULL ||
        t->capacity == 0 || id < 0)
        return -1;

    HashNode *node = t->buckets[hash_bucket(t, id)];

    while (node != NULL) {
        t->steps++;

        if (node->id == id)
            return (ptrdiff_t)node->pos;

        node = node->next;
    }

    return -1;
}

size_t hash_capacity_for(size_t n, double alpha) {
    if (!isfinite(alpha) || alpha <= 0.0 || alpha > 1.0)
        return 0;

    if (n == 0)
        return 1;

    return (size_t)ceil((double)n / alpha);
}

HashStatus hash_build(HashTable *t, const Catalog *c, double alpha) {
    if (t == NULL || c == NULL ||
        !isfinite(alpha) || alpha <= 0.0 || alpha > 1.0)
        return HASH_INVALID_ARGUMENT;

    size_t capacity = hash_capacity_for(c->size, alpha);

    if (capacity == 0)
        return HASH_INVALID_ARGUMENT;

    HashTable new_table = HASH_TABLE_INIT;

    HashStatus status = hash_create(&new_table, capacity);

    if (status != HASH_OK)
        return status;

    for (size_t i = 0; i < c->size; i++) {
        status = hash_insert(
            &new_table,
            c->movies[i].id,
            i
        );

        if (status != HASH_OK) {
            hash_destroy(&new_table);
            return status;
        }
    }

    hash_destroy(t);
    *t = new_table;

    return HASH_OK;
}

double hash_load_factor(const HashTable *t) {
    if (t == NULL || t->capacity == 0)
        return 0.0;

    return (double)t->count / (double)t->capacity;
}

void hash_reset_steps(HashTable *t) {
    if (t != NULL)
        t->steps = 0;
}
