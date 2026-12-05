#include "neo/base/core/nt/sqrt_mod.hpp"

constexpr auto f= sqrt_mod(4, 1000000007);
static_assert(f == 2);
constexpr auto g= sqrt_mod(3, 998244353);
static_assert(g == -1);
signed main() { return 0; }
