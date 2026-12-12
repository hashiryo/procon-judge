#pragma once
#include <vector>

#include "neo/base/core/nt/enumerate_primes.hpp"

// NeoLibrary の kth_primes で、問いの列を k の昇順に並べて 1 回の篩でさばく。
// 素数の列は持たないので、5×10^7 番目までの問い 10^5 個でも、記憶は篩の区画だけで済む。
inline std::vector<unsigned> run(const std::vector<unsigned> &ks) { return kth_primes(ks); }
