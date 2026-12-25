// https://onlinejudge.u-aizu.ac.jp/problems/DSL_2_D の reinsirk さんの提出 https://onlinejudge.u-aizu.ac.jp/solutions/problem/DSL_2_D/review/11803200/reinsirk/C++23 (1 ms、sirkit の記録の値) の写し。
// sirkit-cpp-library (CC0-1.0) の DataStructure/Interval_Map.cpp を使う (sirkit のテストの名前は interval_map_range_assign)。
// 入出力も元のままにして、元の判定で測られたものと同じにした。
#define SKIP_RUNTIME_CHECKS
// Verify: https://onlinejudge.u-aizu.ac.jp/problems/DSL_2_D
// Submission: https://onlinejudge.u-aizu.ac.jp/solutions/problem/DSL_2_D/review/11803200/reinsirk/C++23

// Library: DataStructure/Interval_Map.cpp
// SPDX-License-Identifier: CC0-1.0
// ドキュメント: https://github.com/reinsirk/sirkit-cpp-library/blob/main/Document/interval_map.md
//
// API一覧
// IntervalMap: std::vectorを渡して要素型を推論できる。
// IntervalMap<T>(): 空列。IntervalMap(n,value): 長さnの一様な列。各O(1)。
// IntervalMap(values): 初期列を連続する同値ごとにまとめて構築。O(n)時間。
// size()/empty()/run_count(): 列の長さ/空か/極大同値区間数。O(1)。
// get(i): 位置iの値へのconst参照。run_at(i): iを含む極大同値区間Run{left,right,value}のコピー。各O(log(r+1))。
// assign(l,r,value): 半開区間を置き換え、隣接する同値区間を統合。O(log(区間数+1)+削除する境界数)。
// runs(): 全区間のコピーを左端順に返す。O(区間数+1)時間と領域。
// Tはコピー構築可能。==は同値関係。列の保持領域は区間数に比例。更新の確保失敗時は内容を保つ。
// 0始まりの添字・半開区間。検査有効時に範囲外はout_of_range。コピーは独立、ムーブ元は空列。


// SIRKIT_NAMESPACE_V1: 公開APIはsirkit、既存のgeoはsirkit::geo、内部部品はsirkit::detail。
#include <cstddef>
#include <iterator>
#include <map>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>


// SIRKIT_NAMESPACE_OPEN_V1
namespace sirkit {
#ifndef SIRKIT_INTERVAL_MAP_DEFINED
#define SIRKIT_INTERVAL_MAP_DEFINED

template <class T>
class IntervalMap
{
    using Map = std::map<std::size_t, T>;
    Map starts_;
    std::size_t size_ = 0;

    [[nodiscard]] typename Map::const_iterator locate(std::size_t position) const
    {
#ifndef SKIP_RUNTIME_CHECKS
        if (position >= size_)
        {
            throw std::out_of_range("IntervalMap: position");
        }
#endif
        return std::prev(starts_.upper_bound(position));
    }

    [[nodiscard]] std::size_t end_of(typename Map::const_iterator run) const
    {
        const auto next = std::next(run);
        return next == starts_.end() ? size_ : next->first;
    }

public:
    struct Run
    {
        std::size_t left, right;
        T value;
    };

    IntervalMap() = default;

    IntervalMap(std::size_t size, const T &value) : size_(size)
    {
        if (size_ != 0)
        {
            starts_.emplace(0, value);
        }
    }

    explicit IntervalMap(std::span<const T> values) : size_(values.size())
    {
        for (std::size_t i = 0; i < size_; ++i)
        {
            if (starts_.empty() || !(starts_.rbegin()->second == values[i]))
            {
                starts_.emplace_hint(starts_.end(), i, values[i]);
            }
        }
    }

    IntervalMap(const IntervalMap &) = default;

    IntervalMap(IntervalMap &&other) noexcept(std::is_nothrow_move_constructible_v<Map>)
        : starts_(std::move(other.starts_)), size_(std::exchange(other.size_, 0))
    {
        other.starts_.clear();
    }

    IntervalMap &operator=(IntervalMap other) noexcept
    {
        starts_.swap(other.starts_);
        std::swap(size_, other.size_);
        return *this;
    }

    [[nodiscard]] std::size_t size() const noexcept
    {
        return size_;
    }

    [[nodiscard]] bool empty() const noexcept
    {
        return size_ == 0;
    }

    [[nodiscard]] std::size_t run_count() const noexcept
    {
        return starts_.size();
    }

    [[nodiscard]] const T &get(std::size_t position) const
    {
        return locate(position)->second;
    }

    [[nodiscard]] Run run_at(std::size_t position) const
    {
        const auto run = locate(position);
        return {run->first, end_of(run), run->second};
    }

    [[nodiscard]] std::vector<Run> runs() const
    {
        std::vector<Run> result;
        result.reserve(starts_.size());
        for (auto it = starts_.begin(); it != starts_.end(); ++it)
        {
            result.push_back({it->first, end_of(it), it->second});
        }
        return result;
    }

    void assign(std::size_t left, std::size_t right, const T &value)
    {
#ifndef SKIP_RUNTIME_CHECKS
        if (left > right || right > size_)
        {
            throw std::out_of_range("IntervalMap: interval");
        }
#endif
        if (left == right)
        {
            return;
        }

        auto erase_begin = starts_.lower_bound(left);
        auto erase_end = starts_.upper_bound(right);
        Map replacements;

        const bool joins_left = erase_begin != starts_.begin() && std::prev(erase_begin)->second == value;
        if (!joins_left)
        {
            if (erase_begin != starts_.end() && erase_begin->first == left && erase_begin->second == value)
            {
                ++erase_begin;
            }
            else
            {
                replacements.emplace(left, value);
            }
        }
        if (right < size_)
        {
            const auto right_run = std::prev(erase_end);
            if (!(right_run->second == value))
            {
                if (right_run->first == right)
                {
                    erase_end = right_run;
                }
                else
                {
                    replacements.emplace(right, right_run->second);
                }
            }
        }

        // 比較と最大2ノードの確保を済ませてから区間境界を入れ替える。
        starts_.erase(erase_begin, erase_end);
        starts_.merge(replacements);
    }
};

template <class T, class Allocator>
IntervalMap(const std::vector<T, Allocator> &)
    -> IntervalMap<T>;

#endif

} // namespace sirkit
// SIRKIT_NAMESPACE_CLOSE_V1
// SIRKIT_NAMESPACE_END_V1


namespace sirkit {}
using namespace sirkit;

// SPDX-License-Identifier: CC0-1.0
// Verify I/O: Verify/current/common/fast_io.hpp
// SPDX-License-Identifier: CC0-1.0
#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#ifndef SIRKIT_VERIFY_FAST_IO_DEFINED
#define SIRKIT_VERIFY_FAST_IO_DEFINED

// VerifyInput(file=stdin): 非所有のFILEから読む。別の入力方式と混用しない。
// >> 整数: 64bit以下の十進整数を読む。検査省略時は値域内の正しい入力を前提とする。
// >> char/string: 空白を飛ばし、1文字／空白までの文字列を読む。
// >> 浮動小数点: 十進文字列を変換する。通常のCロケールで使う。
// bool / !: 直前までの読み取りが成功しているか／失敗したかを返す。
class VerifyInput {
    static constexpr std::size_t buffer_size = 1 << 17;
    std::FILE* file_;
    std::array<unsigned char, buffer_size + 1> buffer_;
    std::size_t position_ = 0, size_ = 0;
    bool good_ = true;

    int peek() {
        if (position_ == size_) {
            size_ = std::fread(buffer_.data(), 1, buffer_size, file_);
            buffer_[size_] = 0; // 補充後の末尾は常に数字でない番兵。
            position_ = 0;
            if (size_ == 0) return EOF;
        }
        return buffer_[position_];
    }

    int skip_space() {
        int c;
        while ((c = peek()) != EOF && c <= ' ') ++position_;
        if (c == EOF) good_ = false;
        return c;
    }

public:
    explicit VerifyInput(std::FILE* file = stdin) : file_(file) {}
    VerifyInput(const VerifyInput&) = delete;
    VerifyInput& operator=(const VerifyInput&) = delete;

    explicit operator bool() const noexcept { return good_; }
    bool operator!() const noexcept { return !good_; }

    template<class T>
        requires (std::is_integral_v<T> && sizeof(T) <= sizeof(std::uint64_t)
                  && !std::is_same_v<T, char>)
    VerifyInput& operator>>(T& result) {
        if (!good_) return *this;
        int c = skip_space();
        if (c == EOF) return *this;
        bool negative = false;
        if (c == '-' || c == '+') {
            negative = c == '-';
            ++position_;
            c = peek();
        }
        if (c == EOF) {
            good_ = false;
            return *this;
        }
#ifndef SKIP_RUNTIME_CHECKS
        if (c < '0' || c > '9') {
            good_ = false;
            return *this;
        }
        // 先頭の0を除けば、20桁以下の末尾直前の値はuint64_tに収まる。
        while (c == '0') {
            ++position_;
            c = peek();
        }
        std::uint64_t previous = 0;
        unsigned last_digit = 0;
        std::size_t digits = 0;
#endif
        std::uint64_t value = 0;
#ifdef SKIP_RUNTIME_CHECKS
        // バッファ末尾の番兵で内側の範囲判定を省き、数字が境界をまたぐときだけ補充する。
        for (;;) {
            const unsigned char* first = buffer_.data() + position_;
            const unsigned char* cursor = first;
            while (static_cast<unsigned>(*cursor - '0') < 10) {
                value = value * 10 + static_cast<unsigned>(*cursor - '0');
                ++cursor;
            }
            position_ += static_cast<std::size_t>(cursor - first);
            if (position_ != size_) break;
            c = peek();
            if (c == EOF) break;
        }
#else
        while (c >= '0' && c <= '9') {
            previous = value;
            last_digit = static_cast<unsigned>(c - '0');
            if (digits <= 20) ++digits;
            value = value * 10 + static_cast<unsigned>(c - '0');
            ++position_;
            c = peek();
        }
#endif
#ifndef SKIP_RUNTIME_CHECKS
        constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
        if ((c != EOF && c > ' ') || digits > 20
            || (digits == 20 && (previous > maximum / 10
                || (previous == maximum / 10 && last_digit > maximum % 10)))) {
            good_ = false;
            return *this;
        }
        std::uint64_t limit = static_cast<std::uint64_t>(std::numeric_limits<T>::max());
        if constexpr (std::is_signed_v<T>) limit += negative;
        else if (negative && value != 0) good_ = false;
        if (value > limit) good_ = false;
        if (!good_) return *this;
#endif
        if constexpr (std::is_signed_v<T>) {
            constexpr std::uint64_t minimum_magnitude =
                static_cast<std::uint64_t>(std::numeric_limits<T>::max()) + 1;
            // -(最小値)は評価せず、絶対値が最大値+1のときだけ最小値を使う。
            result = negative
                ? (value == minimum_magnitude ? std::numeric_limits<T>::min()
                                  : static_cast<T>(-static_cast<T>(value)))
                : static_cast<T>(value);
        } else result = static_cast<T>(value);
        return *this;
    }

    VerifyInput& operator>>(char& result) {
        if (!good_) return *this;
        const int c = skip_space();
        if (c != EOF) {
            result = static_cast<char>(c);
            ++position_;
        }
        return *this;
    }

    VerifyInput& operator>>(std::string& result) {
        if (!good_) return *this;
        int c = skip_space();
        if (c == EOF) return *this;
        result.clear();
        for (;;) {
            const std::size_t first = position_;
            while (position_ < size_ && buffer_[position_] > ' ') ++position_;
            result.append(reinterpret_cast<const char*>(buffer_.data() + first), position_ - first);
            if (position_ != size_ || peek() == EOF) break;
        }
        return *this;
    }

    template<class T> requires std::is_floating_point_v<T>
    VerifyInput& operator>>(T& result) {
        std::string token;
        *this >> token;
        if (!good_) return *this;
#ifndef SKIP_RUNTIME_CHECKS
        char* end = nullptr;
        const long double value = std::strtold(token.c_str(), &end);
        if (end != token.c_str() + token.size()) good_ = false;
        else result = static_cast<T>(value);
#else
        result = static_cast<T>(std::strtold(token.c_str(), nullptr));
#endif
        return *this;
    }
};

// VerifyOutput(file=stdout): 非所有のFILEへ書く。破棄時にflushし、FILEは閉じない。
// << 整数/char/文字列/浮動小数点: 値を出力する。整数は64bit以下に対応する。
// fixed(digits): 浮動小数点を小数点以下digits桁で出力する（digits>=0）。
// flush(): バッファの内容をFILEへ渡す。bool / !で書き込み失敗を確認できる。
class VerifyOutput {
    static constexpr std::size_t buffer_size = 1 << 17;
    std::FILE* file_;
    std::array<char, buffer_size> buffer_;
    std::size_t size_ = 0;
    int precision_ = 6;
    bool fixed_ = false, good_ = true;

    void write(std::string_view text) {
        while (!text.empty() && good_) {
            if (size_ == buffer_.size()) flush();
            const auto count = std::min(text.size(), buffer_.size() - size_);
            std::memcpy(buffer_.data() + size_, text.data(), count);
            size_ += count;
            text.remove_prefix(count);
        }
    }

public:
    explicit VerifyOutput(std::FILE* file = stdout) : file_(file) {}
    VerifyOutput(const VerifyOutput&) = delete;
    VerifyOutput& operator=(const VerifyOutput&) = delete;
    ~VerifyOutput() { flush(); }

    explicit operator bool() const noexcept { return good_; }
    bool operator!() const noexcept { return !good_; }

    VerifyOutput& fixed(int digits) {
        if (digits < 0) throw std::invalid_argument("negative output precision");
        fixed_ = true;
        precision_ = digits;
        return *this;
    }

    void flush() noexcept {
        std::size_t written = 0;
        while (written < size_ && good_) {
            const auto count = std::fwrite(buffer_.data() + written, 1, size_ - written, file_);
            if (count == 0) good_ = false;
            written += count;
        }
        size_ = 0;
    }

    template<class T>
        requires (std::is_integral_v<T> && sizeof(T) <= sizeof(std::uint64_t)
                  && !std::is_same_v<T, char>)
    VerifyOutput& operator<<(T value) {
        if constexpr (std::is_same_v<T, bool>) return *this << static_cast<char>('0' + value);
        else {
            constexpr std::size_t capacity = std::numeric_limits<std::uint64_t>::digits10 + 3;
            if (buffer_.size() - size_ < capacity) flush();
            if (!good_) return *this;
            const auto end = std::to_chars(buffer_.data() + size_, buffer_.data() + size_ + capacity, value).ptr;
            size_ = static_cast<std::size_t>(end - buffer_.data());
            return *this;
        }
    }

    VerifyOutput& operator<<(char value) {
        if (size_ == buffer_.size()) flush();
        if (good_) buffer_[size_++] = value;
        return *this;
    }

    VerifyOutput& operator<<(std::string_view value) { write(value); return *this; }
    VerifyOutput& operator<<(const std::string& value) { write(value); return *this; }
    VerifyOutput& operator<<(const char* value) { write(value); return *this; }

    template<class T> requires std::is_floating_point_v<T>
    VerifyOutput& operator<<(T value) {
        char local[128];
        const char* format = fixed_ ? "%.*Lf" : "%.*Lg";
        const int count = std::snprintf(local, sizeof(local), format, precision_,
                                        static_cast<long double>(value));
        if (count < 0) good_ = false;
        else if (static_cast<std::size_t>(count) < sizeof(local))
            write(std::string_view(local, static_cast<std::size_t>(count)));
        else {
            std::vector<char> text(static_cast<std::size_t>(count) + 1);
            std::snprintf(text.data(), text.size(), format, precision_, static_cast<long double>(value));
            write(std::string_view(text.data(), static_cast<std::size_t>(count)));
        }
        return *this;
    }
};

inline VerifyInput verify_in;
inline VerifyOutput verify_out;
#endif


#include <cstddef>
#include <limits>

int main()
{
    std::size_t n{}, q{};
    verify_in >> n >> q;
    sirkit::IntervalMap<int> values(n, std::numeric_limits<int>::max());
    for (std::size_t i = 0; i < q; ++i)
    {
        int type{};
        std::size_t left{};
        verify_in >> type >> left;
        if (type == 0)
        {
            std::size_t right{};
            int value{};
            verify_in >> right >> value;
            values.assign(left, right + 1, value);
        }
        else
        {
            verify_out << values.get(left) << '\n';
        }
    }
}
