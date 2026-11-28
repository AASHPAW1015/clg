// simulate.cpp — Module owner: Ashutosh
#include "simulate.h"

#include <algorithm>
#include <chrono>
#include <deque>
#include <iostream>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "array_cache.h"
#include "display.h"
#include "lru_cache.h"
#include "service.h"
#include "workload.h"

using namespace std;

namespace {

using Clock = chrono::steady_clock;

double msSince(Clock::time_point start) {
    return chrono::duration<double, milli>(Clock::now() - start).count();
}

vector<int> keysOf(const ICache& cache) {
    vector<int> keys;
    for (const auto& kv : cache.order()) keys.push_back(kv.first);
    return keys;
}

string joinKeys(const vector<int>& keys) {
    string out;
    for (size_t i = 0; i < keys.size(); ++i) {
        if (i) out += ", ";
        out += to_string(keys[i]);
    }
    return out;
}

// ---------------------------------------------------------------- tests --

struct Checker {
    int passed = 0;
    int failed = 0;
    void check(bool ok, const string& what) {
        ok ? ++passed : ++failed;
        cout << (ok ? "  [PASS] " : "  [FAIL] ") << what << "\n";
    }
};

// The same contract must hold for BOTH caches.
template <typename CacheT>
void contractTests(const string& label, Checker& t) {
    {
        CacheT c(2);
        c.put(1, 100);
        c.put(2, 200);
        bool first = c.get(1) == 100;
        c.put(3, 300);
        bool second = c.get(2) == -1;
        t.check(first && second && keysOf(c) == vector<int>{3, 1},
                label + ": PS example gives 100, -1, order 3, 1");
    }
    {
        CacheT c(3);
        t.check(c.get(42) == -1, label + ": missing key returns -1");
    }
    {
        CacheT c(0);
        auto evicted = c.put(1, 1);
        t.check(!evicted && c.get(1) == -1 && c.size() == 0,
                label + ": zero capacity stores nothing and doesn't crash");
    }
    {
        CacheT c(2);
        c.put(1, 1);
        c.put(2, 2);
        auto evicted = c.put(1, 10);
        bool ok = !evicted && c.size() == 2 && keysOf(c) == vector<int>{1, 2} &&
                  c.get(1) == 10;
        t.check(ok, label + ": updating a key changes the value, adds no duplicate, moves it to front");
        auto evicted2 = c.put(3, 3);
        t.check(evicted2 && *evicted2 == 2 && c.get(2) == -1 && c.get(1) == 10,
                label + ": an updated key counts as recently used and survives eviction");
    }
    {
        CacheT c(2);
        c.put(1, 1);
        c.put(2, 2);
        c.get(1);
        auto evicted = c.put(3, 3);
        t.check(evicted && *evicted == 2, label + ": get() refreshes recency");
    }
    {
        CacheT c(1);
        c.put(1, 1);
        auto evicted = c.put(2, 2);
        t.check(evicted && *evicted == 1 && c.get(1) == -1 && c.get(2) == 2,
                label + ": capacity 1 keeps only the latest key");
    }
    {
        CacheT c(5);
        mt19937 rng(1);
        bool ok = true;
        for (int i = 0; i < 10000; ++i) {
            int key = static_cast<int>(rng() % 20);
            if (rng() % 2) c.put(key, key); else c.get(key);
            if (c.size() > 5) ok = false;
        }
        t.check(ok, label + ": size never exceeds capacity");
    }
}

}  // namespace

// ------------------------------------------------------------ PS example --

void runPSExample() {
    display::printHeading("Problem statement example (capacity = 2)");
    LRUCache cache(2);

    cache.put(1, 100);
    cout << "put(1, 100)\n";
    cache.put(2, 200);
    cout << "put(2, 200)\n";
    cout << "get(1): " << cache.get(1) << "\n";
    auto evicted = cache.put(3, 300);
    cout << "put(3, 300)";
    if (evicted) cout << "   (evicts key " << *evicted << ")";
    cout << "\n";
    cout << "get(2): " << cache.get(2) << "\n";
    cout << "Cache keys, most to least recent: " << joinKeys(keysOf(cache)) << "\n";
}

// ----------------------------------------------------------------- tests --

bool runSelfTests() {
    display::printHeading("Self-tests: edge cases for both caches");
    Checker t;
    contractTests<LRUCache>("LRU", t);
    contractTests<ArrayCache>("Array", t);

    {
        LRUCache c(2);
        c.put(1, 1);
        c.put(2, 2);
        int slotOfOne = c.slotOf(1);
        c.put(3, 3);   // evicts 1
        t.check(c.slotOf(3) == slotOfOne && c.slotOf(1) == -1,
                "LRU: the evicted node's arena slot is reused (no new allocation)");
    }
    {
        LRUCache a(16);
        ArrayCache b(16);
        mt19937 rng(2024);
        bool ok = true;
        for (int i = 0; i < 200000 && ok; ++i) {
            int key = static_cast<int>(rng() % 64);
            if (rng() % 3 == 0) {
                if (a.put(key, i) != b.put(key, i)) ok = false;
            } else if (a.get(key) != b.get(key)) {
                ok = false;
            }
            if (i % 1000 == 0 && a.order() != b.order()) ok = false;
        }
        ok = ok && a.order() == b.order();
        t.check(ok, "LRU and Array caches agree on 200,000 random operations");
    }

    cout << "\n  " << t.passed << " passed, " << t.failed << " failed\n";
    return t.failed == 0;
}

// ------------------------------------------------------ Instagram demo --

void runInstagramDemo(Database& db, const DemoOptions& opt) {
    const int numAccounts = 1000;
    const int R = opt.requests;
    const int C = static_cast<int>(opt.capacity);

    LRUCache cache(opt.capacity);
    Service  service(db, &cache);
    ZipfWorkload traffic(numAccounts, 1.2, 11);
    mt19937 coin(5);

    // Build the request script: 4 phases.
    const int viralKey   = traffic.keyAtRank(700);   // an unknown account blows up
    const int normalEnd  = R * 35 / 100;
    const int viralEnd   = R * 65 / 100;
    const int stormLen   = max(3 * C, 1);
    const string viralName = Database::usernameFor(viralKey);

    const vector<string> phases = {
        "1/4  Normal traffic: a few popular accounts get most views",
        "2/4  VIRAL: " + viralName + " is trending (~50% of all requests)",
        "3/4  SCROLL STORM: someone scrolls past " + to_string(stormLen) +
            " accounts nobody else visits",
        "4/4  Recovery: normal traffic again",
    };

    vector<pair<int, int>> script;   // (key, phase)
    for (int i = 0; i < R; ++i) {
        if (i < normalEnd) {
            script.push_back({traffic.next(), 0});
        } else if (i < viralEnd) {
            script.push_back({(coin() % 2) ? viralKey : traffic.next(), 1});
        } else if (i < viralEnd + stormLen) {
            script.push_back({traffic.keyAtRank(400 + (i - viralEnd)), 2});
        } else {
            script.push_back({traffic.next(), 3});
        }
    }

    ostringstream subtitle;
    subtitle << "arena: " << C << " slots at " << cache.arenaBase()
             << "   |   DB: " << numAccounts << " accounts on disk, no index (full scan per miss)";

    vector<long> phaseRequests(4, 0), phaseHits(4, 0);
    deque<bool>  recent;
    const int window = 50;
    const bool plain = display::plain();

    display::beginLive();
    for (int i = 0; i < R; ++i) {
        const int key   = script[static_cast<size_t>(i)].first;
        const int phase = script[static_cast<size_t>(i)].second;

        RequestResult r = service.request(key);

        ++phaseRequests[static_cast<size_t>(phase)];
        if (r.hit) ++phaseHits[static_cast<size_t>(phase)];
        recent.push_back(r.hit);
        if (static_cast<int>(recent.size()) > window) recent.pop_front();

        bool lastFrame = (i == R - 1);
        if (plain && i % 30 != 0 && !lastFrame) continue;   // plain: sample frames

        display::Frame f;
        f.title    = "LRU CACHE  |  Instagram profile cache simulation";
        f.subtitle = subtitle.str();
        f.phase    = phases[static_cast<size_t>(phase)];
        f.request  = "#" + to_string(i + 1) + "  GET " + Database::usernameFor(key);
        f.lastHit  = r.hit;
        f.highlightFront = r.found;
        if (r.hit) {
            f.detail = "served from RAM, no database access";
        } else {
            f.detail = "not cached -> scanned the DB file (read #" +
                       to_string(service.stats().dbReads) + ") -> cached";
            if (r.evicted) f.detail += ", evicted " + Database::usernameFor(*r.evicted);
        }
        for (const auto& kv : cache.order()) {
            f.cache.push_back({Database::usernameFor(kv.first), kv.second, cache.slotOf(kv.first)});
        }
        f.capacity = opt.capacity;
        f.stats    = service.stats();
        long recentHits = 0;
        for (bool h : recent) recentHits += h;
        f.recentWindow  = window;
        f.recentHitRate = recent.empty() ? 0.0 : 100.0 * recentHits / static_cast<double>(recent.size());

        display::renderFrame(f);
        if (plain) cout << "\n";
        else this_thread::sleep_for(chrono::milliseconds(opt.delayMs));
    }
    display::endLive();

    display::printHeading("Demo summary: hit rate by phase");
    vector<vector<string>> rows;
    const char* names[] = {"Normal traffic", "Viral spike", "Scroll storm", "Recovery"};
    for (size_t p = 0; p < 4; ++p) {
        double rate = phaseRequests[p] ? 100.0 * phaseHits[p] / phaseRequests[p] : 0.0;
        rows.push_back({names[p], to_string(phaseRequests[p]), to_string(phaseHits[p]),
                        display::formatFixed(rate, 1) + "%"});
    }
    display::printTable({"Phase", "Requests", "Hits", "Hit rate"}, rows);
    const Stats& s = service.stats();
    cout << "\n  DB reads: " << s.dbReads << " of " << s.requests << " requests  ("
              << (s.requests - s.dbReads) << " database queries avoided)\n";
    display::printNote("  The scroll storm shows LRU's classic weakness: one-off visits push the hot accounts out.");
}

// ------------------------------------------------------------ skew sweep --

void runSkewSweep() {
    display::printHeading("Hit rate vs traffic skew  (capacity 50, 1,000 accounts, 20,000 requests)");
    const vector<pair<double, string>> skews = {
        {0.0, "uniform (nothing is popular)"}, {0.5, "mild"}, {0.8, "moderate"},
        {1.0, "typical social traffic"},       {1.2, "strong"}, {1.5, "extreme"}};
    const int requests = 20000;

    vector<vector<string>> rows;
    for (const auto& sk : skews) {
        LRUCache cache(50);
        ZipfWorkload traffic(1000, sk.first, 3);
        long hits = 0;
        for (int i = 0; i < requests; ++i) {
            int key = traffic.next();
            if (cache.get(key) != -1) ++hits;
            else cache.put(key, key);
        }
        long dbReads = requests - hits;   // every miss would scan the DB once
        rows.push_back({display::formatFixed(sk.first, 1) + "  " + sk.second,
                        display::formatFixed(100.0 * hits / requests, 1) + "%",
                        display::formatNumber(dbReads),
                        display::formatNumber(hits)});
    }
    display::printTable({"Skew", "Hit rate", "DB reads", "DB reads avoided"}, rows);
    display::printNote("  A cache only pays off when some keys are hot. With uniform traffic, "
                       "50 slots out of 1,000 keys gives ~5%.");
}

// ------------------------------------------------------ DB benchmark --

void runDbBenchmark(Database& db) {
    const int requests = 2000;
    const size_t capacity = 50;
    display::printHeading("End-to-end benchmark  (" + to_string(requests) +
                          " requests, typical traffic, capacity " + to_string(capacity) + ")");

    ZipfWorkload traffic(1000, 1.0, 21);
    vector<int> keys(static_cast<size_t>(requests));
    for (int& k : keys) k = traffic.next();

    auto run = [&](ICache* cache) {
        Service service(db, cache);
        auto start = Clock::now();
        for (int k : keys) service.request(k);
        Stats s = service.stats();
        s.elapsedMs = msSince(start);
        return s;
    };

    ArrayCache array(capacity);
    LRUCache   lru(capacity);
    vector<pair<string, Stats>> results = {
        {"No cache (traditional)", run(nullptr)},
        {array.name(), run(&array)},
        {lru.name(), run(&lru)},
    };

    vector<vector<string>> rows;
    for (const auto& r : results) {
        const Stats& s = r.second;
        rows.push_back({r.first, display::formatFixed(s.hitRate(), 1) + "%",
                        display::formatNumber(s.dbReads),
                        display::formatNumber(s.requests - s.dbReads),
                        display::formatFixed(s.elapsedMs, 1)});
    }
    display::printTable({"Mode", "Hit rate", "DB reads", "DB reads avoided", "Time (ms)"}, rows);
    display::printNote("  Array and LRU use the same eviction policy, so they make identical hit/miss\n"
                       "  decisions. Their time difference is hidden by the cost of the DB scans.\n"
                       "  The in-memory benchmark below measures the caches' own cost.");
}

// -------------------------------------------------- memory benchmark --

void runMemoryBenchmark() {
    const int ops = 200000;
    display::printHeading("In-memory benchmark: cost per operation as capacity grows  (" +
                          display::formatNumber(ops) + " ops, no DB)");

    vector<vector<string>> rows;
    for (size_t capacity : {16, 128, 1024, 8192}) {
        int numKeys = static_cast<int>(capacity) * 4;
        ZipfWorkload traffic(numKeys, 0.9, 99);
        vector<int> keys(static_cast<size_t>(ops));
        for (int& k : keys) k = traffic.next();

        auto timeIt = [&](ICache& cache) {
            long checksum = 0;   // keeps the compiler from skipping the work
            auto start = Clock::now();
            for (int k : keys) {
                int v = cache.get(k);
                if (v == -1) cache.put(k, k + 1); else checksum += v;
            }
            double ns = msSince(start) * 1e6 / ops;
            if (checksum == 42) cout << "";
            return ns;
        };

        ArrayCache array(capacity);
        LRUCache   lru(capacity);
        double arrayNs = timeIt(array);
        double lruNs   = timeIt(lru);
        string faster = arrayNs > lruNs
            ? "LRU " + display::formatFixed(arrayNs / lruNs, 1) + "x"
            : "Array " + display::formatFixed(lruNs / arrayNs, 1) + "x";
        rows.push_back({display::formatNumber(static_cast<long>(capacity)),
                        display::formatFixed(arrayNs, 1), display::formatFixed(lruNs, 1), faster});
    }
    display::printTable({"Capacity", "Array (ns/op)", "LRU (ns/op)", "Faster"}, rows);
    display::printNote("  Array cost grows with capacity: O(C) search + shift.\n"
                       "  LRU stays roughly flat: O(1) expected. At small capacities the array can\n"
                       "  win, because scanning a few contiguous entries is very cheap.");
}
