// display.cpp — Module owner: Harsh
#include "display.h"

#include <algorithm>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>

#ifdef _WIN32
  #include <io.h>
  #define NOMINMAX
  #include <windows.h>
  #ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
    #define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
  #endif
  #define LRU_ISATTY _isatty
  #define LRU_FILENO _fileno
#else
  #include <unistd.h>
  #define LRU_ISATTY isatty
  #define LRU_FILENO fileno
#endif

using namespace std;

namespace display {
namespace {

bool g_plain = false;
bool g_live  = false;

constexpr const char* RESET  = "\033[0m";
constexpr const char* BOLD   = "\033[1m";
constexpr const char* DIM    = "\033[2m";
constexpr const char* RED    = "\033[31m";
constexpr const char* GREEN  = "\033[32m";
constexpr const char* YELLOW = "\033[33m";
constexpr const char* CYAN   = "\033[36m";

// Colour codes vanish in plain mode.
const char* c(const char* code) { return g_plain ? "" : code; }

// End of line: in live mode, also erase whatever the previous frame left there.
const char* eol() { return g_plain ? "\n" : "\033[K\n"; }

string rule(int width = 64) {
    return string(static_cast<size_t>(width), '-');
}

string bar(double percent, int width = 24) {
    int filled = static_cast<int>(percent / 100.0 * width + 0.5);
    filled = max(0, min(width, filled));
    string s = "[";
    for (int i = 0; i < width; ++i) {
        if (g_plain) s += (i < filled ? '#' : '.');
        else         s += (i < filled ? "█" : "░");   // full / light block
    }
    return s + "]";
}

string padRight(const string& s, size_t w) {
    return s.size() >= w ? s : s + string(w - s.size(), ' ');
}
string padLeft(const string& s, size_t w) {
    return s.size() >= w ? s : string(w - s.size(), ' ') + s;
}

void onInterrupt(int) {
    // Ctrl+C during the live demo: never leave the user's cursor hidden.
    fputs("\033[0m\033[?25h\n", stdout);
    fflush(stdout);
    _Exit(130);
}

}  // namespace

void init(bool forcePlain) {
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    bool vt = GetConsoleMode(h, &mode) &&
              SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    SetConsoleOutputCP(CP_UTF8);
    if (!vt) forcePlain = true;   // very old console: fall back to plain
#endif
    g_plain = forcePlain || !LRU_ISATTY(LRU_FILENO(stdout));
}

bool plain() { return g_plain; }

void beginLive() {
    if (g_plain) return;
    cout << "\033[2J\033[H\033[?25l" << flush;   // clear, home, hide cursor
    signal(SIGINT, onInterrupt);
    g_live = true;
}

void endLive() {
    if (!g_live) return;
    cout << RESET << "\033[?25h" << flush;       // show cursor
    signal(SIGINT, SIG_DFL);
    g_live = false;
}

void renderFrame(const Frame& f) {
    ostringstream o;
    if (!g_plain) o << "\033[H";                            // cursor to top-left

    o << c(BOLD) << f.title << c(RESET) << eol();
    if (!f.subtitle.empty()) o << c(DIM) << f.subtitle << c(RESET) << eol();
    o << rule() << eol();

    o << "Phase    : " << c(CYAN) << f.phase << c(RESET) << eol();
    o << "Request  : " << f.request << "  "
      << (f.lastHit ? c(GREEN) : c(RED)) << c(BOLD)
      << (f.lastHit ? "HIT" : "MISS") << c(RESET) << eol();
    o << "           " << c(DIM) << f.detail << c(RESET) << eol();
    o << eol();

    o << c(DIM) << "  MRU (most recently used)" << c(RESET) << eol();
    for (size_t i = 0; i < f.capacity; ++i) {
        ostringstream row;
        row << "  " << setw(3) << (i + 1) << "  ";
        if (i < f.cache.size()) {
            const EntryView& e = f.cache[i];
            ostringstream slot;
            slot << "slot " << setw(2) << setfill('0') << e.slot;
            row << padRight(slot.str(), 9) << padRight(e.label, 24)
                << padLeft(formatNumber(e.value), 13) << " followers";
            bool hot = (i == 0 && f.highlightFront);
            if (hot) {
                o << (f.lastHit ? c(GREEN) : c(YELLOW)) << row.str()
                  << "  <-- " << (f.lastHit ? "hit, moved to front" : "fetched, inserted")
                  << c(RESET) << eol();
            } else {
                o << row.str() << eol();
            }
        } else {
            row << c(DIM) << "(empty slot)" << c(RESET);
            o << row.str() << eol();
        }
    }
    o << c(DIM) << "  LRU (next to be evicted)" << c(RESET) << eol();
    o << eol();

    const Stats& s = f.stats;
    o << "Hit rate (overall)    " << bar(s.hitRate()) << "  "
      << formatFixed(s.hitRate(), 1) << "%" << eol();
    o << "Hit rate (last " << padRight(to_string(f.recentWindow) + ")", 7)
      << bar(f.recentHitRate) << "  " << formatFixed(f.recentHitRate, 1) << "%" << eol();
    o << "Requests " << s.requests << "   Hits " << s.hits << "   Misses " << s.misses
      << "   DB reads " << s.dbReads << "   Evictions " << s.evictions << eol();
    o << c(DIM) << "Without a cache this would have been " << s.requests
      << " DB reads." << c(RESET) << eol();

    if (!g_plain) o << "\033[J";                            // clear below the frame
    cout << o.str() << flush;                     // one write per frame
}

void printHeading(const string& text) {
    cout << "\n" << c(BOLD) << text << c(RESET) << "\n" << rule() << "\n";
}

void printNote(const string& text) {
    cout << c(DIM) << text << c(RESET) << "\n";
}

void printTable(const vector<string>& headers,
                const vector<vector<string>>& rows) {
    vector<size_t> width(headers.size());
    for (size_t i = 0; i < headers.size(); ++i) width[i] = headers[i].size();
    for (const auto& r : rows)
        for (size_t i = 0; i < r.size() && i < width.size(); ++i)
            width[i] = max(width[i], r[i].size());

    auto printRow = [&](const vector<string>& r, bool header) {
        cout << "  ";
        for (size_t i = 0; i < width.size(); ++i) {
            string cell = i < r.size() ? r[i] : "";
            // first column left-aligned, the rest (numbers) right-aligned
            cout << (i == 0 ? padRight(cell, width[i]) : padLeft(cell, width[i]));
            if (i + 1 < width.size()) cout << (header ? "   " : "   ");
        }
        cout << "\n";
    };

    cout << c(BOLD);
    printRow(headers, true);
    cout << c(RESET);
    size_t total = 0;
    for (auto w : width) total += w + 3;
    cout << "  " << string(total > 3 ? total - 3 : total, '-') << "\n";
    for (const auto& r : rows) printRow(r, false);
}

string formatNumber(long n) {
    string digits = to_string(n < 0 ? -n : n);
    string out;
    int count = 0;
    for (auto it = digits.rbegin(); it != digits.rend(); ++it) {
        if (count && count % 3 == 0) out.insert(out.begin(), ',');
        out.insert(out.begin(), *it);
        ++count;
    }
    return n < 0 ? "-" + out : out;
}

string formatFixed(double v, int decimals) {
    ostringstream o;
    o << fixed << setprecision(decimals) << v;
    return o.str();
}

}  // namespace display
