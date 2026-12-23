#pragma once
#include "mylib/algebra/ModInt.hpp"
#include "mylib/algebra/sparse_fps.hpp"
inline auto run(int n, u64 m, const vector<pair<int, u32>> &f) {
 using Mint= ModInt<998244353>;
 vector<Mint> a(n);
 for(auto [i, v]: f) a[i]= v;
 return sfps::pow(a, (long long)m, n - 1);
}
