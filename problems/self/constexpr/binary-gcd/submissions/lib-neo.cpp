#include "neo/base/core/nt/gcd.hpp"

constexpr auto f= gcd(2, 4);
static_assert(f == 2);
constexpr auto g= gcd(1000000007, 1000000009);
static_assert(g == 1);
signed main() { return 0; }
