// main.cpp — Module owner: Ashutosh
//
// Usage:  ./lru [command] [options]
//
//   ps         problem statement example (exact expected output)
//   test       edge-case tests for both caches
//   demo       live Instagram simulation      (--fast, --capacity N, --requests N)
//   sweep      hit rate vs traffic skew
//   bench      end-to-end: no cache vs array vs LRU (with the DB)
//   membench   in-memory: array vs LRU as capacity grows
//   all        everything except the live demo
//   (none)     interactive menu
//
//   --plain    no colours or screen redrawing (also automatic when output
//              is redirected to a file)
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "db.h"
#include "display.h"
#include "simulate.h"

using namespace std;

namespace {

const char* DB_PATH      = "accounts.txt";
const int   NUM_ACCOUNTS = 1000;

bool ensureDatabase() {
    ifstream probe(DB_PATH);
    if (probe.good()) return true;
    cout << "Creating " << DB_PATH << " with " << NUM_ACCOUNTS << " accounts...\n";
    return Database::generateSeedFile(DB_PATH, NUM_ACCOUNTS);
}

void printUsage() {
    cout << "Usage: lru [ps|test|demo|sweep|bench|membench|all] [--plain]\n"
                 "       demo options: --fast  --capacity N  --requests N\n";
}

bool runCommand(const string& cmd, Database& db, const DemoOptions& demo) {
    if (cmd == "ps")            runPSExample();
    else if (cmd == "test")     return runSelfTests();
    else if (cmd == "demo")     runInstagramDemo(db, demo);
    else if (cmd == "sweep")    runSkewSweep();
    else if (cmd == "bench")    runDbBenchmark(db);
    else if (cmd == "membench") runMemoryBenchmark();
    else if (cmd == "all") {
        runPSExample();
        bool ok = runSelfTests();
        runSkewSweep();
        runDbBenchmark(db);
        runMemoryBenchmark();
        return ok;
    } else {
        printUsage();
        return false;
    }
    return true;
}

void interactiveMenu(Database& db, const DemoOptions& demo) {
    const vector<pair<string, string>> items = {
        {"ps", "Problem statement example"},
        {"test", "Run edge-case tests"},
        {"demo", "Live Instagram cache simulation"},
        {"sweep", "Hit rate vs traffic skew"},
        {"bench", "Benchmark with database: no cache vs array vs LRU"},
        {"membench", "Benchmark in memory: array vs LRU as capacity grows"},
        {"all", "Run everything (except the live demo)"},
    };
    while (true) {
        cout << "\n=== LRU Cache for a High-Traffic Application ===\n";
        for (size_t i = 0; i < items.size(); ++i)
            cout << "  " << (i + 1) << ". " << items[i].second << "\n";
        cout << "  0. Exit\n> ";

        int choice = -1;
        if (!(cin >> choice)) return;
        if (choice == 0) return;
        if (choice < 1 || choice > static_cast<int>(items.size())) continue;
        runCommand(items[static_cast<size_t>(choice - 1)].first, db, demo);
    }
}

}  // namespace

int main(int argc, char** argv) {
    string command;
    bool forcePlain = false;
    DemoOptions demo;

    for (int i = 1; i < argc; ++i) {
        string arg = argv[i];
        if (arg == "--plain") forcePlain = true;
        else if (arg == "--fast") demo.delayMs = 15;
        else if (arg == "--capacity" && i + 1 < argc) demo.capacity = strtoul(argv[++i], nullptr, 10);
        else if (arg == "--requests" && i + 1 < argc) demo.requests = atoi(argv[++i]);
        else if (arg == "-h" || arg == "--help") { printUsage(); return 0; }
        else if (command.empty()) command = arg;
    }
    if (demo.requests < 1) demo.requests = 1;

    display::init(forcePlain);

    if (!ensureDatabase()) {
        cerr << "Could not create " << DB_PATH << "\n";
        return 1;
    }
    Database db(DB_PATH);
    if (!db.isOpen()) {
        cerr << "Could not open " << DB_PATH << "\n";
        return 1;
    }

    if (command.empty()) {
        interactiveMenu(db, demo);
        return 0;
    }
    return runCommand(command, db, demo) ? 0 : 1;
}
