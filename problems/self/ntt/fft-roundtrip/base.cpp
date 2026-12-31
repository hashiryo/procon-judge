// self-ntt-fft-roundtrip: 実数列の順変換と逆変換を t 回くり返し、整数に丸めて戻す往復を測る。
// 各ケースの入力は「n t fill seed」の 1 行で、ハーネスが seed から長さ n の列を作る。値は 4096 未満なので、
// 丸め誤差は 0.5 を大きく下回り、正しい核なら往復の結果は入力と同じ列になる。出力はその hash。
// 変換の内部の並びや持ち方は核が決めるので、往復の答えが入力に戻ることだけを比べる。
//
// 提出は struct Kernel に次を実装する。
//   static void roundtrip(u32* a, int n);  // n は 2 冪。a の実数列を順変換して逆変換し、四捨五入して戻す
#include "pj.hpp"
#include "_shared/ntt/_common.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
 int n, t, fill_mode;
 unsigned long long seed;
 must_scan(scanf("%d %d %d %llu", &n, &t, &fill_mode, &seed), 4);

 constexpr u32 M= 4096;
 const vector<u32> base= ntt_common::make_values(n, seed, fill_mode, M);
 vector<u32> work(n);
 long long total= 0;
 for (int q= 0; q < t; ++q) {
  copy(base.begin(), base.end(), work.begin());
  ntt_common::tweak(work, (unsigned long long)q, M);

  auto s0= chrono::steady_clock::now();
  Kernel::roundtrip(work.data(), n);
  auto s1= chrono::steady_clock::now();

  total+= (long long)(s1 - s0).count();
 }
 printf("%llu\n", (unsigned long long)ntt_common::hash_values(work));
 report_metrics(total);
}
