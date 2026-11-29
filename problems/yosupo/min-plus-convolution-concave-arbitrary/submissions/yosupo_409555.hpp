#pragma once
// Library Checker の min_plus_convolution_concave_arbitrary の提出 409555 (最速、0.024 s、
// Aiyiyi) の写し。
// 出どころ: https://judge.yosupo.jp/submission/409555
// 提出の頭の説明 (写したものの要約):
//   - c_k = min_{i+j=k} a_i + b_j (a は凹)。列 j は曲線 f_j(x) = a_{x-j} + b_j。j < j' の
//     2 本は、a の傾きが落ちるので共通の定義域の前半で f_{j'} が勝つ (交差は 1 回)。
//   - 列を最大 N 本ずつの塊にする。行 [j0, j0+N) は列の終わりが無く、前向きの走査で列 x を
//     行 x で加えると、新しい列は残りの行の前半に勝つので、包絡は新しいものが上の stack に
//     なる。行 [j1-1, j1+N-1) は列の始まりが無く、後ろ向きの走査が鏡像になる。2 つの走査で
//     塊の行を覆う。
//   - 各 entry は下の entry との交差を正確に持つ。新しい列の交差は、まず下から (最後に
//     落とした entry の交差で) と両側から (a の傾きの順位で) 挟んでから、8 行ずつの比較を
//     する二分法で詰める。
// 写したときに変えた所:
//   - 入出力 (io::Reader / io::Writer と、値を 10 桁ずつ詰める整形) はハーネスに任せ、
//     SlopeRank、Sweep、solve の算法だけを写した。a, b は i64 で渡ってくるので u32 への
//     直しは Solver の構築 (計測区間の外) で行い、答えの i64 への広げは run の中で行う。
//   - 記憶は mem::huge ではなく std::vector にした (a の両側 8 個の 0 の余白はそのまま)。
//   - RUN_EARLY と preinit_array は使わない (ハーネスの main から呼ばれる)。
//   - SIMD は SIMDe を通す (arm でも組めるように)。
#include <algorithm>
#include <bit>
#include <cstdint>
#include <vector>

#ifdef USE_SIMDE
#include <simde/x86/avx2.h>
#else
#include <immintrin.h>
#endif

namespace mpc_yosupo_409555 {

using u32 = std::uint32_t;

// R(theta) の上下界。a の傾き s_y = a[y+1] - a[y] (y < n-1、広義単調減少) のうち
// s_y >= theta になる本数。d 列離れて b の値が g だけ違う 2 列は、新しいほうが
// a[y+d] - a[y] >= g で勝つ (y は a での位置)。d 個の傾きの和は [d s_{y+d-1}, d s_y] に
// 入るので、R = R(ceil(g/d)) とすると、新しい列は y <= R-d で勝ち、y >= R で負ける。
// theta は 2^shift ずつの桶に入れる。shift = 0 のとき (傾きの幅が kBuckets 未満) は正確。
class SlopeRank {
 public:
  static constexpr u32 kBuckets = 1 << 15;

  struct Bounds {
    u32 low, high;  // low <= R(theta) <= high
  };

  // table: kBuckets 個。
  SlopeRank(const u32* a, u32 n, Bounds* table) : table_(table) {
    const u32 count = n - 1;
    if (count == 0) return;
    max_ = slope(a, 0);
    min_ = slope(a, count - 1);
    const u32 span = u32(max_ - min_) + 1;  // theta in [min_, max_ + 1]
    while (span >> shift_ >= kBuckets) ++shift_;
    u32 rank = count;  // 最後に問い合わせた theta の R(theta)
    const auto at_least = [&](std::int64_t theta) {
      while (rank > 0 && slope(a, rank - 1) < theta) --rank;
      return rank;
    };
    for (u32 i = 0; i <= span >> shift_; ++i) {
      const std::int64_t first = min_ + (std::int64_t(i) << shift_);
      table[i].high = at_least(first);
      table[i].low = at_least(first + (std::int64_t(1) << shift_) - 1);
    }
  }

  Bounds operator()(std::int32_t theta) const {
    return table_[u32(std::clamp(theta, min_, max_ + 1) - min_) >> shift_];
  }

 private:
  static std::int32_t slope(const u32* a, u32 y) { return std::int32_t(a[y + 1] - a[y]); }

  const Bounds* table_;
  std::int32_t min_ = 0, max_ = 0;
  u32 shift_ = 0;
};

// 走査の中の列。行の相対位置 t での値は a[offset + Step t] + bias (offset は 2^32 を法として
// 回り込む)。下の entry には行 end まで勝ち、そのあとは負ける。底の entry は end = len-1。
struct Entry {
  u32 offset;
  u32 bias;  // その列の b
  u32 end;
};

// len 行 first, first + Step, ... を走査する (Step は +1 か -1)。列 enter_first + Step t は
// t < enter_count の t で行に加わる。c[x] = min(c[x], x での包絡)。a は両側 8 個先まで
// 読めなければならない。
template <int Step>
class Sweep {
 public:
  Sweep(const u32* a, const u32* b, const SlopeRank& rank, u32 first, u32 len, Entry* stack)
      : a_(a), b_(b), rank_(rank), first_(first), len_(len), stack_(stack) {}

  void run(u32* c, u32 enter_first, u32 enter_count) {
    // 加わる列は a[first - enter_first] にいる (a の最初か最後の値)。
    const u32 joining = a_[first_ - enter_first];
    Entry top = {first_ - enter_first, b_[enter_first], len_ - 1};
    c[first_] = std::min(c[first_], joining + top.bias);
    u32 t = 1;
    for (; t < enter_count; ++t) {
      while (top.end < t) top = stack_[--below_];
      u32 at_t = value(top, t);
      const u32 k = enter_first + Step * t;
      if (const u32 v = joining + b_[k]; v <= at_t) {
        top = insert({first_ - k, b_[k], 0}, t, top);
        at_t = v;
      }
      const u32 x = first_ + Step * t;
      c[x] = std::min(c[x], at_t);
    }
    // もう列は加わらない: 各 entry は自分の end までを持つ。
    stack_[below_++] = top;
    for (; t < len_; --below_) {
      const Entry& e = stack_[below_ - 1];
      if (e.end < t) continue;
      const u32 x0 = first_ + Step * t, x1 = first_ + Step * e.end;
      t = e.end + 1;
      const u32 column = first_ - e.offset;  // 行 x での a の番号は x - column
      for (u32 x = std::min(x0, x1); x <= std::max(x0, x1); ++x)
        c[x] = std::min(c[x], a_[x - column] + e.bias);
    }
  }

 private:
  static constexpr std::int32_t kNear = 1024;  // 列の間がこれ以下なら傾きの順位で挟む

  u32 value(const Entry& e, u32 t) const { return a_[e.offset + Step * t] + e.bias; }
  bool beats(const Entry& e, const Entry& o, u32 t) const { return value(e, t) <= value(o, t); }

  // 行 t, t+1, ... で k が q に勝つ数 (最初に負けるまで、最大 8)。
  u32 window(const Entry& k, const Entry& q, u32 t) const {
    constexpr int kShift = Step == 1 ? 0 : -7;  // Step -1 では行の値が後ろ向きに並ぶ
    const auto at = [&](const Entry& e) {
      const auto* p = reinterpret_cast<const __m256i*>(a_ + (e.offset + Step * t) + kShift);
      return _mm256_add_epi32(_mm256_loadu_si256(p), _mm256_set1_epi32(int(e.bias)));
    };
    const u32 loses = u32(_mm256_movemask_ps(_mm256_castsi256_ps(_mm256_cmpgt_epi32(at(k), at(q)))));
    if constexpr (Step == 1) return std::countr_zero(loses | 0x100);
    else return std::countl_zero(loses << 24 | 0x800000);
  }

  // [lo, hi) で k が q に勝つ最後の行。lo で k は勝ち、hi では負ける。
  u32 crossing(const Entry& k, const Entry& q, u32 lo, u32 hi) const {
    if (const std::int32_t d = Step * std::int32_t(q.offset - k.offset); d <= kNear) {
      const std::int32_t gap = std::int32_t(k.bias - q.bias);
      std::int32_t theta = gap / d;
      theta += theta * d < gap;  // ceil(gap / d)
      // 後ろ向きの走査では、k の a での位置は t とともに下がる: k は位置 >= R + d で勝ち、
      // <= R で負ける。R = R(1 - theta)。
      const auto r = rank_(Step == 1 ? theta : 1 - theta);
      const std::int32_t offset = std::int32_t(k.offset);
      const std::int32_t wins = Step == 1 ? std::int32_t(r.low) - d - offset : offset - std::int32_t(r.high) - d;
      const std::int32_t loses = Step == 1 ? std::int32_t(r.high) - offset : offset - std::int32_t(r.low);
      lo = u32(std::max(std::int32_t(lo), wins));
      hi = u32(std::min(std::int32_t(hi), loses));
    }
    u32 m = window(k, q, lo);
    if (m == 8 && hi - lo > 8) {
      lo += 7;
      while (hi - lo > 8) {
        const u32 mid = lo + (hi - lo) / 2;
        (beats(k, q, mid) ? lo : hi) = mid;
      }
      m = window(k, q, lo);
    }
    return lo + m - 1;
  }

  // 列 k が行 t で加わる (t で q に勝つ。q は上)。新しい上を返す。
  Entry insert(Entry k, u32 t, Entry q) {
    u32 lo = t;  // k が q に勝つ行
    for (;;) {
      if (!beats(k, q, q.end)) {
        k.end = crossing(k, q, lo, q.end);
        stack_[below_++] = q;
        return k;
      }
      lo = q.end;  // k はそこで q に勝ち、q はその下の entry に勝つ
      if (below_ == 0) {
        k.end = len_ - 1;
        return k;
      }
      q = stack_[--below_];
    }
  }

  const u32* a_;
  const u32* b_;
  const SlopeRank& rank_;
  u32 first_, len_;
  Entry* stack_;  // 上の下にある entry
  u32 below_ = 0;
};

}  // namespace mpc_yosupo_409555

struct Solver {
  u32 n, m;
  std::vector<u32> a, b;
  std::vector<i64> ans;

  Solver(const std::vector<i64>& src_a, const std::vector<i64>& src_b)
      : n(u32(src_a.size())), m(u32(src_b.size())), a(src_a.size()), b(src_b.size()) {
    for (size_t i = 0; i < a.size(); ++i) a[i] = u32(src_a[i]);
    for (size_t i = 0; i < b.size(); ++i) b[i] = u32(src_b[i]);
  }

  void run() {
    using namespace mpc_yosupo_409555;
    // a は両側 8 個ずつ余白を取る (Sweep は 8 個先まで読む)。
    std::vector<u32> abuf(size_t(n) + 16, 0);
    u32* const ap = abuf.data() + 8;
    for (u32 i = 0; i < n; ++i) ap[i] = a[i];
    const u32* const bp = b.data();
    const std::size_t count = std::size_t(n) + m - 1;
    std::vector<u32> c((count + 15) / 16 * 16, ~u32(0));  // 端は 0 のまま
    std::vector<SlopeRank::Bounds> table(SlopeRank::kBuckets);
    std::vector<Entry> stack(std::min(n, m));
    const SlopeRank rank(ap, n, table.data());
    for (u32 j0 = 0; j0 < m; j0 += n) {
      const u32 j1 = std::min(m, j0 + n);
      Sweep<1>(ap, bp, rank, j0, n, stack.data()).run(c.data(), j0, j1 - j0);
      Sweep<-1>(ap, bp, rank, j1 + n - 2, n, stack.data()).run(c.data(), j1 - 1, j1 - j0);
    }
    ans.resize(count);
    for (std::size_t i = 0; i < count; ++i) ans[i] = i64(c[i]);
  }

  const std::vector<i64>& answer() const { return ans; }
};
