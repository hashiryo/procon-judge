// atcoder-abc221-g のチェッカ。引数は入力、提出の出力、期待出力の順 (pj の約束)。
// 1 行目が期待出力と同じことと、Yes のときは 2 行目が U、D、L、R だけの長さ N の文字列で、そのとおりに跳ぶと (A, B) に着くことを確かめる。
#include <cstdio>
#include <string>
#include <vector>
using namespace std;
static bool read_token(FILE* f, string& s) {
  char buf[4096];
  if (fscanf(f, "%4095s", buf) != 1) return false;
  s = buf;
  return true;
}
int main(int argc, char** argv) {
  if (argc < 4) return 2;
  FILE* in = fopen(argv[1], "r");
  FILE* out = fopen(argv[2], "r");
  FILE* ans = fopen(argv[3], "r");
  if (!in || !out || !ans) return 2;
  int n;
  long long a, b;
  if (fscanf(in, "%d %lld %lld", &n, &a, &b) != 3) return 2;
  vector<long long> d(n);
  for (auto& x : d)
    if (fscanf(in, "%lld", &x) != 1) return 2;
  string want, got, path, extra;
  if (!read_token(ans, want)) return 2;
  if (!read_token(out, got)) return fprintf(stderr, "1 行目を読めません\n"), 1;
  if (got != want) return fprintf(stderr, "%s ですが、期待出力は %s です\n", got.c_str(), want.c_str()), 1;
  if (got == "Yes") {
    if (!read_token(out, path)) return fprintf(stderr, "2 行目を読めません\n"), 1;
    if ((int)path.size() != n) return fprintf(stderr, "2 行目の長さが %zu で、N は %d です\n", path.size(), n), 1;
    long long x = 0, y = 0;
    for (int i = 0; i < n; ++i) switch (path[i]) {
        case 'U': y += d[i]; break;
        case 'D': y -= d[i]; break;
        case 'L': x -= d[i]; break;
        case 'R': x += d[i]; break;
        default: return fprintf(stderr, "2 行目に U、D、L、R 以外の文字があります\n"), 1;
      }
    if (x != a || y != b) return fprintf(stderr, "(%lld, %lld) に着きますが、行き先は (%lld, %lld) です\n", x, y, a, b), 1;
  }
  if (read_token(out, extra)) return fprintf(stderr, "余計な出力があります\n"), 1;
  return 0;
}
