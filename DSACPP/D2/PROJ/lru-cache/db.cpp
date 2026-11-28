// db.cpp — Module owner: Kartik
#include "db.h"

#include <random>
#include <sstream>

using namespace std;

Database::Database(const string& path) : file_(path) {}

int Database::fetch(int key) {
    ++reads_;

    file_.clear();          // clear the end-of-file flag from the last scan
    file_.seekg(0);         // rewind to the first byte

    string line;
    while (getline(file_, line)) {
        if (line.empty() || line[0] == '#') continue;   // skip the header

        istringstream in(line);
        int k = 0, followers = 0;
        string username;
        if (!(in >> k >> username >> followers)) continue;  // skip bad lines

        if (k == key) return followers;
    }
    return -1;              // scanned every line: no such account
}

string Database::usernameFor(int key) {
    static const char* first[] = {"nova", "pixel", "chai", "cosmo", "lunar", "desi",
                                  "retro", "neon", "mumbai", "astro", "vibe", "sunny",
                                  "indie", "zen", "echo", "masala"};
    static const char* second[] = {"tiger", "coder", "foodie", "clicks", "nomad", "beats",
                                   "diaries", "studio", "wander", "gamer", "reels", "artist",
                                   "rider", "lens", "kitchen", "official"};
    unsigned h = static_cast<unsigned>(key) * 2654435761u;   // scramble the key
    return "@" + string(first[h % 16]) + "_" + second[(h >> 8) % 16] +
           to_string(key);   // key suffix keeps every name unique
}

bool Database::generateSeedFile(const string& path, int count, unsigned seed) {
    ofstream out(path);
    if (!out) return false;

    mt19937 rng(seed);
    lognormal_distribution<double> followers(8.0, 2.0);   // a few huge, most small

    out << "# key username followers\n";
    for (int key = 0; key < count; ++key) {
        int f = static_cast<int>(followers(rng));
        if (f > 500000000) f = 500000000;
        out << key << ' ' << usernameFor(key) << ' ' << f << '\n';
    }
    return static_cast<bool>(out);
}
