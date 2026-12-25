// NeoLibrary の linear_recurrence (neo/algo/compute/poly/linear_recurrence.hpp)。型は int のまま。
#include <iostream>
#include "neo/algo/compute/poly/linear_recurrence.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 for(int n; in >> n && n;) out << (linear_recurrence<int>({1, 1, 1}, {1, 1, 2}, n) + 3649) / 3650 << '\n';
 return 0;
}
