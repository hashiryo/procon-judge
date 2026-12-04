#pragma once
// 1 本の行 (値は 0 以上 N 以下で、N 未満の値はたかだか 1 回ずつ出る) について、
//   D(b, c) = #{j < c : row[j] < b}
// を答える試作の核。PrefixSubstringLCS (NeoLibrary の neo/algo/count/string/PrefixSubstringLCS.hpp) の
// 控えの数え方を、行 1 本に当てた形。
//
// b を 64 ごとに切った控えを持つ。控え k には {j : row[j] < 64 k} の bit を 64 個ずつの語にし、
// 語より前の位置の数を cum として持つ。D(b, c) は
//   cum[k][c / 64] + popcount(語 c / 64 の c より下の bit) + #{x in [64 k, b) : pos[x] < c}
// で、最後の項は pos の 64 個を AVX2 の比較で数える。pos[x] は row[j] = x となる j で、row に
// 無い値は N にしておく。値 N は「糸が無い」印で、どの b <= N でも数えない。
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>
#ifdef USE_SIMDE
#include <simde/x86/avx2.h>
#else
#include <immintrin.h>
#endif

namespace seaweed_ckpt_impl {

using u64 = unsigned long long;

struct Ckpt {
  int n = 0, nk = 0;
  std::vector<int> pos;            // pos[x] = row[j] = x となる j。無ければ n。64 nk 個に伸ばす
  std::vector<u64> word;           // word[k * nk + e]
  std::vector<std::uint32_t> cum;  // cum[k * nk + e] = 控え k で、ブロック e より前の bit の数
  std::vector<int> absent_prefix;  // absent_prefix[c] = #{j < c : row[j] == n}

  explicit Ckpt(const std::vector<int> &row) : n((int)row.size()), nk((n >> 6) + 1) {
    pos.assign((std::size_t)nk * 64, n);
    absent_prefix.assign((std::size_t)n + 1, 0);
    for (int j = 0; j < n; ++j) {
      if (row[j] < n) pos[row[j]] = j;
      absent_prefix[j + 1] = absent_prefix[j] + (row[j] == n);
    }
    const std::size_t cells = (std::size_t)nk * nk;
    word.assign(cells, 0);
    cum.assign(cells, 0);
    // 控え k は、控え k-1 に「値が [64(k-1), 64k) の位置」を足したもの。
    for (int k = 1; k < nk; ++k) {
      u64 *cur = word.data() + (std::size_t)k * nk;
      const u64 *prev = word.data() + (std::size_t)(k - 1) * nk;
      std::memcpy(cur, prev, sizeof(u64) * nk);
      const int hi = std::min(n, 64 * k);
      for (int x = 64 * (k - 1); x < hi; ++x) {
        const int j = pos[x];
        if (j < n) cur[j >> 6] |= u64(1) << (j & 63);
      }
      std::uint32_t *cc = cum.data() + (std::size_t)k * nk;
      cc[0] = 0;
      for (int e = 1; e < nk; ++e) cc[e] = cc[e - 1] + (std::uint32_t)__builtin_popcountll(cur[e - 1]);
    }
  }

  // #{j < c : row[j] < b}。0 <= b <= n、0 <= c <= n。
  int count_less_prefix(int b, int c) const {
    const int k = b >> 6, e = c >> 6, rem = c & 63;
    int res = (int)cum[(std::size_t)k * nk + e];
    if (rem) res += __builtin_popcountll(word[(std::size_t)k * nk + e] & ((u64(1) << rem) - 1));
    // #{x in [64 k, b) : pos[x] < c}。pos は 64 個ずつに伸ばしてあるので、b - 64 k 個だけ見る。
    // AVX2 の有無で 2 つの道を書く。SIMDe で真似ると 1 つずつ回すより遅い環境があるため。
    int cnt = 0;
    const int *pp = pos.data() + 64 * k;
    const int lanes_all = b - 64 * k;
#if defined(__AVX2__)
    const __m256i vc = _mm256_set1_epi32(c);
    for (int i = 0; i < 8; ++i) {
      const int lanes = lanes_all - 8 * i;
      if (lanes <= 0) break;
      const __m256i vp = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(pp + 8 * i));
      unsigned m = (unsigned)_mm256_movemask_ps(_mm256_castsi256_ps(_mm256_cmpgt_epi32(vc, vp)));
      if (lanes < 8) m &= (1u << lanes) - 1;
      cnt += __builtin_popcount(m);
    }
#else
    for (int x = 0; x < lanes_all; ++x) cnt += pp[x] < c;
#endif
    return res + cnt;
  }
};

}  // namespace seaweed_ckpt_impl
