// workload.h — Module owner: Ashutosh
//
// Generates realistic request traffic.
//
// Real traffic is skewed: a few keys (celebrity accounts) get most requests,
// most keys almost none. This follows a Zipf distribution: the key ranked r
// gets weight 1 / r^skew.
//
//   skew = 0.0   every key equally likely (worst case for any cache)
//   skew = 1.0   typical web / social traffic
//   skew = 1.5   extremely concentrated on a few hot keys
//
// Popularity ranks are shuffled onto keys, so the hot accounts are not
// simply keys 0, 1, 2...
#pragma once

#include <random>
#include <vector>

class ZipfWorkload {
public:
    ZipfWorkload(int numKeys, double skew, unsigned seed = 7);

    int next();                      // a key in [0, numKeys)
    int keyAtRank(int rank) const;   // rank 0 = most popular key

private:
    std::mt19937                     rng_;
    std::discrete_distribution<int>  dist_;
    std::vector<int>                 rankToKey_;
};
