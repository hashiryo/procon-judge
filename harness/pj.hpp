#pragma once
// すべての問題のハーネスと提出が共通で使うもの。
// bits/stdc++.h は Apple clang に無いので、必要なものを名指しで include する。
#include <array>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <type_traits>
#include <vector>

using namespace std;

// scanf の %lld と揃えたいので int64_t ではなく long long を使う。
using i64 = long long;
using u64 = unsigned long long;
using u32 = unsigned int;

// 読み取れた項目数が想定と違ったら落とす。黙って進むと WA の原因が見えない。
inline void must_scan(int got, int want) {
  if (got != want) {
    fprintf(stderr, "input format error\n");
    exit(1);
  }
}

// 空白で区切られた次のトークンを読む。長さが分からない入力 (文字列) 用。
// scanf と同じ stdin を読むので、混ぜて使ってよい。
inline string read_token() {
  string s;
  int c = getchar();
  while (c != EOF && isspace(c)) c = getchar();
  if (c == EOF) {
    fprintf(stderr, "input format error\n");
    exit(1);
  }
  while (c != EOF && !isspace(c)) {
    s.push_back((char)c);
    c = getchar();
  }
  return s;
}

// 整数を n 個読む。
inline vector<i64> read_ints(int n) {
  vector<i64> a(n);
  for (auto &x : a) must_scan(scanf("%lld", &x), 1);
  return a;
}

// 入力を最後まで読んで溜め、整数を手で切り出す。scanf は 1 個あたり数十〜数百 ns かかるので、
// 大きい入力を読む問題ではこちらを使う。stdin を使い切るので、scanf や read_token と
// 混ぜてはいけない (混ぜると後に読む側が取りこぼす)。
// _shared/dyntree/io.hpp の FastIn は、動的木の提出だけが使う 4/8 byte ずつ畳む版。
class FastScanner {
 public:
  explicit FastScanner(FILE *f = stdin) {
    char chunk[1 << 16];
    for (size_t got; (got = fread(chunk, 1, sizeof chunk, f)) > 0;) buf_.append(chunk, got);
    cur_ = buf_.data(), end_ = cur_ + buf_.size();
  }
  // 次の整数を読む。読めなければ入力の不備として落とす。
  long long next_int() {
    while (cur_ < end_ && !is_start(*cur_)) ++cur_;
    if (cur_ == end_) {
      fprintf(stderr, "input format error\n");
      exit(1);
    }
    bool neg = (*cur_ == '-');
    if (neg) ++cur_;
    long long v = 0;
    while (cur_ < end_ && unsigned(*cur_ - '0') < 10) v = v * 10 + (*cur_++ - '0');
    return neg ? -v : v;
  }
  int next_i32() { return (int)next_int(); }

 private:
  static bool is_start(char c) { return (c >= '0' && c <= '9') || c == '-'; }
  string buf_;
  const char *cur_, *end_;
};

// 整数を桁で書く。to_string の 3〜4 倍速い (手元の M2 で 1.9e7 byte を 59 ms → 16 ms)。
// 書き先は 21 byte 以上あけること (64 bit の最小値で 20 文字)。
// 2 桁ずつ表から写すので、割り算は 100 で割る分だけ。
inline constexpr char digits2[] =
    "00010203040506070809101112131415161718192021222324252627282930313233343536373839"
    "40414243444546474849505152535455565758596061626364656667686970717273747576777879"
    "8081828384858687888990919293949596979899";

inline char *put_u64(char *p, unsigned long long u) {
  if (u < 10) {
    *p++ = char('0' + u);
    return p;
  }
  char tmp[20];
  int len = 0;
  while (u >= 100) {
    const unsigned d = (unsigned)(u % 100);
    u /= 100;
    // 最後に逆順で写すので、下の桁から先に置く。
    tmp[len++] = digits2[2 * d + 1], tmp[len++] = digits2[2 * d];
  }
  if (u >= 10) tmp[len++] = digits2[2 * u + 1], tmp[len++] = digits2[2 * u];
  else tmp[len++] = char('0' + u);
  while (len) *p++ = tmp[--len];
  return p;
}

inline char *put_int(char *p, long long x) {
  if (x < 0) {
    *p++ = '-';
    return put_u64(p, 0ull - (unsigned long long)x);
  }
  return put_u64(p, (unsigned long long)x);
}

// 数の列を書く。既定は 1 行 1 個で、sep を渡すと区切りを変えられる。
// 末尾は sep に関わらず改行にする。空なら何も書かない。
//
// 整形は計測区間の外に置きたいので、いったん溜めてから書く。整数は 1 MB ずつ組んで
// 流し、全部を 1 つの文字列にすると要る確保と写しを省く。
template <class T> inline void print_all(const vector<T> &v, char sep = '\n') {
  if (v.empty()) return;
  if constexpr (std::is_integral_v<T>) {
    // 小さい出力で 1 MB を確保しないよう、大きさに合わせる (1 要素 21 byte あれば足りる)。
    constexpr size_t max_cap = size_t(1) << 20;
    const size_t want = v.size() * 8 + 64;
    const size_t cap = want < max_cap ? want : max_cap;
    auto buf = unique_ptr<char[]>(new char[cap]);
    char *b = buf.get(), *p = b, *lim = b + cap - 32;
    for (size_t i = 0; i + 1 < v.size(); ++i) {
      if (p > lim) fwrite(b, 1, p - b, stdout), p = b;
      if constexpr (std::is_signed_v<T>) p = put_int(p, (long long)v[i]);
      else p = put_u64(p, (unsigned long long)v[i]);
      *p++ = sep;
    }
    if (p > lim) fwrite(b, 1, p - b, stdout), p = b;
    if constexpr (std::is_signed_v<T>) p = put_int(p, (long long)v.back());
    else p = put_u64(p, (unsigned long long)v.back());
    *p++ = '\n';
    fwrite(b, 1, p - b, stdout);
  } else {
    string out;
    out.reserve(v.size() * 12);
    for (size_t i = 0; i + 1 < v.size(); ++i) {
      out += to_string(v[i]);
      out += sep;
    }
    out += to_string(v.back());
    out += '\n';
    fwrite(out.data(), 1, out.size(), stdout);
  }
}

// 計測区間の時間を stderr に 1 行の JSON で出す。実行側はこの接頭辞の行だけを拾う。
// メモリはハーネスでは測らない。Linux では pj が差し込む rss_preload が終了時の VmHWM を
// 同じ形の行で報告し、macOS では pj が ru_maxrss を読む (pj/execute.py の peak_rss_kb)。
inline void report_metrics(long long algo_time_ns) {
  fprintf(stderr, "PJ_METRICS {\"algo_time_ns\":%lld}\n", algo_time_ns);
}
