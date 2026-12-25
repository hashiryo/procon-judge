#pragma once
// Library Checker の data_structure/static_range_sum_with_upper_bound の reinsirk さんの提出 https://judge.yosupo.jp/submission/422904
// (2026-12-10、ケースの最大 237 ms、10 ケース) の写し。sirkit-cpp-library (CC0-1.0) の DataStructure/Weighted_Wavelet_Matrix.cpp を使う。
// 提出のライブラリ部分 (先頭から using namespace sirkit; まで) をそのまま写し、入出力と main を外して、このハーネスの Solver を足した。改行は CRLF を LF にした。
#define SKIP_RUNTIME_CHECKS
// Verify-SHA256: 0d01f888b33cba7e3b9a2dd557f2e350b73d480e292a876b7cbc149ab24a0df5
// Verify: https://judge.yosupo.jp/problem/static_range_sum_with_upper_bound
// Submission: https://judge.yosupo.jp/submission/422901

// Library: DataStructure/Weighted_Wavelet_Matrix.cpp
// SPDX-License-Identifier: CC0-1.0
// 参考（重み和での境界探索）: https://info.atcoder.jp/entry/algorithm_lectures/wavelet_matrix_advanced
// ドキュメント: https://github.com/reinsirk/sirkit-cpp-library/blob/main/Document/weighted_wavelet_matrix.md
//
// API一覧
// WeightedWaveletMatrix<Key,Sum>(keys,weights): 同じ長さのキー列と重み列。サイズはINT_MAX以下。
// sum(l,r): 元の位置区間[l,r)の重み和。O(1)。
// count_sum_less/less_equal(l,r,x): キーがx未満／以下の個数と重み和。O(1+B)。
// count_sum(l,r,lo,hi): lo<=key<hiの個数と重み和。lo>=hiはゼロ。O(1+B)。
// partition_prefix_by_key(l,r,pred): pred(key,{個数,重み和})をkey以下の集計に適用する。
// KeyPrefix{first_rejected,accepted}: 全体のキー順で最初の偽のキーと、それより小さいキーの集計。
//   すべて真ならnulloptと区間全体の集計。同じキーは一括で扱う。判定は真の後に偽が続くこと。O(1+B)。
// size()/empty(): 要素数／空か。O(1)。Bは異なるキーの個数σに対しceil(log2(σ))、空では0。
// 構築O(1+n log(n+1))時間、格納O(1+n(1+B))領域。キーは全順序、Sum{}は加法の単位元。
// 整数の和は型の幅で剰余演算。その他のSumは可換な加法と減法を備える。


// SIRKIT_NAMESPACE_V1: 公開APIはsirkit、既存のgeoはsirkit::geo、内部部品はsirkit::detail。
#include <algorithm>
#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>


// SIRKIT_NAMESPACE_OPEN_V1
namespace sirkit {
#ifndef SIRKIT_WEIGHTED_WAVELET_MATRIX_DEFINED
#define SIRKIT_WEIGHTED_WAVELET_MATRIX_DEFINED

namespace /*SIRKIT_NS_REWRITE_V1:D:cmVpbnNpcms6OmRldGFpbA==*/detail/*SIRKIT_NS_REWRITE_END_V1*/
{
template <class S, bool Integral = std::is_integral_v<S> && !std::is_same_v<S, bool>>
struct WeightedWaveletStorage
{
    using Type = S;
};

template <class S>
struct WeightedWaveletStorage<S, true>
{
    using Type = std::make_unsigned_t<S>;
};

inline std::size_t CheckedWeightedWaveletSize(std::size_t count)
{
    if (count > static_cast<std::size_t>(std::numeric_limits<int>::max()))
    {
        throw std::length_error("WeightedWaveletMatrix: too many values");
    }
    return count;
}
}

template <std::totally_ordered Key = std::int64_t, class Sum = std::int64_t>
    requires std::copyable<Key> && std::copyable<Sum> && std::default_initializable<Sum>
class WeightedWaveletMatrix
{
    static_assert(!std::is_same_v<Sum, bool>);

public:
    using CountSum = std::pair<std::size_t, Sum>;

    struct KeyPrefix
    {
        std::optional<Key> first_rejected;
        CountSum accepted;
    };

    WeightedWaveletMatrix() = default;

    WeightedWaveletMatrix(std::span<const Key> keys, std::span<const Sum> weights)
    {
        if (keys.size() != weights.size())
        {
            throw std::invalid_argument("WeightedWaveletMatrix: mismatched sizes");
        }
        const auto n = /*SIRKIT_NS_REWRITE_V1:R:OjpyZWluc2lyazo6ZGV0YWls*/::sirkit::detail/*SIRKIT_NS_REWRITE_END_V1*/::CheckedWeightedWaveletSize(keys.size());
        if (n == 0)
        {
            return;
        }

        auto ranks = BuildRanks(keys);
        BuildRankBuckets();
        total_prefix_.reserve(n + 1);
        total_prefix_.emplace_back();
        if (ranks.empty())
        {
            for (const auto &weight : weights)
            {
                total_prefix_.push_back(Add(total_prefix_.back(), Pack(weight)));
            }
            return;
        }

        const int height = std::bit_width(alphabet_.size() - 1);
        std::vector<Stored> ordered(n);
        for (std::size_t i = 0; i < n; ++i)
        {
            ordered[i] = Pack(weights[i]);
            total_prefix_.push_back(Add(total_prefix_.back(), ordered[i]));
        }
        std::vector<Index> next_ranks(n);
        std::vector<Stored> next_weights(n);
        levels_.reserve(height);
        for (int shift = height; shift-- > 0;)
        {
            levels_.emplace_back(n);
            auto &level = levels_.back();
            for (std::size_t block = 0; block + 1 < level.words.size(); ++block)
            {
                const std::size_t start = block * 64;
                const std::size_t count = std::min<std::size_t>(64, n - start);
                std::uint64_t word = 0;
                for (std::size_t bit = 0; bit < count; ++bit)
                {
                    word |= static_cast<std::uint64_t>((ranks[start + bit] >> shift) & 1) << bit;
                }
                level.words[block] = word;
                level.ones_before[block + 1] = level.ones_before[block] + std::popcount(word);
            }
            const std::size_t zeros = n - level.ones_before.back();
            level.zero_prefix.reserve(zeros + 1);
            level.zero_prefix.emplace_back();
            std::size_t zero = 0, one = zeros;
            // 各語の下位ビットからたどって、0と1の組をそれぞれ元の順序で書き出す。
            for (std::size_t block = 0; block + 1 < level.words.size(); ++block)
            {
                const std::size_t start = block * 64;
                auto ones = level.words[block];
                const int padding = static_cast<int>(64 - std::min<std::size_t>(64, n - start));
                auto zero_bits = ~ones & (~std::uint64_t{0} >> padding);
                while (zero_bits != 0)
                {
                    const auto i = start + std::countr_zero(zero_bits);
                    level.zero_prefix.push_back(Add(level.zero_prefix.back(), ordered[i]));
                    next_ranks[zero] = ranks[i];
                    next_weights[zero++] = ordered[i];
                    zero_bits &= zero_bits - 1;
                }
                while (ones != 0)
                {
                    const auto i = start + std::countr_zero(ones);
                    next_ranks[one] = ranks[i];
                    next_weights[one++] = ordered[i];
                    ones &= ones - 1;
                }
            }
            ranks.swap(next_ranks);
            ordered.swap(next_weights);
        }
    }

    WeightedWaveletMatrix(const WeightedWaveletMatrix &) = default;

    WeightedWaveletMatrix &operator=(const WeightedWaveletMatrix &other)
    {
        if (this != &other)
        {
            WeightedWaveletMatrix next(other);
            Swap(next);
        }
        return *this;
    }

    WeightedWaveletMatrix(WeightedWaveletMatrix &&other) noexcept
        : alphabet_(std::move(other.alphabet_)), total_prefix_(std::move(other.total_prefix_)),
          levels_(std::move(other.levels_)), rank_cuts_(std::move(other.rank_cuts_)),
          rank_shift_(other.rank_shift_)
    {
        other.alphabet_.clear();
        other.total_prefix_.clear();
        other.levels_.clear();
        other.rank_cuts_.clear();
    }

    WeightedWaveletMatrix &operator=(WeightedWaveletMatrix &&other) noexcept
    {
        if (this != &other)
        {
            WeightedWaveletMatrix next(std::move(other));
            Swap(next);
        }
        return *this;
    }

    [[nodiscard]] std::size_t size() const noexcept
    {
        return total_prefix_.empty() ? 0 : total_prefix_.size() - 1;
    }

    [[nodiscard]] bool empty() const noexcept
    {
        return size() == 0;
    }

    [[nodiscard]] Sum sum(std::size_t left, std::size_t right) const
    {
        CheckRange(left, right);
        return left == right ? Sum{} : Unpack(Subtract(total_prefix_[right], total_prefix_[left]));
    }

    [[nodiscard]] CountSum count_sum_less(std::size_t left, std::size_t right, const Key &upper) const
    {
        CheckRange(left, right);
        return Export(Below(left, right, LowerRank(upper)));
    }

    [[nodiscard]] CountSum count_sum_less_equal(std::size_t left, std::size_t right, const Key &upper) const
    {
        CheckRange(left, right);
        return Export(Below(left, right, BoundRank<true>(upper)));
    }

    [[nodiscard]] CountSum count_sum(std::size_t left, std::size_t right, const Key &lower, const Key &upper) const
    {
        CheckRange(left, right);
        if (!(lower < upper))
        {
            return {};
        }
        const auto lower_rank = LowerRank(lower);
        const auto upper_rank = LowerRank(upper);
        if constexpr (std::is_integral_v<Stored>)
        {
            if (left == right || lower_rank == upper_rank)
            {
                return {};
            }
            if (lower_rank != 0 && upper_rank != alphabet_.size())
            {
                return Export(Between(left, right, lower_rank, upper_rank));
            }
        }
        const auto low = Below(left, right, lower_rank);
        const auto high = Below(left, right, upper_rank);
        return {high.first - low.first, Unpack(Subtract(high.second, low.second))};
    }

    template <class Predicate>
        requires std::predicate<Predicate &, const Key &, const CountSum &>
    [[nodiscard]] KeyPrefix partition_prefix_by_key(std::size_t left, std::size_t right, Predicate pred) const
    {
        CheckRange(left, right);
        if (alphabet_.empty())
        {
            return {};
        }
        const CountSum all{right - left, Unpack(Subtract(total_prefix_[right], total_prefix_[left]))};
        if (std::invoke(pred, alphabet_.back(), all))
        {
            return {std::nullopt, all};
        }
        Partial accepted{};
        std::size_t first_rank = 0;
        auto shift = levels_.size();
        // 現在の順位範囲の末尾まで読むと判定は偽。範囲より小さいキーの集計を accepted に保つ。
        for (const auto &level : levels_)
        {
            const auto split_rank = first_rank + (std::size_t{1} << --shift);
            const auto left_one = level.rank(left);
            const auto right_one = level.rank(right);
            const auto left_zero = left - left_one;
            const auto right_zero = right - right_one;
            if (split_rank < alphabet_.size())
            {
                const Partial through_zero{
                    accepted.first + (right_zero - left_zero),
                    Add(accepted.second, Subtract(level.zero_prefix[right_zero], level.zero_prefix[left_zero]))};
                const CountSum candidate = Export(through_zero);
                if (std::invoke(pred, alphabet_[split_rank - 1], candidate))
                {
                    accepted = through_zero;
                    first_rank = split_rank;
                    const auto zeros = level.zero_prefix.size() - 1;
                    left = zeros + left_one;
                    right = zeros + right_one;
                    continue;
                }
            }
            left = left_zero;
            right = right_zero;
        }
        return {alphabet_[first_rank], Export(accepted)};
    }

private:
    using Stored = typename /*SIRKIT_NS_REWRITE_V1:R:cmVpbnNpcms6OmRldGFpbA==*/::sirkit::detail/*SIRKIT_NS_REWRITE_END_V1*/::WeightedWaveletStorage<Sum>::Type;
    using Index = std::uint32_t;
    using Partial = std::pair<std::size_t, Stored>;

    struct Level
    {
        // nが64の倍数の場合にもrank(n)で読めるように末尾に0語を置く。
        explicit Level(std::size_t n) : words((n + 63) / 64 + 1), ones_before(words.size())
        {
        }

        [[nodiscard]] std::size_t rank(std::size_t index) const noexcept
        {
            const auto word = index / 64;
            const auto mask = (std::uint64_t{1} << (index % 64)) - 1;
            return ones_before[word] + std::popcount(words[word] & mask);
        }

        std::vector<std::uint64_t> words;
        std::vector<Index> ones_before;
        std::vector<Stored> zero_prefix;
    };

    std::vector<Key> alphabet_;
    std::vector<Stored> total_prefix_;
    std::vector<Level> levels_;
    std::vector<Index> rank_cuts_;
    unsigned rank_shift_ = 0;

    static constexpr bool kCanIndexKeys =
        std::integral<Key> && !std::same_as<Key, bool> && sizeof(Key) <= sizeof(std::uint64_t);

    [[nodiscard]] std::uint64_t KeyOffset(Key key) const noexcept
        requires kCanIndexKeys
    {
        return KeyDistance(alphabet_.front(), key);
    }

    [[nodiscard]] static std::uint64_t KeyDistance(Key minimum, Key key) noexcept
        requires kCanIndexKeys
    {
        using U = std::make_unsigned_t<Key>;
        return static_cast<U>(static_cast<U>(key) - static_cast<U>(minimum));
    }

    void BuildRankBuckets()
    {
        if constexpr (kCanIndexKeys)
        {
            constexpr unsigned bits = 14;
            if (alphabet_.size() < (std::size_t{1} << bits))
            {
                return;
            }
            // 最小キーからの差を使い、上位ビットごとに順位の範囲を区切る。
            const auto span = KeyOffset(alphabet_.back());
            const auto width = std::bit_width(span);
            rank_shift_ = width > bits ? static_cast<unsigned>(width - bits) : 0;
            const auto last = static_cast<std::size_t>(span >> rank_shift_);
            rank_cuts_.resize(last + 2);
            Index rank = 0;
            for (std::size_t bucket = 0; bucket <= last; ++bucket)
            {
                const auto left = static_cast<std::uint64_t>(bucket) << rank_shift_;
                // 最終バケットの左端も最大キー以下なので、末尾のキーまでに止まる。
                while (KeyOffset(alphabet_[rank]) < left)
                {
                    ++rank;
                }
                rank_cuts_[bucket] = rank;
            }
            rank_cuts_.back() = static_cast<Index>(alphabet_.size());
        }
    }

    template <bool Reversed>
    std::vector<Index> BuildOrderedRanks(std::span<const Key> keys)
    {
        std::vector<Index> ranks(keys.size());
        alphabet_.reserve(keys.size());
        alphabet_.push_back(Reversed ? keys.back() : keys.front());
        for (std::size_t offset = 0; offset < keys.size(); ++offset)
        {
            const auto i = Reversed ? keys.size() - 1 - offset : offset;
            if (keys[i] != alphabet_.back())
            {
                alphabet_.push_back(keys[i]);
            }
            ranks[i] = static_cast<Index>(alphabet_.size() - 1);
        }
        return ranks;
    }

    std::vector<Index> BuildDenseRanks(std::span<const Key> keys, Key minimum, std::size_t span)
        requires kCanIndexKeys
    {
        std::vector<Index> rank_by_offset(span + 1);
        // Store a representative index plus one. Zero marks an unused key.
        for (Index i = 0; i < keys.size(); ++i)
        {
            rank_by_offset[KeyDistance(minimum, keys[i])] = i + 1;
        }
        alphabet_.reserve(rank_by_offset.size());
        for (auto &entry : rank_by_offset)
        {
            if (entry != 0)
            {
                const auto representative = entry - 1;
                entry = static_cast<Index>(alphabet_.size());
                alphabet_.push_back(keys[representative]);
            }
        }
        std::vector<Index> ranks(keys.size());
        for (std::size_t i = 0; i < keys.size(); ++i)
        {
            ranks[i] = rank_by_offset[KeyDistance(minimum, keys[i])];
        }
        return ranks;
    }

    std::vector<Index> BuildRanksWithRepeatedKey(std::span<const Key> keys)
        requires kCanIndexKeys
    {
        const Key repeated = keys.front();
        const auto quarter = keys.size() / 4;
        if (keys[quarter] != repeated || keys[2 * quarter] != repeated || keys[3 * quarter] != repeated)
        {
            return {};
        }

        const auto limit = keys.size() / 8;
        std::vector<std::pair<Key, Index>> entries;
        for (Index i = 0; i < keys.size(); ++i)
        {
            if (keys[i] != repeated)
            {
                if (entries.size() == limit)
                {
                    return {};
                }
                entries.emplace_back(keys[i], i);
            }
        }
        const auto less = [](const auto &a, const auto &b) { return a.first < b.first; };
        std::sort(entries.begin(), entries.end(), less);
        const auto split = std::lower_bound(entries.begin(), entries.end(), std::pair{repeated, Index{0}}, less);
        alphabet_.reserve(entries.size() + 1);
        std::vector<Index> ranks(keys.size());
        const auto append = [&](auto first, auto last)
        {
            for (; first != last; ++first)
            {
                const auto &[key, index] = *first;
                if (alphabet_.empty() || alphabet_.back() != key)
                {
                    alphabet_.push_back(key);
                }
                ranks[index] = static_cast<Index>(alphabet_.size() - 1);
            }
        };
        append(entries.begin(), split);
        const auto repeated_rank = static_cast<Index>(alphabet_.size());
        alphabet_.push_back(repeated);
        append(split, entries.end());
        for (std::size_t i = 0; i < keys.size(); ++i)
        {
            if (keys[i] == repeated)
            {
                ranks[i] = repeated_rank;
            }
        }
        return ranks;
    }

    std::vector<Index> BuildPackedRanks(std::span<const Key> keys, Key minimum, Index span)
        requires kCanIndexKeys
    {
        constexpr unsigned kBucketBits = 11;
        constexpr std::size_t kBucketCount = std::size_t{1} << kBucketBits;
        // The caller sorts small inputs directly and uses a dense table for narrower spans.
        const auto shift = std::bit_width(span) - kBucketBits;
        std::array<Index, kBucketCount + 1> ends{};
        for (const auto key : keys)
        {
            ++ends[(KeyDistance(minimum, key) >> shift) + 1];
        }
        for (std::size_t i = 1; i < ends.size(); ++i)
        {
            ends[i] += ends[i - 1];
        }
        std::vector<std::uint64_t> entries(keys.size());
        for (Index i = 0; i < keys.size(); ++i)
        {
            const auto offset = KeyDistance(minimum, keys[i]);
            entries[ends[offset >> shift]++] = (offset << 32) | i;
        }
        const auto less = [](std::uint64_t a, std::uint64_t b) { return (a >> 32) < (b >> 32); };
        auto begin = entries.begin();
        for (std::size_t i = 0; i < kBucketCount; ++i)
        {
            const auto end = entries.begin() + ends[i];
            if (!std::is_sorted(begin, end, less))
            {
                std::sort(begin, end, less);
            }
            begin = end;
        }

        std::vector<Index> ranks(keys.size());
        alphabet_.reserve(keys.size());
        auto previous = std::uint64_t{1} << 32;
        for (const auto entry : entries)
        {
            const auto offset = entry >> 32;
            const auto index = static_cast<Index>(entry);
            if (offset != previous)
            {
                alphabet_.push_back(keys[index]);
                previous = offset;
            }
            ranks[index] = static_cast<Index>(alphabet_.size() - 1);
        }
        return ranks;
    }

    std::vector<Index> BuildRanks(std::span<const Key> keys)
    {
        if constexpr (std::is_integral_v<Key>)
        {
            const Key first = keys.front();
            if (std::all_of(keys.begin(), keys.end(), [first](Key key) { return key == first; }))
            {
                alphabet_.push_back(first);
                return {};
            }

            if constexpr (kCanIndexKeys)
            {
                if (keys.size() >= 8192)
                {
                    if (std::is_sorted(keys.begin(), keys.end()))
                    {
                        return BuildOrderedRanks<false>(keys);
                    }
                    if (std::is_sorted(keys.rbegin(), keys.rend()))
                    {
                        return BuildOrderedRanks<true>(keys);
                    }
                    if (auto ranks = BuildRanksWithRepeatedKey(keys); !ranks.empty())
                    {
                        return ranks;
                    }
                    const auto [minimum, maximum] = std::minmax_element(keys.begin(), keys.end());
                    const auto span = KeyDistance(*minimum, *maximum);
                    if (span < std::min<std::size_t>(keys.size(), 1U << 20))
                    {
                        return BuildDenseRanks(keys, *minimum, static_cast<std::size_t>(span));
                    }
                    if (span <= std::numeric_limits<Index>::max())
                    {
                        return BuildPackedRanks(keys, *minimum, static_cast<Index>(span));
                    }
                }
            }

            std::vector<Index> ranks(keys.size());
            std::vector<std::pair<Key, Index>> entries;
            entries.reserve(keys.size());
            for (Index i = 0; i < keys.size(); ++i)
            {
                entries.emplace_back(keys[i], i);
            }
            std::sort(entries.begin(), entries.end(), [](const auto &a, const auto &b)
            {
                return a.first < b.first;
            });
            alphabet_.reserve(keys.size());
            alphabet_.push_back(entries.front().first);
            for (const auto &[key, index] : entries)
            {
                if (alphabet_.back() != key)
                {
                    alphabet_.push_back(key);
                }
                ranks[index] = static_cast<Index>(alphabet_.size() - 1);
            }
            return ranks;
        }
        else
        {
            alphabet_.assign(keys.begin(), keys.end());
            std::sort(alphabet_.begin(), alphabet_.end());
            alphabet_.erase(std::unique(alphabet_.begin(), alphabet_.end()), alphabet_.end());
            if (alphabet_.size() == 1)
            {
                return {};
            }

            std::vector<Index> ranks(keys.size());
            for (std::size_t i = 0; i < keys.size(); ++i)
            {
                ranks[i] = static_cast<Index>(LowerRank(keys[i]));
            }
            return ranks;
        }
    }

    void Swap(WeightedWaveletMatrix &other) noexcept
    {
        alphabet_.swap(other.alphabet_);
        total_prefix_.swap(other.total_prefix_);
        levels_.swap(other.levels_);
        rank_cuts_.swap(other.rank_cuts_);
        std::swap(rank_shift_, other.rank_shift_);
    }

    void CheckRange(std::size_t left, std::size_t right) const
    {
#ifndef SKIP_RUNTIME_CHECKS
        if (left > right || right > size())
        {
            throw std::out_of_range("WeightedWaveletMatrix: invalid range");
        }
#else
        (void)left;
        (void)right;
#endif
    }

    static Stored Pack(const Sum &value)
    {
        return static_cast<Stored>(value);
    }

    static Sum Unpack(const Stored &value)
    {
        if constexpr (std::is_integral_v<Sum> && std::is_signed_v<Sum>)
        {
            return std::bit_cast<Sum>(value);
        }
        else
        {
            return value;
        }
    }

    static Stored Add(const Stored &a, const Stored &b)
    {
        return static_cast<Stored>(a + b);
    }

    static Stored Subtract(const Stored &a, const Stored &b)
    {
        return static_cast<Stored>(a - b);
    }

    [[nodiscard]] std::size_t LowerRank(const Key &key) const
    {
        return BoundRank<false>(key);
    }

    template <bool Upper>
    [[nodiscard]] std::size_t BoundRank(const Key &key) const
    {
        auto first = alphabet_.begin(), last = alphabet_.end();
        if constexpr (kCanIndexKeys)
        {
            if (!rank_cuts_.empty())
            {
                if (key < alphabet_.front())
                {
                    return 0;
                }
                if (alphabet_.back() < key)
                {
                    return alphabet_.size();
                }
                const auto bucket = static_cast<std::size_t>(KeyOffset(key) >> rank_shift_);
                first += rank_cuts_[bucket];
                last = alphabet_.begin() + rank_cuts_[bucket + 1];
            }
        }
        if constexpr (Upper)
        {
            return static_cast<std::size_t>(std::upper_bound(first, last, key) - alphabet_.begin());
        }
        else
        {
            return static_cast<std::size_t>(std::lower_bound(first, last, key) - alphabet_.begin());
        }
    }

    static CountSum Export(const Partial &value)
    {
        return {value.first, Unpack(value.second)};
    }

    Partial Below(std::size_t left, std::size_t right, std::size_t limit) const
    {
        if (left == right || limit == 0)
        {
            return {};
        }
        if (limit == alphabet_.size())
        {
            return {right - left, Subtract(total_prefix_[right], total_prefix_[left])};
        }
        return BelowFrom(left, right, limit, 0);
    }

    Partial Between(std::size_t left, std::size_t right, std::size_t low, std::size_t high) const
    {
        // Both bounds select the same child until their first differing bit.
        // Contributions from that common path cancel in the difference.
        auto shift = levels_.size();
        const auto differing_bits = static_cast<std::size_t>(std::bit_width(low ^ high));
        const auto common_levels = shift - differing_bits;
        for (const auto &level : std::span(levels_).first(common_levels))
        {
            const auto left_one = level.rank(left);
            const auto right_one = level.rank(right);
            if ((low >> --shift) & 1)
            {
                const auto zeros = level.zero_prefix.size() - 1;
                left = zeros + left_one;
                right = zeros + right_one;
            }
            else
            {
                left -= left_one;
                right -= right_one;
            }
            if (left == right)
            {
                return {};
            }
        }
        const auto below_low = BelowFrom(left, right, low, common_levels);
        const auto below_high = BelowFrom(left, right, high, common_levels);
        return {below_high.first - below_low.first, Subtract(below_high.second, below_low.second)};
    }

    Partial BelowFrom(std::size_t left, std::size_t right, std::size_t limit, std::size_t first_level) const
    {
        // Lower bits after the last one cannot contribute to the answer.
        const auto last_bit = static_cast<std::size_t>(std::countr_zero(limit));
        const auto last_level = levels_.size() - last_bit;
        if (first_level >= last_level)
        {
            return {};
        }
        Partial result{};
        auto level_index = levels_.size() - first_level;
        for (const auto &level : std::span(levels_).subspan(first_level, last_level - first_level - 1))
        {
            const auto shift = --level_index;
            const auto left_one = level.rank(left);
            const auto right_one = level.rank(right);
            const auto left_zero = left - left_one;
            const auto right_zero = right - right_one;
            if ((limit >> shift) & 1)
            {
                result.first += right_zero - left_zero;
                result.second = Add(result.second, Subtract(level.zero_prefix[right_zero], level.zero_prefix[left_zero]));
                const auto zeros = level.zero_prefix.size() - 1;
                left = zeros + left_one;
                right = zeros + right_one;
            }
            else
            {
                left = left_zero;
                right = right_zero;
            }
            if (left == right)
            {
                return result;
            }
        }
        // The final visited bit is one. Its zero side contributes, and there is no next range.
        const auto &last = levels_[last_level - 1];
        const auto left_zero = left - last.rank(left);
        const auto right_zero = right - last.rank(right);
        result.first += right_zero - left_zero;
        result.second = Add(result.second, Subtract(last.zero_prefix[right_zero], last.zero_prefix[left_zero]));
        return result;
    }
};

#endif

} // namespace sirkit
// SIRKIT_NAMESPACE_CLOSE_V1
// SIRKIT_NAMESPACE_END_V1


namespace sirkit {}
using namespace sirkit;

// 提出の main は上限の近いクエリを続けて処理する (先に全部読む) が、このハーネスはクエリを 1 つずつ渡すので、
// 1 つずつ答える count_sum_less_equal だけを使う。
struct Solver {
  WeightedWaveletMatrix<> m;
  static WeightedWaveletMatrix<> build(const std::vector<int> &a) {
    const std::vector<std::int64_t> v(a.begin(), a.end());
    return WeightedWaveletMatrix<>(v, v);
  }
  explicit Solver(const std::vector<int> &a) : m(build(a)) {}
  std::pair<int, long long> count_sum(int l, int r, int x) {
    const auto [c, s] = m.count_sum_less_equal((std::size_t)l, (std::size_t)r, (std::int64_t)x);
    return {(int)c, (long long)s};
  }
};
