#include "rbtree.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <inttypes.h>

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
