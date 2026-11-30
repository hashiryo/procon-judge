#pragma once
#include <algorithm>
#include "pj.hpp"
#include "neo/algo/optimize/monge/min_plus_convolution.hpp"

// NeoLibrary の min_plus_convolution_concave (列を曲線とみなす包絡の走査) を使う。
// ライブラリは vector<i64> を受けて、中で最小値に寄せた u32 に直してから走査するので、直しが
// 計測区間 (run) に入る。写し (yosupo_409555) は同じ直しを構築子 (計測区間の外) に置いている。
// 同じことをして、同じ束で写しと比べられるようにする。
//
// 構築子でヘッダの fits_32bit と同じ条件 (整数で、a の幅 < 2^30 かつ a の幅 + b の幅 + n + m < 2^31)
// を見る。満たすときは、a と b をそれぞれの最小値で 0 に寄せた列を int で持つ。値は [0, 幅] に
// 入る (a の幅 < 2^30、b の幅 < 2^31 なので int に収まる)。run() は min_plus_convolution_concave<int>
// を呼び、答え (0 に寄せた和) に amin + bmin を足して i64 に戻す (要素数分だけ)。満たさないときは
// 今の i64 の道をそのまま呼ぶ。分岐は small 1 つ。
struct Solver {
  vector<i64> a, b, c;
  vector<int> a32, b32;
  bool small = false;
  i64 base = 0;

  Solver(const vector<i64> &a, const vector<i64> &b) : a(a), b(b) {
    const int n = (int)a.size(), m = (int)b.size();
    if (n == 0 || m == 0) return;
    const i64 amin = *min_element(a.begin(), a.end()), amax = *max_element(a.begin(), a.end());
    const i64 bmin = *min_element(b.begin(), b.end()), bmax = *max_element(b.begin(), b.end());
    // ヘッダの fits_32bit<i64> と同じ判定 (幅は __int128 で見る)。
    const __int128 ar = (__int128)amax - amin, br = (__int128)bmax - bmin;
    if (ar >= ((__int128)1 << 30) || ar + br + n + m >= ((__int128)1 << 31)) return;
    a32.resize(n), b32.resize(m);
    for (int i = 0; i < n; ++i) a32[i] = (int)((__int128)a[i] - amin);
    for (int j = 0; j < m; ++j) b32[j] = (int)((__int128)b[j] - bmin);
    small = true, base = amin + bmin;
  }

  void run() {
    if (!small) {
      c = min_plus_convolution_concave(a, b);
      return;
    }
    const vector<int> cv = min_plus_convolution_concave(a32, b32);
    c.resize(cv.size());
    for (size_t k = 0; k < cv.size(); ++k) c[k] = (i64)cv[k] + base;
  }

  const vector<i64> &answer() const { return c; }
};
