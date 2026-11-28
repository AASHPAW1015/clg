# LRU Cache for a High-Traffic Application

An LRU (Least Recently Used) cache with O(1) expected `get` and `put`, built
from a **hash map + doubly linked list**, sitting in front of a slow on-disk
"database". It's demonstrated with an Instagram-style traffic simulation.

## Build and run

```bash
make                 # or: g++ -std=c++17 -O2 *.cpp -o lru
./lru                # interactive menu
./lru ps             # problem statement example
./lru test           # edge-case tests (18 checks)
./lru demo           # live Instagram simulation   (--fast, --capacity N, --requests N)
./lru sweep          # hit rate vs traffic skew
./lru bench          # no cache vs array vs LRU, with the database
./lru membench       # array vs LRU cost as capacity grows
./lru all            # everything except the live demo
```

Add `--plain` for output with no colours or redrawing. This is automatic when
output is redirected to a file. On Windows, build with MinGW (`g++`) and run in
Windows Terminal or PowerShell.

`accounts.txt` (1,000 accounts) is created automatically on the first run.

## Modules

| File(s) | Owner | What it does |
|---|---|---|
| `node.h` | Ashutosh | One cache entry: key, value, prev, next |
| `arena.h/.cpp` | Ashutosh | All C nodes allocated once; free list hands out slots |
| `dll.h/.cpp` | Ashutosh | Doubly linked list with sentinels: recency order |
| `cache_interface.h` | Ashutosh | Common `get`/`put` interface for both caches |
| `lru_cache.h/.cpp` | Ashutosh | **The LRU cache**: hash map + DLL |
| `service.h/.cpp` | Ashutosh | Cache-aside: try the cache, on a miss read the DB, then cache it |
| `stats.h`, `workload.h/.cpp`, `simulate.h/.cpp`, `main.cpp` | Ashutosh | Counters, traffic generator, demos, benchmarks, menu |
| `db.h/.cpp` | Kartik | Text-file database, full scan per lookup, read counter, seed file |
| `array_cache.h/.cpp` | Hazel | Simple array-based LRU cache (comparison baseline) |
| `display.h/.cpp` | Harsh | Terminal output: in-place frame redraw, tables, colours |

## How a request flows

```
Service::request(key)
  ├─ cache.get(key) found  → HIT: move node to front, return value   (no DB)
  └─ not found             → MISS: db.fetch(key)  (scans the file)
                              └─ cache.put(key, value)
                                   └─ full? evict tail node, reuse its arena slot
```

## Key design decisions

- **The cache is pure.** `LRUCache::get` returns -1 on a miss and never touches
  the DB. That keeps the PS example correct (`get(2)` must return -1). The DB
  fallback lives in `Service`.
- **The DB has no index on purpose.** It models an unindexed table, so every miss
  costs a full scan. We report *DB reads avoided* as the main metric, because
  that number doesn't depend on how slow the DB is.
- **Arena.** C nodes are allocated once in a `std::vector` that is never resized,
  so the node pointers stay valid. After that, no `new`/`delete` happens per
  operation, and memory is exactly O(C).
- **Sentinel head/tail nodes** remove every "empty / first / last" special case.
- **No negative caching.** Missing accounts aren't cached.
- **Values are ints** (follower counts), matching the PS. -1 is reserved for
  "missing", as the PS specifies.

## Complexity

| | Array cache | LRU (hash map + DLL) |
|---|---|---|
| get | O(C): search + shift | O(1) expected |
| put | O(C) | O(1) expected |
| memory | O(C) | O(C) |

"Expected" because `unordered_map` is O(1) on average but O(n) in the worst
case when many keys collide.

## Why a hash map alone isn't enough (the challenge)

A hash map finds any key in O(1), but it keeps **no order**. To evict the least
recently used key, you'd have to scan every entry comparing timestamps, which
is O(C) per eviction. The doubly linked list keeps entries in recency order, so
the LRU entry is always the tail (O(1)). The map lets us jump straight to any
node so it can be moved to the front in O(1). Each structure covers the other's
weakness.
