#pragma once
#include <vector>

#include "neo/base/core/nt/range_primes.hpp"

// NeoLibrary の enumerate_primes_between。30 の車輪のビットの篩で、狭い区間は途中までで止めて素数判定で確かめる。
inline std::vector<unsigned long long> run(unsigned long long lo, unsigned long long hi) { return enumerate_primes_between(lo, hi); }
