// display.h — Module owner: Harsh
//
// Everything that draws to the terminal.
//
// Live mode redraws the SAME screen area in place (like a game frame)
// instead of printing new lines that scroll away:
//   1. build the whole frame in a string buffer
//   2. move the cursor to the top-left        (ESC[H)
//   3. overwrite each line, clearing leftovers (ESC[K at each line end)
//   4. clear anything below the frame          (ESC[J)
//   5. write the buffer in ONE go, then flush  -> no flicker
//
// Plain mode (--plain, or when output goes to a file) uses no escape codes,
// so output stays clean for grading and redirection.
#pragma once

#include <string>
#include <vector>
#include "stats.h"

namespace display {

struct EntryView {
    std::string label;   // e.g. "@neon_reels742"
    int         value;   // follower count
    int         slot;    // arena slot index
};

struct Frame {
    std::string            title;
    std::string            subtitle;
    std::string            phase;
    std::string            request;      // "#123  GET @neon_reels742"
    std::string            detail;       // what happened
    bool                   lastHit = false;
    bool                   highlightFront = false;
    std::vector<EntryView> cache;        // most recent first
    std::size_t            capacity = 0;
    Stats                  stats;
    double                 recentHitRate = 0.0;
    int                    recentWindow  = 0;
};

void init(bool forcePlain);   // call once at startup
bool plain();

void beginLive();             // clear screen, hide cursor
void endLive();               // restore cursor
void renderFrame(const Frame& frame);

void printHeading(const std::string& text);
void printTable(const std::vector<std::string>& headers,
                const std::vector<std::vector<std::string>>& rows);
void printNote(const std::string& text);

std::string formatNumber(long n);                 // 58231 -> "58,231"
std::string formatFixed(double v, int decimals);  // 52.345, 1 -> "52.3"

}  // namespace display
