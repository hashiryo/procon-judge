#include <iostream>
#include <iomanip>
#include <cmath>
#include "neo/base/core/util/fibonacci_search.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 long long A, B;
 in >> A >> B;
 auto f= [&](long long n) { return (long double)B * n + A / sqrt(n + 1); };
 auto [x, fx]= fibonacci_search<false>(f, 0, 1e18);
 out.fixed(15), out <<fx << '\n';
 return 0;
}
