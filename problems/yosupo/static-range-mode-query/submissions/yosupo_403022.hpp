#pragma once
// 出どころ: Library Checker の提出 403022 (作者 nandhagk、https://judge.yosupo.jp/submission/403022、0.019 s、C++)。
// 区間最頻値の Library Checker の C++ の最速。先のクエリを読まずに列の値の分布だけで表現を選ぶ
// オンラインの構造なので、クエリを 1 つずつ渡すこのハーネスの形にそのまま写せる。
//
// 中身 (canard と名乗る小さなライブラリの range mode の部分): 座標圧縮と値ごとの出現位置の列 (CSR) を
// 作り、値の種類数 k、全体の最頻値の回数、値ごとの頻度の分布から、次の表現を 1 つ選ぶ。
//   - 値が 1 種類、全部違う、2 種類: 専用の O(1) の道
//   - k が小さい (1024 以下): 32 個ごとの頻度表 (dense prefix) の差を AVX2 で取る道
//   - 全体の最頻値の回数が小さい (128 以下) か、重い値が少ない: 値の頻度ごとの層 (frequency layers)
//     と、重い値の頻度表 (heavy-light) の道
//   - それ以外: ブロックの組の最頻値の表 (block modes、幅 sqrt(n)) の道。端数は出現位置の列と
//     その中での番号で数える (reference と同じ形)
// どの道も構築は列だけで決まり、クエリは const。
//
// 写したときに変えた所: canard の入出力 (Linux の mmap の読みと専用の書き) と main を外し、
// ハーネスの Solver の口 (構築と query) に合わせた。AVX2 の道は __AVX2__ のときだけ組み、
// それ以外はスカラーの道にする (元は Linux x86 で AVX2 固定)。それ以外のデータ構造と算法はそのまま。
// 元のコードは std::ranges と concepts を使うので C++20 以上が要る。
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cmath>
#include <concepts>
#include <cstdint>
#include <limits>
#include <ranges>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>
#ifdef USE_SIMDE
#include <simde/x86/avx2.h>
#else
#include <immintrin.h>
#endif
#include "pj.hpp"

namespace canard::execution {
// 元のコードの実行の選択。スカラーと AVX2 の 2 つだけ写した。
struct scalar {};
struct avx2 {};
}  // namespace canard::execution

namespace canard::offline {

using u32 = std::uint32_t;

template <unsigned KeyBits = 32, unsigned RadixBits = 16, std::random_access_iterator Iterator, typename Key>
void radix_sort_u32(Iterator first, Iterator last, Key key) {
  static_assert(1 <= RadixBits && RadixBits <= 16);
  static_assert(RadixBits < KeyBits && KeyBits <= 2 * RadixBits);
  constexpr std::uint32_t bucket_count = std::uint32_t(1) << RadixBits;
  constexpr std::uint32_t mask = bucket_count - 1;
  using Value = std::iter_value_t<Iterator>;

  std::size_t count = last - first;
  if (count < bucket_count / 8) {
    std::stable_sort(first, last, [&](const Value &left, const Value &right) { return key(left) < key(right); });
    return;
  }

  std::array<std::uint32_t, bucket_count> low_count{}, high_count{};
  for (const Value &value : std::ranges::subrange(first, last)) {
    std::uint32_t current = key(value);
    if constexpr (KeyBits < 32) assert(current < (std::uint32_t(1) << KeyBits));
    ++low_count[current & mask];
    ++high_count[(current >> RadixBits) & mask];
  }
  for (std::uint32_t i = 1; i < bucket_count; ++i) {
    low_count[i] += low_count[i - 1];
    high_count[i] += high_count[i - 1];
  }

  std::vector<Value> temporary(count);
  for (std::size_t i = count; i--;) {
    std::uint32_t current = key(first[i]);
    temporary[--low_count[current & mask]] = std::move(first[i]);
  }
  for (std::size_t i = count; i--;) {
    std::uint32_t current = key(temporary[i]);
    first[--high_count[(current >> RadixBits) & mask]] = std::move(temporary[i]);
  }
}

}  // namespace canard::offline

namespace canard {

template <class T>
concept occurrence_integer = std::integral<T> && (!std::same_as<std::remove_cv_t<T>, bool>) &&
                             sizeof(T) <= 8 && std::same_as<T, std::remove_cv_t<T>>;

// 座標圧縮と、値ごとの出現位置の列 (CSR)。ids は位置 -> 値の番号、positions は値の順に並べた位置、
// ranks は位置の positions の中での番号、offsets は値ごとの positions の先頭。
template <occurrence_integer T>
class static_occurrence_index {
  using index = std::uint32_t;
  std::vector<T> dictionary_;
  std::vector<index> ids_, positions_, ranks_, offsets_;
  index maximum_ = 0, global_id_ = 0;

 public:
  using value_type = T;
  using size_type = index;
  static_occurrence_index() = default;
  static_occurrence_index(const static_occurrence_index &) = default;
  static_occurrence_index &operator=(const static_occurrence_index &) = default;
  static_occurrence_index(static_occurrence_index &&other) noexcept
      : dictionary_(std::move(other.dictionary_)), ids_(std::move(other.ids_)),
        positions_(std::move(other.positions_)), ranks_(std::move(other.ranks_)),
        offsets_(std::move(other.offsets_)), maximum_(std::exchange(other.maximum_, 0)),
        global_id_(std::exchange(other.global_id_, 0)) {}
  static_occurrence_index &operator=(static_occurrence_index &&other) noexcept {
    if (this != &other) {
      static_occurrence_index temporary(std::move(other));
      swap(temporary);
    }
    return *this;
  }

  template <std::ranges::input_range R>
    requires std::same_as<std::ranges::range_value_t<R>, T>
  explicit static_occurrence_index(R &&input) {
    struct item {
      T value;
      index position;
    };
    std::vector<item> ordered;
    constexpr auto maximum_size = static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max());
    if constexpr (std::ranges::sized_range<R>) {
      if (std::ranges::size(input) > maximum_size)
        throw std::length_error("occurrence index exceeds INT32_MAX elements");
      ordered.reserve(std::ranges::size(input));
    }
    for (T value : input) {
      if (ordered.size() == maximum_size) throw std::length_error("occurrence index exceeds INT32_MAX elements");
      ordered.push_back({value, static_cast<index>(ordered.size())});
    }
    if constexpr (sizeof(T) <= 4) {
      // 符号 bit を反転すると、符号付きの数の順序が符号なしの順序になる。
      canard::offline::radix_sort_u32<32, 16>(ordered.begin(), ordered.end(), [](const item &x) {
        using U = std::make_unsigned_t<T>;
        auto key = static_cast<U>(x.value);
        if constexpr (std::is_signed_v<T>) key ^= static_cast<U>(U(1) << (std::numeric_limits<U>::digits - 1));
        return static_cast<index>(key);
      });
    } else {
      std::stable_sort(ordered.begin(), ordered.end(),
                       [](const item &a, const item &b) { return a.value < b.value; });
    }
    const index n = static_cast<index>(ordered.size());
    ids_.resize(n);
    positions_.resize(n);
    ranks_.resize(n);
    for (index p = 0; p < n; ++p) {
      const auto &x = ordered[p];
      if (dictionary_.empty() || dictionary_.back() != x.value) {
        dictionary_.push_back(x.value);
        offsets_.push_back(p);
      }
      ids_[x.position] = static_cast<index>(dictionary_.size() - 1);
      positions_[p] = x.position;
      ranks_[x.position] = p;
    }
    offsets_.push_back(n);
    for (index id = 0; id < dictionary_.size(); ++id) {
      const index count = offsets_[id + 1] - offsets_[id];
      if (count > maximum_) {
        maximum_ = count;
        global_id_ = id;
      }
    }
  }

  [[nodiscard]] index size() const noexcept { return static_cast<index>(ids_.size()); }
  [[nodiscard]] bool empty() const noexcept { return ids_.empty(); }
  [[nodiscard]] index distinct_size() const noexcept { return static_cast<index>(dictionary_.size()); }
  [[nodiscard]] index max_frequency() const noexcept { return maximum_; }
  [[nodiscard]] index global_mode_id() const noexcept {
    assert(!empty());
    return global_id_;
  }
  [[nodiscard]] std::span<const T> dictionary() const noexcept { return dictionary_; }
  [[nodiscard]] std::span<const index> ids() const noexcept { return ids_; }
  [[nodiscard]] std::span<const index> positions() const noexcept { return positions_; }
  [[nodiscard]] std::span<const index> ranks() const noexcept { return ranks_; }
  [[nodiscard]] std::span<const index> offsets() const noexcept { return offsets_; }
  [[nodiscard]] T operator[](index position) const noexcept {
    assert(position < size());
    return dictionary_[ids_[position]];
  }
  [[nodiscard]] std::span<const index> occurrences(index id) const noexcept {
    assert(id < distinct_size());
    return std::span<const index>(positions_).subspan(offsets_[id], offsets_[id + 1] - offsets_[id]);
  }
  [[nodiscard]] index frequency_by_id(index id, index first, index last) const noexcept {
    assert(first <= last && last <= size());
    auto group = occurrences(id);
    return static_cast<index>(std::lower_bound(group.begin(), group.end(), last) -
                              std::lower_bound(group.begin(), group.end(), first));
  }
  [[nodiscard]] index frequency(T value, index first, index last) const noexcept {
    assert(first <= last && last <= size());
    const auto it = std::lower_bound(dictionary_.begin(), dictionary_.end(), value);
    return it == dictionary_.end() || *it != value ? 0
                                                   : frequency_by_id(static_cast<index>(it - dictionary_.begin()), first, last);
  }
  std::size_t storage_bytes() const noexcept {
    return dictionary_.capacity() * sizeof(T) + sizeof(index) * (ids_.capacity() + positions_.capacity() +
                                                                 ranks_.capacity() + offsets_.capacity());
  }
  void swap(static_occurrence_index &other) noexcept {
    dictionary_.swap(other.dictionary_);
    ids_.swap(other.ids_);
    positions_.swap(other.positions_);
    ranks_.swap(other.ranks_);
    offsets_.swap(other.offsets_);
    std::swap(maximum_, other.maximum_);
    std::swap(global_id_, other.global_id_);
  }
  friend void swap(static_occurrence_index &a, static_occurrence_index &b) noexcept { a.swap(b); }
};
template <std::ranges::input_range R>
static_occurrence_index(R &&) -> static_occurrence_index<std::ranges::range_value_t<R>>;

}  // namespace canard

namespace canard::kernel {

struct frequency_maximum {
  std::uint32_t index = 0;
  std::uint32_t count = 0;
};

template <class Execution>
struct range_mode_counts;

template <>
struct range_mode_counts<canard::execution::scalar> {
  // 頻度の表の差を取り、最大の値を返す。Store=false なら作業用の配列に書かない。
  template <bool Store = true>
  static frequency_maximum difference(std::span<const std::uint32_t> first, std::span<const std::uint32_t> last,
                                      std::span<std::uint32_t> scratch = {}) noexcept {
    assert(first.size() == last.size());
    if constexpr (Store) assert(scratch.size() >= first.size());
    frequency_maximum result;
    for (std::size_t id = 0; id < first.size(); ++id) {
      const auto count = last[id] - first[id];
      if constexpr (Store) scratch[id] = count;
      if (count > result.count) result = {static_cast<std::uint32_t>(id), count};
    }
    return result;
  }
};

#if defined(__AVX2__)
template <>
struct range_mode_counts<canard::execution::avx2> {
  template <bool Store = true>
  static frequency_maximum difference(std::span<const std::uint32_t> first, std::span<const std::uint32_t> last,
                                      std::span<std::uint32_t> scratch = {}) noexcept {
    assert(first.size() == last.size());
    if constexpr (Store) assert(scratch.size() >= first.size());
    if (first.size() < 8) return range_mode_counts<canard::execution::scalar>::template difference<Store>(first, last, scratch);
    auto maximum = _mm256_setzero_si256(), argmax = _mm256_setzero_si256();
    auto index = _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7);
    std::size_t i = 0;
    for (; i + 8 <= first.size(); i += 8) {
      const auto counts = _mm256_sub_epi32(_mm256_loadu_si256(reinterpret_cast<const __m256i *>(last.data() + i)),
                                           _mm256_loadu_si256(reinterpret_cast<const __m256i *>(first.data() + i)));
      if constexpr (Store) _mm256_storeu_si256(reinterpret_cast<__m256i *>(scratch.data() + i), counts);
      const auto improved = _mm256_cmpgt_epi32(counts, maximum);
      maximum = _mm256_max_epi32(maximum, counts);
      argmax = _mm256_blendv_epi8(argmax, index, improved);
      index = _mm256_add_epi32(index, _mm256_set1_epi32(8));
    }
    auto reduced = _mm_max_epi32(_mm256_castsi256_si128(maximum), _mm256_extracti128_si256(maximum, 1));
    reduced = _mm_max_epi32(reduced, _mm_shuffle_epi32(reduced, 0x4e));
    reduced = _mm_max_epi32(reduced, _mm_shuffle_epi32(reduced, 0xb1));
    const auto count = static_cast<std::uint32_t>(_mm_cvtsi128_si32(reduced));
    const auto mask = static_cast<unsigned>(_mm256_movemask_ps(_mm256_castsi256_ps(
        _mm256_cmpeq_epi32(maximum, _mm256_set1_epi32(static_cast<int>(count))))));
    alignas(32) std::uint32_t indexes[8];
    _mm256_store_si256(reinterpret_cast<__m256i *>(indexes), argmax);
    frequency_maximum result{indexes[std::countr_zero(mask)], count};
    for (; i < first.size(); ++i) {
      const auto value = last[i] - first[i];
      if constexpr (Store) scratch[i] = value;
      if (value > result.count) result = {static_cast<std::uint32_t>(i), value};
    }
    return result;
  }
};
#endif

}  // namespace canard::kernel

namespace canard {

enum class range_mode_strategy {
  empty,
  constant,
  distinct,
  binary,
  dense_prefix,
  frequency_layers,
  heavy_light,
  block_modes
};

struct static_range_mode_options {
  // 0 にすると、その表現を使わない。変えても答えの意味は変わらない。
  std::uint32_t dense_alphabet_limit = 1024;  // 1024 以下
  std::uint32_t frequency_layer_limit = 128;  // 128 以下
  std::uint32_t heavy_value_limit = 32;       // 32 以下
  std::uint32_t dense_block_size = 32;        // 2 の冪で 65536 以下
};

template <occurrence_integer T, class Execution = canard::execution::scalar>
class static_range_mode {
  using index = std::uint32_t;
  using mode_index = canard::kernel::frequency_maximum;
  using counts_kernel = canard::kernel::range_mode_counts<Execution>;
  static constexpr index dense_capacity = 1024, layer_capacity = 128, heavy_capacity = 32;
  static_range_mode_options options_;
  static_occurrence_index<T> occurrence_;
  range_mode_strategy strategy_ = range_mode_strategy::empty;
  index shift_ = 0, block_size_ = 1, stride_ = 0, block_count_ = 0;
  index light_maximum_ = 0, heavy_stride_ = 0;
  std::vector<index> prefix_, layers_, heavy_prefix_, heavy_ids_, certificate_;
  std::vector<mode_index> block_modes_;
  std::vector<std::size_t> block_row_;

  static static_range_mode_options checked(static_range_mode_options options) {
    if (options.dense_alphabet_limit > dense_capacity || options.frequency_layer_limit > layer_capacity ||
        options.heavy_value_limit > heavy_capacity || !std::has_single_bit(options.dense_block_size) ||
        options.dense_block_size > 65536)
      throw std::invalid_argument("invalid static range-mode options");
    return options;
  }
  [[nodiscard]] std::pair<T, index> decode(mode_index mode) const noexcept {
    return {occurrence_.dictionary()[mode.index], mode.count};
  }
  void build_dense() {
    strategy_ = range_mode_strategy::dense_prefix;
    stride_ = (occurrence_.distinct_size() + 7) & ~index(7);
    // 値の種類が 1 群に収まるなら、頻度表を 1 つずつ持つ。
    block_size_ = occurrence_.distinct_size() <= 8 ? 1 : options_.dense_block_size;
    shift_ = std::countr_zero(block_size_);
    block_count_ = (size() >> shift_) + 1;
    prefix_.resize(std::size_t(block_count_) * stride_);
    std::array<index, dense_capacity> counts{};
    const auto ids = occurrence_.ids();
    for (index i = 0; i < size(); ++i) {
      ++counts[ids[i]];
      if (((i + 1) & (block_size_ - 1)) == 0)
        std::copy_n(counts.data(), stride_, prefix_.data() + std::size_t((i + 1) >> shift_) * stride_);
    }
    build_certificate();
  }
  void build_layers(const std::vector<std::int32_t> &heavy_map, bool split) {
    strategy_ = split ? range_mode_strategy::heavy_light : range_mode_strategy::frequency_layers;
    const auto ids = occurrence_.ids(), positions = occurrence_.positions();
    const auto ranks = occurrence_.ranks(), offsets = occurrence_.offsets();
    if (split) {
      heavy_stride_ = static_cast<index>(heavy_ids_.size());
      if (heavy_stride_ > 2) heavy_stride_ = (heavy_stride_ + 7) & ~index(7);
      heavy_prefix_.resize((std::size_t(size()) + 1) * heavy_stride_);
      std::array<index, heavy_capacity> counts{};
      for (index i = 0; i < size(); ++i) {
        const auto heavy = heavy_map[ids[i]];
        if (heavy >= 0) ++counts[static_cast<index>(heavy)];
        std::copy_n(counts.data(), heavy_stride_, heavy_prefix_.data() + std::size_t(i + 1) * heavy_stride_);
      }
    }
    stride_ = light_maximum_ > 1 ? light_maximum_ - 1 : 0;
    if (!stride_) return;
    layers_.resize(std::size_t(size()) * stride_);
    std::array<index, layer_capacity> best;
    std::fill_n(best.data(), stride_, index(size()));
    // 行 i は E_f(i) を持つ。軽い値だけで f 個をちょうど含む最短の区間の右端。連続する rank が
    // すべての証人を並べる。
    for (index i = size(); i--;) {
      const index rank = ranks[i];
      const index available = heavy_map[ids[i]] < 0 ? offsets[ids[i] + 1] - rank - 1 : 0;
      for (index k = 0; k < available; ++k) best[k] = std::min(best[k], positions[rank + k + 1]);
      std::copy_n(best.data(), stride_, layers_.data() + std::size_t(i) * stride_);
    }
  }
  void build_blocks() {
    strategy_ = range_mode_strategy::block_modes;
    block_size_ = std::bit_floor(std::max(index(1), static_cast<index>(std::sqrt(size()))));
    shift_ = std::countr_zero(block_size_);
    block_count_ = (size() + block_size_ - 1) >> shift_;
    block_row_.resize(block_count_);
    block_modes_.resize(std::size_t(block_count_) * (block_count_ + 1) / 2);
    std::vector<index> counts(occurrence_.distinct_size());
    const auto ids = occurrence_.ids();
    std::size_t output = 0;
    for (index left = 0; left < block_count_; ++left) {
      block_row_[left] = output;
      std::fill(counts.begin(), counts.end(), 0);
      mode_index mode;
      for (index right = left; right < block_count_; ++right) {
        const index last = std::min(size(), (right + 1) * block_size_);
        for (index i = right * block_size_; i < last; ++i) {
          const index id = ids[i], count = ++counts[id];
          if (count > mode.count) mode = {id, count};
        }
        block_modes_[output++] = mode;
      }
    }
    build_certificate();
  }
  void build_certificate() {
    // 全体の最頻値の値の出現が狭ければ、上限の証明を 1 本持つ。任意の入力でも exact。
    const auto offsets = occurrence_.offsets(), positions = occurrence_.positions();
    bool useful = false;
    for (index id = 0; id < occurrence_.distinct_size(); ++id) {
      if (offsets[id + 1] - offsets[id] == occurrence_.max_frequency() &&
          positions[offsets[id + 1] - 1] - positions[offsets[id]] + 1 <= size() / 4) {
        useful = true;
        break;
      }
    }
    if (!useful) return;
    certificate_.assign(size(), size());
    for (index id = 0; id < occurrence_.distinct_size(); ++id)
      if (offsets[id + 1] - offsets[id] == occurrence_.max_frequency())
        certificate_[positions[offsets[id]]] = positions[offsets[id + 1] - 1];
    index best = size();
    for (index i = size(); i--;) certificate_[i] = best = std::min(best, certificate_[i]);
  }
  void build() {
    if (empty()) return;
    const index n = size(), sigma = occurrence_.distinct_size();
    if (sigma == 1) {
      strategy_ = range_mode_strategy::constant;
      return;
    }
    if (occurrence_.max_frequency() == 1) {
      strategy_ = range_mode_strategy::distinct;
      return;
    }
    if (sigma == 2) {
      strategy_ = range_mode_strategy::binary;
      prefix_.resize(std::size_t(n) + 1);
      for (index i = 0; i < n; ++i) prefix_[i + 1] = prefix_[i] + (occurrence_.ids()[i] == 0);
      return;
    }
    const auto offsets = occurrence_.offsets();
    std::vector<std::int32_t> heavy_map(sigma, -1);
    index heavy_mass = 0;
    for (index id = 0; id < sigma; ++id) {
      const index count = offsets[id + 1] - offsets[id];
      if (count > options_.frequency_layer_limit) {
        heavy_map[id] = static_cast<std::int32_t>(heavy_ids_.size());
        heavy_ids_.push_back(id);
        heavy_mass += count;
      } else
        light_maximum_ = std::max(light_maximum_, count);
    }
    const bool split = options_.frequency_layer_limit && !heavy_ids_.empty() &&
                       heavy_ids_.size() <= options_.heavy_value_limit && heavy_ids_.size() * 4 <= sigma;
    if (sigma <= options_.dense_alphabet_limit && !(split && heavy_mass >= n / 4)) {
      std::vector<index>().swap(heavy_ids_);
      build_dense();
    } else if (occurrence_.max_frequency() <= options_.frequency_layer_limit || split) {
      build_layers(heavy_map, split);
    } else {
      std::vector<index>().swap(heavy_ids_);
      build_blocks();
    }
  }
  [[nodiscard]] mode_index query_layers(index left, index right) const noexcept {
    mode_index answer{occurrence_.ids()[left], 1};
    if (strategy_ == range_mode_strategy::heavy_light) {
      const auto first = std::span<const index>(heavy_prefix_).subspan(std::size_t(left) * heavy_stride_, heavy_stride_);
      const auto last = std::span<const index>(heavy_prefix_).subspan(std::size_t(right) * heavy_stride_, heavy_stride_);
      const auto heavy = counts_kernel::template difference<false>(first, last);
      if (heavy.count > answer.count) answer = {heavy_ids_[heavy.index], heavy.count};
    }
    if (answer.count >= light_maximum_) return answer;
    const index *row = layers_.data() + std::size_t(left) * stride_;
    index low = answer.count, high = std::min(light_maximum_, right - left) + 1;
    while (low + 1 < high) {
      const index middle = (low + high) / 2, end = row[middle - 2];
      if (end < right) {
        low = middle;
        answer = {occurrence_.ids()[end], middle};
      } else
        high = middle;
    }
    return answer;
  }
  [[nodiscard]] mode_index query_dense(index left, index right) const noexcept {
    alignas(32) std::array<index, dense_capacity> counts;
    const auto ids = occurrence_.ids();
    mode_index answer;
    if (right - left <= 64) {
      // 触った数の分だけ 0 に戻す。同じ値が重複していても、0 戻しが全部終わってから足すので正しい。
      for (index i = left; i < right; ++i) counts[ids[i]] = 0;
      for (index i = left; i < right; ++i) {
        const index id = ids[i], count = ++counts[id];
        if (count > answer.count) answer = {id, count};
      }
      return answer;
    }
    const index full_left = (left + block_size_ - 1) >> shift_, full_right = right >> shift_;
    if (full_left < full_right) {
      const auto first = std::span<const index>(prefix_).subspan(std::size_t(full_left) * stride_, stride_);
      const auto last = std::span<const index>(prefix_).subspan(std::size_t(full_right) * stride_, stride_);
      answer = counts_kernel::difference(first, last, std::span<index>(counts).first(stride_));
    } else
      std::fill_n(counts.data(), stride_, 0);
    const index left_end = std::min(full_left * block_size_, right);
    const auto add = [&](index i) {
      const index id = ids[i], count = ++counts[id];
      if (count > answer.count) answer = {id, count};
    };
    for (index i = left; i < left_end; ++i) add(i);
    for (index i = std::max(full_right * block_size_, left_end); i < right; ++i) add(i);
    return answer;
  }
  [[nodiscard]] mode_index query_blocks(index left, index right) const noexcept {
    const index full_left = (left + block_size_ - 1) >> shift_, full_right = right >> shift_;
    mode_index answer;
    if (full_left < full_right) answer = block_modes_[block_row_[full_left] + full_right - 1 - full_left];
    const auto ids = occurrence_.ids(), ranks = occurrence_.ranks();
    const auto positions = occurrence_.positions(), offsets = occurrence_.offsets();
    const index left_end = std::min(full_left * block_size_, right);
    for (index i = left; i < left_end; ++i) {
      const index id = ids[i], rank = ranks[i];
      if (rank + answer.count < offsets[id + 1] && positions[rank + answer.count] < right) {
        index count = answer.count;
        do {
          ++count;
        } while (rank + count < offsets[id + 1] && positions[rank + count] < right);
        answer = {id, count};
        if (count >= (right - left + 1) / 2) return answer;
      }
    }
    const index right_begin = std::max(full_right * block_size_, left_end);
    for (index i = right; i-- > right_begin;) {
      const index id = ids[i], rank = ranks[i];
      if (answer.count <= rank - offsets[id] && positions[rank - answer.count] >= left) {
        index count = answer.count;
        do {
          ++count;
        } while (count <= rank - offsets[id] && positions[rank - count] >= left);
        answer = {id, count};
        if (count >= (right - left + 1) / 2) return answer;
      }
    }
    return answer;
  }

 public:
  using value_type = T;
  using size_type = index;
  using result_type = std::pair<T, index>;
  using execution_type = Execution;
  static_range_mode() = default;
  template <std::ranges::input_range R>
    requires std::same_as<std::ranges::range_value_t<R>, T>
  explicit static_range_mode(R &&values, static_range_mode_options options = {})
      : options_(checked(options)), occurrence_(std::forward<R>(values)) {
    build();
  }
  explicit static_range_mode(static_occurrence_index<T> occurrences, static_range_mode_options options = {})
      : options_(checked(options)), occurrence_(std::move(occurrences)) {
    build();
  }
  static_range_mode(const static_range_mode &) = default;
  static_range_mode &operator=(const static_range_mode &other) {
    if (this != &other) {
      static_range_mode temporary(other);
      swap(temporary);
    }
    return *this;
  }
  static_range_mode(static_range_mode &&other) noexcept { swap(other); }
  static_range_mode &operator=(static_range_mode &&other) noexcept {
    if (this != &other) {
      static_range_mode temporary(std::move(other));
      swap(temporary);
    }
    return *this;
  }
  [[nodiscard]] index size() const noexcept { return occurrence_.size(); }
  [[nodiscard]] bool empty() const noexcept { return occurrence_.empty(); }
  [[nodiscard]] index distinct_size() const noexcept { return occurrence_.distinct_size(); }
  [[nodiscard]] index max_frequency() const noexcept { return occurrence_.max_frequency(); }
  [[nodiscard]] range_mode_strategy strategy() const noexcept { return strategy_; }
  [[nodiscard]] const static_occurrence_index<T> &occurrences() const noexcept { return occurrence_; }
  [[nodiscard]] T operator[](index i) const noexcept { return occurrence_[i]; }
  // 条件: 0 <= left < right <= size()。クエリは確保も変更もしない。
  [[nodiscard]] result_type query(index left, index right) const noexcept {
    assert(left < right && right <= size());
    const index length = right - left;
    if (length == size()) return decode({occurrence_.global_mode_id(), max_frequency()});
    if (length == 1 || strategy_ == range_mode_strategy::distinct) return {occurrence_[left], 1};
    if (strategy_ == range_mode_strategy::constant) return {occurrence_.dictionary()[0], length};
    if (strategy_ == range_mode_strategy::binary) {
      const index count = prefix_[right] - prefix_[left];
      return decode(count >= length - count ? mode_index{0, count} : mode_index{1, length - count});
    }
    if (strategy_ == range_mode_strategy::frequency_layers || strategy_ == range_mode_strategy::heavy_light)
      return decode(query_layers(left, right));
    if (!certificate_.empty() && certificate_[left] < right)
      return {occurrence_[certificate_[left]], max_frequency()};
    return decode(strategy_ == range_mode_strategy::dense_prefix ? query_dense(left, right) : query_blocks(left, right));
  }
  [[nodiscard]] result_type mode(index left, index right) const noexcept { return query(left, right); }
  std::size_t storage_bytes() const noexcept {
    return occurrence_.storage_bytes() +
           sizeof(index) * (prefix_.capacity() + layers_.capacity() + heavy_prefix_.capacity() +
                            heavy_ids_.capacity() + certificate_.capacity()) +
           sizeof(mode_index) * block_modes_.capacity() + sizeof(std::size_t) * block_row_.capacity();
  }
  void swap(static_range_mode &other) noexcept {
    using std::swap;
    swap(options_, other.options_);
    occurrence_.swap(other.occurrence_);
    swap(strategy_, other.strategy_);
    swap(shift_, other.shift_);
    swap(block_size_, other.block_size_);
    swap(stride_, other.stride_);
    swap(block_count_, other.block_count_);
    swap(light_maximum_, other.light_maximum_);
    swap(heavy_stride_, other.heavy_stride_);
    prefix_.swap(other.prefix_);
    layers_.swap(other.layers_);
    heavy_prefix_.swap(other.heavy_prefix_);
    heavy_ids_.swap(other.heavy_ids_);
    certificate_.swap(other.certificate_);
    block_modes_.swap(other.block_modes_);
    block_row_.swap(other.block_row_);
  }
  friend void swap(static_range_mode &a, static_range_mode &b) noexcept { a.swap(b); }
};
template <std::ranges::input_range R>
static_range_mode(R &&, static_range_mode_options = {}) -> static_range_mode<std::ranges::range_value_t<R>>;

}  // namespace canard

namespace yosupo_403022_impl {
// 元のコードは Linux x86 で AVX2 の道を選んでいた。ここでは __AVX2__ のときだけ AVX2 にする。
#ifdef __AVX2__
using execution = canard::execution::avx2;
#else
using execution = canard::execution::scalar;
#endif
}  // namespace yosupo_403022_impl

struct Solver {
  canard::static_range_mode<std::uint32_t, yosupo_403022_impl::execution> mode;

  explicit Solver(const std::vector<int> &a) : mode(to_values(a)) {}

  static std::vector<std::uint32_t> to_values(const std::vector<int> &a) {
    std::vector<std::uint32_t> v(a.size());
    for (std::size_t i = 0; i < a.size(); ++i) v[i] = static_cast<std::uint32_t>(a[i]);
    return v;
  }

  std::array<int, 2> query(int l, int r) {
    const auto got = mode.query(static_cast<std::uint32_t>(l), static_cast<std::uint32_t>(r));
    return {(int)got.first, (int)got.second};
  }
};
