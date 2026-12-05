// self-degree-sequence のチェッカ。引数は入力、提出の出力、期待出力の順 (pj の約束)。
//
// 提出の出力が -1 なら、期待出力も -1 のときだけ正解。辺の列なら、自己ループと重複が無く、次数が入力と
// 一致することを確かめる。正しい辺の列は 1 通りでないので、期待出力の辺とは比べない。
#include <cstdio>
#include <set>
#include <utility>
#include <vector>
using namespace std;

namespace {
int fail(const char* msg) {
    fprintf(stderr, "%s\n", msg);
    return 1;
}
}  // namespace

int main(int argc, char** argv) {
    if (argc != 4) return fail("引数は入力、提出の出力、期待出力の 3 つ");
    FILE* fi = fopen(argv[1], "r");
    if (!fi) return fail("入力を開けない");
    int n;
    if (fscanf(fi, "%d", &n) != 1 || n < 0) return fail("入力の n が読めない");
    vector<int> d(n);
    long long sum = 0;
    for (int i = 0; i < n; ++i) {
        if (fscanf(fi, "%d", &d[i]) != 1) return fail("入力の次数が読めない");
        if (d[i] < 0) return fail("入力の次数が負");
        sum += d[i];
    }
    fclose(fi);

    FILE* fe = fopen(argv[3], "r");
    if (!fe) return fail("期待出力を開けない");
    long long expected_first;
    if (fscanf(fe, "%lld", &expected_first) != 1) return fail("期待出力が空");
    fclose(fe);

    FILE* fa = fopen(argv[2], "r");
    if (!fa) return fail("提出の出力を開けない");
    vector<long long> actual;
    for (long long x; fscanf(fa, "%lld", &x) == 1;) actual.push_back(x);
    fclose(fa);
    if (actual.empty()) return fail("提出の出力が空");

    if (actual[0] == -1) {
        if (actual.size() != 1) return fail("-1 のあとに値がある");
        if (expected_first != -1) return fail("辺があるのに -1 を出した");
        return 0;
    }
    if (expected_first == -1) return fail("辺が無いのに辺を出した");
    const long long m = actual[0];
    if (m < 0) return fail("辺の数が負");
    if ((long long)actual.size() != 1 + 2 * m) return fail("辺の数と値の数が合わない");
    if (sum != 2 * m) return fail("入力の次数の和が辺の数の 2 倍でない");
    set<pair<int, int>> used;
    vector<int> got(n, 0);
    for (long long i = 0; i < m; ++i) {
        const long long u = actual[1 + 2 * i], v = actual[2 + 2 * i];
        if (!(0 <= u && u < n && 0 <= v && v < n)) return fail("頂点の番号が範囲外");
        if (u == v) return fail("自己ループがある");
        const pair<int, int> key = u < v ? make_pair((int)u, (int)v) : make_pair((int)v, (int)u);
        if (!used.insert(key).second) return fail("同じ 2 頂点の辺が 2 本ある");
        ++got[u], ++got[v];
    }
    if (got != d) return fail("次数が入力と一致しない");
    return 0;
}
