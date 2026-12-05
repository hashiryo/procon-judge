#include "neo/base/core/nt/inv_gcd.hpp"

constexpr auto f= inv_mod(2, 1000000007);
static_assert(f == 500000004);
constexpr auto g= inv_mod(3, 998244353);
static_assert(g == 332748118);
signed main() { return 0; }
