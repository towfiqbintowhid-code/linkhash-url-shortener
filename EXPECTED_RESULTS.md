# Test Cases and Expected Results

Each `.txt` file in this folder is the exact keyboard input for one test.
Run a test by redirecting the file into the program:

```
Get-Content tests\T01_shorten_valid.txt | .\linkhash.exe   (Windows PowerShell)
linkhash.exe < tests\T01_shorten_valid.txt                  (Windows Command Prompt)
./linkhash < tests/T01_shorten_valid.txt        (Linux / macOS)
```

The input lines themselves are not shown on screen (they come from the file),
so you will see the prompts followed directly by the results.

| ID | File | What it tests | Expected result |
|---|---|---|---|
| T01 | T01_shorten_valid.txt | Shorten a valid URL | `URL shortened successfully.` `Short code: FtZMmd` |
| T02 | T02_retrieve_valid.txt | Retrieve a stored code | `Original URL: https://www.ewubd.edu/` |
| T03 | T03_duplicate_url.txt | Same URL twice | Second time: `This URL is already stored.` `Short code: FtZMmd` |
| T04 | T04_no_scheme.txt | URL without http/https | `Please enter a URL beginning with http:// or https://` |
| T05 | T05_ftp_scheme.txt | ftp:// URL | Same rejection message as T04 |
| T06 | T06_empty_url.txt | Empty URL | Same rejection message as T04 |
| T07 | T07_spaces_trimmed.txt | URL with spaces around it | Code `FtZMmd`; display shows the URL without spaces |
| T08 | T08_url_too_long.txt | 2,108-character URL | `URL is too long. Maximum supported length is 2048 characters.` |
| T09 | T09_unknown_code.txt | Code that does not exist | `No URL was found for code 'Q1tcQf'.` |
| T10 | T10_case_sensitive.txt | Correct code in wrong case | `No URL was found for code 'ftzmmd'.` |
| T11 | T11_empty_code.txt | Empty code | `No URL was found for code ''.` |
| T12, T13 | T12_T13_empty_table.txt | Display and statistics on an empty table | `No mappings are stored yet.` and all statistics 0, load factor 0.000 |
| T14 | T14_menu_letters.txt | Menu choice `abc` | `Please enter a valid menu number.` |
| T15 | T15_menu_out_of_range.txt | Menu choice `9` | `Invalid option. Choose 1 to 8.` |
| T16 | T16_menu_empty.txt | Empty menu choice | `Please enter a valid menu number.` |
| T17 | T17_menu_2x.txt | Menu choice `2x` | `Please enter a valid menu number.` |
| T18 | T18_menu_spaces.txt | Menu choice `  3  ` | Accepted as 3: `No mappings are stored yet.` |
| T19 | T19_input_ends.txt | Input ends without choosing Exit | `Input ended. Exiting.` |
| T20 | T20_bucket_collision.txt | Two codes in the same bucket | `ptJytG` and `C3cion` both in bucket 40; `Collision nodes : 1`; `ptJytG` is still retrieved |
| T21 | T21_load_test_301.txt | 301 different URLs | `Stored mappings : 301`, `Used buckets : 98`, `Collision nodes : 203`, `Longest chain : 7`, `Load factor : 2.980` |
| T23 | T23_delete_existing.txt | Delete a stored code, then search it | `Mapping 'FtZMmd' deleted.` then `No URL was found for code 'FtZMmd'.` |
| T24 | T24_delete_missing.txt | Delete a code that does not exist | `No URL was found for code 'ZZZZZZ'. Nothing deleted.` |
| T25 | T25_undo_add.txt | Undo the last added URL | `Undo: removed 'FtZMmd' (the last added URL).` then `No mappings are stored yet.` |
| T26 | T26_undo_delete.txt | Delete ptJytG, then undo | ptJytG is restored; display shows ptJytG and C3cion in bucket 40 |
| T27 | T27_undo_empty.txt | Undo with nothing to undo | `Nothing to undo.` |
| T28 | T28_history_queue.txt | 6 actions, then show history | 5 lines: SEARCH FtZMmd, ADD ptJytG, DELETE ptJytG, UNDO ptJytG, ADD C3cion (the oldest action was dropped) |
| T22 | (Linux only) | Memory leak check | `valgrind --leak-check=full ./linkhash < tests/T20_bucket_collision.txt` reports no leaks |
