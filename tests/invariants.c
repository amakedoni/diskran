#include "rbtree.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

int blackHeight(Node *node, const char *min, const char *max, int *count) {
    if (node == NULL) {
        return 1;
    }

    *count += 1;
    assert(min == NULL || strcmp(min, node->key) < 0);
    assert(max == NULL || strcmp(node->key, max) < 0);
    assert(node->right == NULL || !node->right->red);
    if (node->red) {
        assert(node->left == NULL || !node->left->red);
    }

    int left = blackHeight(node->left, min, node->key, count);
    int right = blackHeight(node->right, node->key, max, count);
    assert(left == right);
    return left + !node->red;
}

int main(void) {
    Node *root = NULL;
    int present[512] = {0};
    int size = 0;
    int result;

#ifndef ORIGINAL
    root = removeKey(root, "missing", &result);
    assert(root == NULL && result == 0);
#endif

    srand(2026);
    for (int i = 0; i < 20000; i++) {
        int index = i;
        if (i >= 512) {
            index = rand() % 512;
        }

        char key[3] = {'a' + index / 26, 'a' + index % 26, '\0'};
        if (i < 512 || rand() % 2 == 0) {
            root = add(root, key, index, &result);
            assert(result == !present[index]);
            size += result;
            present[index] = 1;
        } else {
#ifdef ORIGINAL
            if (search(root, key) != NULL) {
                root = removeKey(root, key);
            }
#else
            root = removeKey(root, key, &result);
            assert(result == present[index]);
#endif
            size -= present[index];
            present[index] = 0;
        }

        Node *found = search(root, key);
        assert((found != NULL) == present[index]);
        if (found != NULL) {
            assert(found->value == (uint64_t)index);
        }
        assert(root == NULL || !root->red);
        int count = 0;
        blackHeight(root, NULL, NULL, &count);
        assert(count == size);
    }

    printf("Tree invariants OK after 20000 operations; sizeof(Node) = %zu\n", sizeof(Node));
    clear(root);
    return 0;
}
