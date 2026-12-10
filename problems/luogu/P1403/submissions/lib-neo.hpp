#pragma once
#include "neo/algo/count/nt/divisor_count_sum.hpp"
// NeoLibrary の divisor_count_sum (凸包法、O(n^{1/3} log n)) を呼ぶだけの提出。
inline unsigned long long run(unsigned long long n) { return (unsigned long long)divisor_count_sum(n); }
