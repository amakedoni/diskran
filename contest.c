#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#include <inttypes.h>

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

int isRed(Node *t) {
    return t != NULL && t->red;
}

Node *rotateLeft(Node *t) {
    Node *p = t->right;
    t->right = p->left;
    p->left = t;
    p->red = t->red;
    t->red = 1;
    return p;
}

Node *rotateRight(Node *t) {
    Node *p = t->left;
    t->left = p->right;
    p->right = t;
    p->red = t->red;
    t->red = 1;
    return p;
}

void changeColors(Node *t) {
    t->red = !t->red;
    t->left->red = !t->left->red;
    t->right->red = !t->right->red;
}

Node *balance(Node *t) {
    if (isRed(t->right)) {
        t = rotateLeft(t);
    }
    if (isRed(t->left) && isRed(t->left->left)) {
        t = rotateRight(t);
    }
    if (isRed(t->left) && isRed(t->right)) {
        changeColors(t);
    }
    return t;
}

Node *search(Node *t, const char *key) {
    while (t != NULL) {
        int cmp = strcmp(key, t->key);
        if (cmp == 0) {
            return t;
        } else if (cmp < 0) {
            t = t->left;
        } else {
            t = t->right;
        }
    }
    return NULL;
}

Node *insert(Node *t, const char *key, uint64_t value, int *result) {
    if (t == NULL) {
        t = malloc(sizeof(Node));
        if (t == NULL) {
            *result = -1;
            return NULL;
        }
        t->key = malloc(strlen(key) + 1);
        if (t->key == NULL) {
            free(t);
            *result = -1;
            return NULL;
        }
        strcpy(t->key, key);
        t->value = value;
        t->red = 1;
        t->left = NULL;
        t->right = NULL;
        *result = 1;
        return t;
    }

    int cmp = strcmp(key, t->key);
    if (cmp < 0) {
        t->left = insert(t->left, key, value, result);
    } else if (cmp > 0) {
        t->right = insert(t->right, key, value, result);
    } else {
        *result = 0;
        return t;
    }
    if (*result == 1) {
        t = balance(t);
    }
    return t;
}

Node *add(Node *root, const char *key, uint64_t value, int *result) {
    root = insert(root, key, value, result);
    if (root != NULL) {
        root->red = 0;
    }
    return root;
}

Node *erase(Node *t, const char *key) {
    if (strcmp(key, t->key) < 0) {
        if (!isRed(t->left) && !isRed(t->left->left)) {
            changeColors(t);
            if (isRed(t->right->left)) {
                t->right = rotateRight(t->right);
                t = rotateLeft(t);
                changeColors(t);
            }
        }
        t->left = erase(t->left, key);
    } else {
        if (isRed(t->left)) {
            t = rotateRight(t);
        }
        if (strcmp(key, t->key) == 0 && t->right == NULL) {
            free(t->key);
            free(t);
            return NULL;
        }
        if (!isRed(t->right) && !isRed(t->right->left)) {
            changeColors(t);
            if (isRed(t->left->left)) {
                t = rotateRight(t);
                changeColors(t);
            }
        }
        if (strcmp(key, t->key) == 0) {
            Node *p = t->right;
            while (p->left != NULL) {
                p = p->left;
            }
            char *oldKey = t->key;
            t->key = p->key;
            t->value = p->value;
            p->key = oldKey;
            t->right = erase(t->right, oldKey);
        } else {
            t->right = erase(t->right, key);
        }
    }
    return balance(t);
}

Node *removeKey(Node *root, const char *key, int *result) {
    if (search(root, key) == NULL) {
        *result = 0;
        return root;
    }

    *result = 1;
    if (!isRed(root->left) && !isRed(root->right)) {
        root->red = 1;
    }
    root = erase(root, key);
    if (root != NULL) {
        root->red = 0;
    }
    return root;
}

void clear(Node *t) {
    if (t != NULL) {
        clear(t->left);
        clear(t->right);
        free(t->key);
        free(t);
    }
}

int writeTree(FILE *f, Node *t) {
    if (t == NULL) {
        return 1;
    }
    uint16_t len = strlen(t->key);
    if (fwrite(&len, sizeof(len), 1, f) != 1 ||
        fwrite(t->key, 1, len, f) != len ||
        fwrite(&t->value, sizeof(t->value), 1, f) != 1) {
        return 0;
    }
    return writeTree(f, t->left) && writeTree(f, t->right);
}

void save(Node *root, const char *path) {
    FILE *f = fopen(path, "wb");
    if (f == NULL) {
        puts("ERROR: Cannot open file");
        return;
    }
    uint16_t end = 0;
    int ok = fwrite("RB", 1, 2, f) == 2 &&
             writeTree(f, root) && fwrite(&end, sizeof(end), 1, f) == 1;
    if (fclose(f) != 0) {
        ok = 0;
    }
    if (ok) {
        puts("OK");
    } else {
        puts("ERROR: Cannot save file");
    }
}

Node *load(Node *root, const char *path) {
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        if (errno == ENOENT) {
            clear(root);
            puts("OK");
            return NULL;
        }
        puts("ERROR: Cannot open file");
        return root;
    }

    Node *tree = NULL;
    char header[2];
    char key[257];
    uint16_t len;
    uint64_t value;
    size_t count = fread(header, 1, 2, f);
    int ok = count == 0 && feof(f);

    if (count == 2 && memcmp(header, "RB", 2) == 0) {
        while (fread(&len, sizeof(len), 1, f) == 1) {
            if (len == 0) {
                ok = fgetc(f) == EOF;
                break;
            }
            if (len > 256 || fread(key, 1, len, f) != len ||
                fread(&value, sizeof(value), 1, f) != 1) {
                break;
            }
            key[len] = '\0';
            int i = 0;
            while (i < len && key[i] >= 'a' && key[i] <= 'z') {
                i++;
            }
            if (i != len) {
                break;
            }
            int result;
            tree = add(tree, key, value, &result);
            if (result != 1) {
                break;
            }
        }
    }
    if (ferror(f)) {
        ok = 0;
    }
    if (fclose(f) != 0) {
        ok = 0;
    }
    if (ok) {
        clear(root);
        puts("OK");
        return tree;
    }
    clear(tree);
    puts("ERROR: Invalid file or memory error");
    return root;
}

void lower(char *s) {
    for (int i = 0; s[i] != '\0'; i++) {
        s[i] = tolower((unsigned char)s[i]);
    }
}

int main(void) {
    Node *root = NULL;
    char line[8192];
    char cmd[257];
    char key[257];
    char path[4096];
    uint64_t value;

    while (fgets(line, sizeof(line), stdin) != NULL) {
        if (sscanf(line, "%256s", cmd) != 1) {
            continue;
        }
        if (strcmp(cmd, "+") == 0) {
            if (sscanf(line, "%*s %256s %" SCNu64, key, &value) != 2) {
                puts("ERROR: Invalid input");
                continue;
            }
            lower(key);
            int result;
            root = add(root, key, value, &result);
            if (result == 1) {
                puts("OK");
            } else if (result == 0) {
                puts("Exist");
            } else {
                puts("ERROR: Not enough memory");
            }
        } else if (strcmp(cmd, "-") == 0) {
            if (sscanf(line, "%*s %256s", key) != 1) {
                puts("ERROR: Invalid input");
                continue;
            }
            lower(key);
            int result;
            root = removeKey(root, key, &result);
            if (result == 1) {
                puts("OK");
            } else {
                puts("NoSuchWord");
            }
        } else if (strcmp(cmd, "!") == 0) {
            if (sscanf(line, "%*s %256s %4095[^\r\n]", key, path) != 2) {
                puts("ERROR: Invalid input");
                continue;
            }
            if (strcmp(key, "Save") == 0) {
                save(root, path);
            } else if (strcmp(key, "Load") == 0) {
                root = load(root, path);
            } else {
                puts("ERROR: Unknown command");
            }
        } else {
            lower(cmd);
            Node *p = search(root, cmd);
            if (p != NULL) {
                printf("OK: %" PRIu64 "\n", p->value);
            } else {
                puts("NoSuchWord");
            }
        }
    }
    clear(root);
    return 0;
}
