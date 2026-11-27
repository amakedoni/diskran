#ifndef RBTREE_H
#define RBTREE_H

#include <stdint.h>

typedef struct Node {
    char *key;
    uint64_t value;
    int red;
    struct Node *left;
    struct Node *right;
} Node;

Node *search(Node *root, const char *key);
Node *add(Node *root, const char *key, uint64_t value, int *result);
Node *removeKey(Node *root, const char *key, int *result);
void clear(Node *root);
void save(Node *root, const char *path);
Node *load(Node *root, const char *path);

#endif
