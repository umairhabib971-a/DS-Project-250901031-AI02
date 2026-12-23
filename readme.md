# Cricket Player & Match Stats Explorer

Data Structures semester project, Fall 2026
**Student:** M. Umair Habib· **Reg. No.:** 250901031· **Section:** AI02

This project answers everyday cricket questions on real data: *What is a player's T20I average? Who has scored the most runs? Which batters average between 40 and 50?* It solves the same problem three times, with a **dynamic array**, a **linked list** and a **binary search tree**, and benchmarks them against each other to see which one actually holds up as the data grows.

## Problem

Keep one record per player (name, innings, runs, balls faced, times out) and support:

| Operation | What it does |
|---|---|
| Search | Find a player by name (suggests similar names if there is no exact match) |
| Add innings | Update a player's totals, creating the player if new |
| Remove innings | Undo an innings; the player is deleted when no innings are left |
| Top by runs | List the top N run-scorers |
| Average range | List players whose average is between A and B (with a minimum-innings filter) |

## Data structures compared

| File | Structure | How it works |
|---|---|---|
| `src/dynamic_array.cpp` | Dynamic array | Kept sorted by name, binary search, doubles its capacity when full, merge sort for ranking |
| `src/linked_list.cpp` | Singly linked list | New players linked at the head, linear search, linked-list merge sort for ranking |
| `src/bst.cpp` | Binary search tree | Ordered by name; a temporary tree ordered by runs/average is used for ranking and range queries |

All three files share the same loader and menu, so only the data structure changes between them. The core logic is written from scratch: no `std::vector`, `std::list`, `std::map` or `std::sort`.

## Dataset

Real ball-by-ball data for every T20 International (men's and women's) from [Cricsheet](https://cricsheet.org), released under the ODC-By licence.

| | |
|---|---|
| Matches | 5,929 |
| Deliveries (rows) | 1,338,813 |
| Player-innings | 94,788 |
| Distinct players | 7,047 |

Cricsheet provides one CSV per match; these were joined into a single `all_matches.csv`. The full file is 187 MB, which is too large for GitHub, so the repository holds a zipped copy (`data/all_matches.zip`, about 11 MB).

## Repository structure


├── README.md
├── .gitignore
├── src/            dynamic_array.cpp, linked_list.cpp, bst.cpp
├── data/           all_matches.zip, CRICSHEET_LICENSE.txt
├── benchmarks/     benchmark CSV results


## Build and run

You need a C++17 compiler (g++ / MinGW on Windows).

1. Unzip `data/all_matches.zip` and put `all_matches.csv` in the repository's top folder (the folder you run the programs from).
2. Compile:


g++ -O2 -std=c++17 src/dynamic_array.cpp -o dynamic_array
g++ -O2 -std=c++17 src/linked_list.cpp -o linked_list
g++ -O2 -std=c++17 src/bst.cpp -o bst

3. Run any of them from the top folder (on Windows: `bst.exe`):

The dataset loads automatically and the menu appears:

```
Loaded 1338813 deliveries, 94788 innings, 7047 players

1. Reload data
2. Search a player
3. Add an innings
4. Remove an innings
5. Top players by runs
6. Players with average in a range
7. Run benchmark (N = 10k, 25k, 50k, 100k)
0. Exit
```

Quick check: searching `V Kohli` should show 113 innings, 3,969 runs and an average of 48.40 in all three programs.

## Benchmark

Option 7 builds a fresh structure at N = 10,000, 25,000, 50,000 and 100,000 players and runs 10,000 mixed operations on each (50% search, 25% insert, 22% remove, 2% range query, 1% top list). Every operation is timed separately. A fixed random seed means all three programs perform exactly the same operations. The real data has only about 7,000 players, so the benchmark uses generated players to reach 100k.

Each program writes its own result file (`benchmark_dynamic_array.csv`, `benchmark_linked_list.csv`, `benchmark_bst.csv`). To draw the graphs, put the three files in `benchmarks/` and run:



### Results at N = 100,000

| Operation | Dynamic array | Linked list | BST |
|---|---|---|---|
| Build (insert 100k players) | 52,643 ms | 20.6 ms | 69.8 ms |
| Search | **1.11 µs** | 1,124.3 µs | 1.74 µs |
| Insert new player | 2,090.5 µs | **0.93 µs** | 1.18 µs |
| Remove player | 1,038.3 µs | 1,150.5 µs | **1.94 µs** |
| Average range query | 1.92 ms | **1.86 ms** | 57.8 ms |
| Top 10 by runs | **29.6 ms** | 35.9 ms | 64.3 ms |
| Memory (structure) | 6.00 MB | 5.36 MB | 6.12 MB |

Measured on my laptop (Intel Core i7 vPro, 8th generation, Windows, g++ with `-O2`). Numbers will differ on other machines, but the pattern should not. (The linked list's fast insert only appears here because the benchmark links new players at the head without searching first; in the real program, adding an innings searches first.)

### Verdict

- **Best overall: BST.** Search, insert and delete are all O(log n), and they stayed below 2 µs up to 100k players.
- **Worst overall: linked list.** Search and delete are O(n); at 100k it searches about 650 times slower than the BST.
- **Dynamic array:** the fastest for searching, but every insert shifts elements, so building 100k players took about 53 seconds. It only makes sense for data that rarely changes.
- **The BST's weak spot:** range and top-N queries rebuild a temporary tree on every call, which makes them the slowest of the three. For these plain scans the array and the list are close, and the list is even slightly faster on range queries. A self-balancing tree (AVL) and a second permanently maintained index would fix this.

The full analysis, including complexity derivations and crossover points, is in technical report.

## Credits

- Data: [Cricsheet](https://cricsheet.org), ODC-By licence (see `data/CRICSHEET_LICENSE.txt`).
- Use of AI tools is declared in Section 6 of the technical report.
