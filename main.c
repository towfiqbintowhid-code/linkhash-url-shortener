/*
 * LinkHash: A Hash-Table-Based URL Shortener in C
 * ------------------------------------------------
 * Course   : CSE207 Data Structure, East West University
 * Author   : Md Towfiq Bin Towhid (ID 2025-2-60-203), Team 9
 *
 * What it does:
 *   - Converts a long URL into a unique 6-character Base62 short code.
 *   - Stores code -> URL mappings in a hash table of 101 buckets.
 *   - Resolves bucket collisions with linked lists (separate chaining).
 *   - Retrieves the original URL from its short code in average O(1) time.
 *   - Deletes a mapping by unlinking its node from the bucket's linked list.
 *   - Undoes the last add or delete using a stack (LIFO).
 *   - Keeps the 5 most recent actions in a circular queue (FIFO).
 *
 * Build : gcc -Wall -Wextra -std=c11 -o linkhash main.c
 * Run   : ./linkhash   (Windows: linkhash.exe)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <ctype.h>

#define TABLE_SIZE 101
#define CODE_LENGTH 6
#define MAX_URL_LENGTH 2048
#define MAX_INPUT 4096

typedef struct Node {
    char shortCode[CODE_LENGTH + 1];
    char *longURL;
    struct Node *next;
} Node;

static Node *hashTable[TABLE_SIZE] = {NULL};
static size_t totalMappings = 0;

/* ---------- Undo stack (LIFO), built as a linked list ---------- */
#define ACTION_ADD 1
#define ACTION_DELETE 2

typedef struct UndoRecord {
    int action;                       /* ACTION_ADD or ACTION_DELETE */
    char shortCode[CODE_LENGTH + 1];
    char *longURL;                    /* heap copy, needed to undo a delete */
    struct UndoRecord *next;          /* record below this one */
} UndoRecord;

static UndoRecord *undoTop = NULL;    /* top of the stack */

/* ---------- Recent activity queue (FIFO), circular array ---------- */
#define HISTORY_SIZE 5
#define HISTORY_TEXT 64

static char historyQueue[HISTORY_SIZE][HISTORY_TEXT];
static int historyFront = 0;          /* index of the oldest entry */
static int historyCount = 0;          /* number of entries stored */

/* FNV-1a: small, fast and deterministic string hash. */
static uint64_t hashString(const char *text) {
    uint64_t hash = 1469598103934665603ULL;
    while (*text) {
        hash ^= (unsigned char)(*text++);
        hash *= 1099511628211ULL;
    }
    return hash;
}

/* Hash the short code to choose a bucket in the table. */
static size_t bucketIndex(const char *shortCode) {
    return (size_t)(hashString(shortCode) % TABLE_SIZE);
}

/* Make a heap copy without depending on non-standard strdup(). */
static char *copyString(const char *source) {
    size_t length = strlen(source) + 1;
    char *copy = (char *)malloc(length);
    if (copy != NULL) {
        memcpy(copy, source, length);
    }
    return copy;
}

static void removeNewline(char *text) {
    text[strcspn(text, "\r\n")] = '\0';
}

static void trimSpaces(char *text) {
    char *start = text;
    while (isspace((unsigned char)*start)) {
        start++;
    }

    if (start != text) {
        memmove(text, start, strlen(start) + 1);
    }

    size_t length = strlen(text);
    while (length > 0 && isspace((unsigned char)text[length - 1])) {
        text[length - 1] = '\0';
        length--;
    }
}

/* Basic check so accidental blank/invalid input is rejected. */
static int looksLikeURL(const char *url) {
    if (url == NULL || *url == '\0') {
        return 0;
    }
    return strncmp(url, "http://", 7) == 0 || strncmp(url, "https://", 8) == 0;
}

/* Convert a 64-bit value into a fixed-length Base62 short code. */
static void base62Encode(uint64_t value, char output[CODE_LENGTH + 1]) {
    static const char alphabet[] =
        "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";

    for (int i = CODE_LENGTH - 1; i >= 0; --i) {
        output[i] = alphabet[value % 62ULL];
        value /= 62ULL;
    }
    output[CODE_LENGTH] = '\0';
}

/* Find a mapping by short code. Average O(1) with separate chaining. */
static Node *findByShortCode(const char *shortCode) {
    size_t index = bucketIndex(shortCode);
    Node *current = hashTable[index];

    while (current != NULL) {
        if (strcmp(current->shortCode, shortCode) == 0) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

/*
 * Find an existing long URL. This avoids generating a different code when
 * the same URL is entered twice. It is O(n), which is acceptable for this
 * simplified single-table educational version.
 */
static Node *findByLongURL(const char *longURL) {
    for (size_t i = 0; i < TABLE_SIZE; ++i) {
        Node *current = hashTable[i];
        while (current != NULL) {
            if (strcmp(current->longURL, longURL) == 0) {
                return current;
            }
            current = current->next;
        }
    }
    return NULL;
}

/*
 * Generate a unique code from the URL hash.
 * If a code collision occurs, a different deterministic probe value is tried.
 */
static void generateUniqueCode(const char *longURL,
                               char shortCode[CODE_LENGTH + 1]) {
    const uint64_t step = 0x9E3779B97F4A7C15ULL;
    uint64_t baseHash = hashString(longURL);
    uint64_t attempt = 0;

    do {
        uint64_t candidate = baseHash + attempt * step;
        base62Encode(candidate, shortCode);
        attempt++;
    } while (findByShortCode(shortCode) != NULL);
}

/* Insert at the head of a bucket's linked list (separate chaining). */
static int insertMapping(const char *shortCode, const char *longURL) {
    size_t index = bucketIndex(shortCode);

    Node *newNode = (Node *)malloc(sizeof(Node));
    if (newNode == NULL) {
        return 0;
    }

    newNode->longURL = copyString(longURL);
    if (newNode->longURL == NULL) {
        free(newNode);
        return 0;
    }

    strcpy(newNode->shortCode, shortCode);
    newNode->next = hashTable[index];
    hashTable[index] = newNode;
    totalMappings++;
    return 1;
}

/*
 * Delete a mapping: find the node in its bucket while remembering the
 * previous node, link previous -> next, then free the node.
 * Returns 1 if deleted, 0 if the code was not found.
 */
static int deleteMapping(const char *shortCode) {
    size_t index = bucketIndex(shortCode);
    Node *previous = NULL;
    Node *current = hashTable[index];

    while (current != NULL) {
        if (strcmp(current->shortCode, shortCode) == 0) {
            if (previous == NULL) {
                hashTable[index] = current->next;   /* removing the head */
            } else {
                previous->next = current->next;     /* skip over the node */
            }
            free(current->longURL);
            free(current);
            totalMappings--;
            return 1;
        }
        previous = current;
        current = current->next;
    }
    return 0;
}

/* Push one action on top of the undo stack. O(1). */
static void pushUndo(int action, const char *shortCode, const char *longURL) {
    UndoRecord *record = (UndoRecord *)malloc(sizeof(UndoRecord));
    if (record == NULL) {
        return;                       /* undo simply not available */
    }
    record->longURL = copyString(longURL);
    if (record->longURL == NULL) {
        free(record);
        return;
    }
    record->action = action;
    strcpy(record->shortCode, shortCode);
    record->next = undoTop;
    undoTop = record;
}

/* Pop the top record from the undo stack. Returns NULL if empty. O(1). */
static UndoRecord *popUndo(void) {
    UndoRecord *record = undoTop;
    if (record != NULL) {
        undoTop = record->next;
    }
    return record;
}

static void freeUndoStack(void) {
    while (undoTop != NULL) {
        UndoRecord *record = popUndo();
        free(record->longURL);
        free(record);
    }
}

/* Enqueue one line of history. When full, the oldest entry is dropped. */
static void addHistory(const char *action, const char *shortCode) {
    int rear;
    if (historyCount == HISTORY_SIZE) {
        historyFront = (historyFront + 1) % HISTORY_SIZE;   /* dequeue oldest */
        historyCount--;
    }
    rear = (historyFront + historyCount) % HISTORY_SIZE;
    snprintf(historyQueue[rear], HISTORY_TEXT, "%-8s %s", action, shortCode);
    historyCount++;
}

/* Add/shorten a URL and print the generated code. */
static void shortenURL(const char *longURL) {
    Node *existing = findByLongURL(longURL);
    if (existing != NULL) {
        printf("\nThis URL is already stored.\n");
        printf("Short code: %s\n", existing->shortCode);
        return;
    }

    char shortCode[CODE_LENGTH + 1];
    generateUniqueCode(longURL, shortCode);

    if (!insertMapping(shortCode, longURL)) {
        printf("\nError: memory allocation failed.\n");
        return;
    }

    pushUndo(ACTION_ADD, shortCode, longURL);
    addHistory("ADD", shortCode);

    printf("\nURL shortened successfully.\n");
    printf("Short code: %s\n", shortCode);
}

static void retrieveURL(const char *shortCode) {
    Node *result = findByShortCode(shortCode);

    if (result == NULL) {
        printf("\nNo URL was found for code '%s'.\n", shortCode);
    } else {
        printf("\nOriginal URL:\n%s\n", result->longURL);
        addHistory("SEARCH", shortCode);
    }
}

/* Menu option 5: delete a mapping and remember it for undo. */
static void deleteURL(const char *shortCode) {
    Node *target = findByShortCode(shortCode);

    if (target == NULL) {
        printf("\nNo URL was found for code '%s'. Nothing deleted.\n", shortCode);
        return;
    }

    pushUndo(ACTION_DELETE, target->shortCode, target->longURL);
    deleteMapping(shortCode);
    addHistory("DELETE", shortCode);
    printf("\nMapping '%s' deleted.\n", shortCode);
}

/* Menu option 6: undo the most recent add or delete (stack = LIFO). */
static void undoLastAction(void) {
    UndoRecord *record = popUndo();

    if (record == NULL) {
        printf("\nNothing to undo.\n");
        return;
    }

    if (record->action == ACTION_ADD) {
        deleteMapping(record->shortCode);
        printf("\nUndo: removed '%s' (the last added URL).\n", record->shortCode);
    } else if (findByShortCode(record->shortCode) != NULL) {
        printf("\nUndo failed: code '%s' is already in use.\n", record->shortCode);
    } else if (insertMapping(record->shortCode, record->longURL)) {
        printf("\nUndo: restored '%s' -> %s\n", record->shortCode, record->longURL);
    } else {
        printf("\nUndo failed: memory allocation failed.\n");
    }

    addHistory("UNDO", record->shortCode);
    free(record->longURL);
    free(record);
}

/* Menu option 7: print the queue from oldest (front) to newest (rear). */
static void displayHistory(void) {
    int i;
    if (historyCount == 0) {
        printf("\nNo recent activity yet.\n");
        return;
    }
    printf("\nRecent activity (oldest first, last %d kept)\n", HISTORY_SIZE);
    printf("------------------------------------------\n");
    for (i = 0; i < historyCount; ++i) {
        printf("%d. %s\n", i + 1, historyQueue[(historyFront + i) % HISTORY_SIZE]);
    }
}

static void displayAllMappings(void) {
    if (totalMappings == 0) {
        printf("\nNo mappings are stored yet.\n");
        return;
    }

    printf("\n%-8s %-12s %s\n", "Bucket", "Short Code", "Original URL");
    printf("--------------------------------------------------------------------------\n");

    for (size_t i = 0; i < TABLE_SIZE; ++i) {
        Node *current = hashTable[i];
        while (current != NULL) {
            printf("%-8zu %-12s %s\n", i, current->shortCode, current->longURL);
            current = current->next;
        }
    }

    printf("--------------------------------------------------------------------------\n");
    printf("Total mappings: %zu\n", totalMappings);
}

static void displayCollisionStats(void) {
    size_t usedBuckets = 0;
    size_t collisionNodes = 0;
    size_t longestChain = 0;

    for (size_t i = 0; i < TABLE_SIZE; ++i) {
        size_t chainLength = 0;
        Node *current = hashTable[i];

        while (current != NULL) {
            chainLength++;
            current = current->next;
        }

        if (chainLength > 0) {
            usedBuckets++;
            if (chainLength > 1) {
                collisionNodes += chainLength - 1;
            }
            if (chainLength > longestChain) {
                longestChain = chainLength;
            }
        }
    }

    printf("\nHash Table Statistics\n");
    printf("---------------------\n");
    printf("Table size       : %d\n", TABLE_SIZE);
    printf("Stored mappings  : %zu\n", totalMappings);
    printf("Used buckets     : %zu\n", usedBuckets);
    printf("Collision nodes  : %zu\n", collisionNodes);
    printf("Longest chain    : %zu\n", longestChain);
    printf("Load factor      : %.3f\n", (double)totalMappings / TABLE_SIZE);
}

static void freeHashTable(void) {
    for (size_t i = 0; i < TABLE_SIZE; ++i) {
        Node *current = hashTable[i];
        while (current != NULL) {
            Node *next = current->next;
            free(current->longURL);
            free(current);
            current = next;
        }
        hashTable[i] = NULL;
    }
    totalMappings = 0;
}

static void printMenu(void) {
    printf("\n========================================\n");
    printf("          URL SHORTENER SERVICE         \n");
    printf("========================================\n");
    printf("1. Shorten a new URL\n");
    printf("2. Retrieve URL using short code\n");
    printf("3. Display all stored mappings\n");
    printf("4. Show hash-table statistics\n");
    printf("5. Delete a short code\n");
    printf("6. Undo last add/delete\n");
    printf("7. Show recent activity\n");
    printf("8. Exit\n");
    printf("Choose an option: ");
}

int main(void) {
    char input[MAX_INPUT];

    while (1) {
        printMenu();

        if (fgets(input, sizeof(input), stdin) == NULL) {
            printf("\nInput ended. Exiting.\n");
            break;
        }

        removeNewline(input);
        trimSpaces(input);

        char *endPtr = NULL;
        long choice = strtol(input, &endPtr, 10);

        if (*input == '\0' || *endPtr != '\0') {
            printf("\nPlease enter a valid menu number.\n");
            continue;
        }

        switch (choice) {
            case 1:
                printf("Enter the long URL: ");
                if (fgets(input, sizeof(input), stdin) == NULL) {
                    printf("Input error.\n");
                    break;
                }
                removeNewline(input);
                trimSpaces(input);

                if (strlen(input) > MAX_URL_LENGTH) {
                    printf("URL is too long. Maximum supported length is %d characters.\n",
                           MAX_URL_LENGTH);
                } else if (!looksLikeURL(input)) {
                    printf("Please enter a URL beginning with http:// or https://\n");
                } else {
                    shortenURL(input);
                }
                break;

            case 2:
                printf("Enter the short code: ");
                if (fgets(input, sizeof(input), stdin) == NULL) {
                    printf("Input error.\n");
                    break;
                }
                removeNewline(input);
                trimSpaces(input);
                retrieveURL(input);
                break;

            case 3:
                displayAllMappings();
                break;

            case 4:
                displayCollisionStats();
                break;

            case 5:
                printf("Enter the short code to delete: ");
                if (fgets(input, sizeof(input), stdin) == NULL) {
                    printf("Input error.\n");
                    break;
                }
                removeNewline(input);
                trimSpaces(input);
                deleteURL(input);
                break;

            case 6:
                undoLastAction();
                break;

            case 7:
                displayHistory();
                break;

            case 8:
                freeHashTable();
                freeUndoStack();
                printf("\nAll dynamically allocated memory was released. Goodbye!\n");
                return 0;

            default:
                printf("\nInvalid option. Choose 1 to 8.\n");
        }
    }

    freeHashTable();
    freeUndoStack();
    return 0;
}
