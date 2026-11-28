// workload.cpp — Module owner: Ashutosh
#include "workload.h"

#include <algorithm>
#include <cmath>
#include <numeric>

using namespace std;

ZipfWorkload::ZipfWorkload(int numKeys, double skew, unsigned seed) : rng_(seed) {
    vector<double> weights(static_cast<size_t>(numKeys));
    for (int r = 0; r < numKeys; ++r) {
        weights[static_cast<size_t>(r)] = 1.0 / pow(r + 1.0, skew);
    }
    dist_ = discrete_distribution<int>(weights.begin(), weights.end());

    rankToKey_.resize(static_cast<size_t>(numKeys));
    iota(rankToKey_.begin(), rankToKey_.end(), 0);
    shuffle(rankToKey_.begin(), rankToKey_.end(), rng_);
}

int ZipfWorkload::next() {
    return rankToKey_[static_cast<size_t>(dist_(rng_))];
}

int ZipfWorkload::keyAtRank(int rank) const {
    return rankToKey_[static_cast<size_t>(rank)];
}
