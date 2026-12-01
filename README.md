# LinkHash: URL Shortener in C

A menu-driven URL shortener written in C for **CSE207: Data Structure** (East West University, Fall 2026).
It converts a long URL into a unique six-character code and retrieves the original URL from that code,
using a **hash table** with **linked-list collision handling** (separate chaining).

**Author:** Md Towfiq Bin Towhid (ID 2025-2-60-203), Team 9

## Features

- Shorten a URL into a 6-character Base62 code (for example `https://www.ewubd.edu/` → `FtZMmd`)
- Retrieve the original URL from its short code in average O(1) time
- Detect duplicate URLs and reuse their existing code
- Handle short-code collisions with deterministic probing
- Handle bucket collisions with linked lists (no mapping is ever overwritten)
- Show all stored mappings with their bucket numbers
- Show hash-table statistics: used buckets, collision nodes, longest chain, load factor
- Delete a mapping by unlinking its node from the bucket's linked list
- Undo the last add or delete using a stack (LIFO)
- Show the 5 most recent actions using a circular queue (FIFO)
- Validate all input and free all dynamic memory on exit

## Data Structures

| Structure | Use |
|---|---|
| Hash table (`Node *hashTable[101]`) | Fast lookup by short code |
| Singly linked list (one per bucket) | Stores all mappings that fall into the same bucket |
| `struct Node { shortCode, longURL, next }` | One code–URL mapping |
| Stack (linked list of `UndoRecord`) | Undo the most recent add or delete |
| Circular queue (array of 5 entries) | Recent activity history |

Hash function: 64-bit **FNV-1a**. Code format: **Base62** (`0-9`, `A-Z`, `a-z`), 62^6 ≈ 56.8 billion possible codes.

## Requirements

- Any C compiler that supports C11: GCC, Clang, or MinGW on Windows
- No external libraries (only the C standard library)

## How to Build and Run

```
gcc -Wall -Wextra -std=c11 -D__USE_MINGW_ANSI_STDIO=1 -o linkhash main.c
./linkhash          # Linux / macOS
linkhash.exe        # Windows
```

You can also open `main.c` in Code::Blocks, Dev-C++ or VS Code and choose Build and Run.

## Menu

```
1. Shorten a new URL
2. Retrieve URL using short code
3. Display all stored mappings
4. Show hash-table statistics
5. Delete a short code
6. Undo last add/delete
7. Show recent activity
8. Exit
```

## Testing

The `tests` folder contains 27 input files covering 28 test cases (normal use, edge cases and invalid input).
Run any test like this:

```
Get-Content tests\T20_bucket_collision.txt | .\linkhash.exe   # Windows PowerShell
./linkhash < tests/T20_bucket_collision.txt       # Linux / macOS
```

Expected results for every test are listed in [`tests/EXPECTED_RESULTS.md`](tests/EXPECTED_RESULTS.md).

## Complexity

| Operation | Average | Worst |
|---|---|---|
| Retrieve by code | O(1 + α) | O(n) |
| Insert mapping | O(1) | O(1) |
| Delete by code | O(1 + α) | O(n) |
| Undo (stack push/pop) | O(1) | O(1) |
| History (queue add) | O(1) | O(1) |
| Duplicate-URL check | O(n + m) | O(n + m) |
| Display / free all | O(n + m) | O(n + m) |

n = stored mappings, m = 101 buckets, α = n / m (load factor).

## Limitations

- Mappings are kept in memory only and are lost on exit
- Fixed table size (no resizing)
- Short codes are case-sensitive
