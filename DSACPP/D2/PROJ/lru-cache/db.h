// db.h — Module owner: Kartik
//
// The "database": a plain text file on disk, one account per line:
//
//     <key> <username> <followers>
//     742 @neon_reels742 58231
//
// Nothing is loaded into memory. Every fetch() rewinds the file and scans it
// from the top, line by line, until it finds the key. This models a database
// table with NO INDEX (a "full table scan"): O(N) per lookup.
//
// This is the slow thing the cache exists to avoid calling.
#pragma once

#include <fstream>
#include <string>

class Database {
public:
    explicit Database(const std::string& path);   // opened once, kept open

    bool isOpen() const { return file_.is_open(); }

    int  fetch(int key);                  // follower count, or -1 if not found
    long reads() const { return reads_; } // how many times fetch() hit the file
    void resetReads() { reads_ = 0; }

    // Writes `count` accounts (keys 0..count-1) to `path`.
    static bool generateSeedFile(const std::string& path, int count, unsigned seed = 42);

    // Deterministic, human-friendly name for a key (same in file and display).
    static std::string usernameFor(int key);

private:
    std::ifstream file_;
    long          reads_ = 0;
};
