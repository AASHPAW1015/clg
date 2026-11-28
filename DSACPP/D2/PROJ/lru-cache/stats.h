// stats.h — Module owner: Ashutosh
//
// Counters collected by the Service and shown by the display.
#pragma once

struct Stats {
    long   requests  = 0;
    long   hits      = 0;
    long   misses    = 0;
    long   dbReads   = 0;   // how many times the database file was scanned
    long   evictions = 0;
    double elapsedMs = 0.0;

    double hitRate() const { return requests ? 100.0 * hits / requests : 0.0; }
};
