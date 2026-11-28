// simulate.h — Module owner: Ashutosh
//
// Everything the program can run: the PS example, tests, the live Instagram
// demo and the benchmarks.
#pragma once

#include <cstddef>
#include "db.h"

struct DemoOptions {
    std::size_t capacity = 10;    // small, so the whole cache fits on screen
    int         requests = 300;
    int         delayMs  = 60;    // pause between frames
};

void runPSExample();                                   // exact expected output
bool runSelfTests();                                   // edge cases + cross-check
void runInstagramDemo(Database& db, const DemoOptions& options);
void runSkewSweep();                                   // hit rate vs traffic skew
void runDbBenchmark(Database& db);                     // no cache vs array vs LRU
void runMemoryBenchmark();                             // array vs LRU as C grows
