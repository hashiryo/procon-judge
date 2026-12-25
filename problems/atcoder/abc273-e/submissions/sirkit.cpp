// https://atcoder.jp/contests/abc273/tasks/abc273_e の reinsirk さんの提出 https://atcoder.jp/contests/abc273/submissions/81194479 (75 ms、sirkit の記録の値) の写し。
// sirkit-cpp-library (CC0-1.0) の DataStructure/Persistent_Stack.cpp を使う (sirkit のテストの名前は persistent_stack_notebook)。
// 入出力も元のままにして、元の判定で測られたものと同じにした。
#define SKIP_RUNTIME_CHECKS
// Verify-SHA256: a1f88c8077384c356722eab27695ce8bfe81401eeb929a1195a04380f6f14065
// Verify: https://atcoder.jp/contests/abc273/tasks/abc273_e
// Submission: https://atcoder.jp/contests/abc273/submissions/81194479

// Library: DataStructure/Persistent_Stack.cpp
// SPDX-License-Identifier: CC0-1.0
// ドキュメント: https://github.com/reinsirk/sirkit-cpp-library/blob/main/Document/persistent_stack.md
//
// API一覧
// PersistentStack<T>(): 空のスタックを作る。version_typeはsize_t、kEmptyは空の版。O(1)。
// emplace(version,args...): 指定版の末尾に値を構築した新しい版。元の版を保持する。償却O(1)。
// push(version,value): 値をコピーまたはムーブして追加する。償却O(1)。
// pop(version): 末尾を除いた既存の版。空ならkEmpty。O(1)。
// top(version): 非空の版の末尾をconst参照で返す。以降の追加でも参照は有効。O(1)。
// size(version)/empty(version): 版の要素数・空判定。O(1)。
// node_count(): 保存している全追加ノード数。O(1)。領域は追加回数Nに対してO(N+1)。
// 版は同じオブジェクトで取得した値。検査有効時は存在しない版と空版のtopでout_of_range。


// SIRKIT_NAMESPACE_V1: 公開APIはsirkit、既存のgeoはsirkit::geo、内部部品はsirkit::detail。
#include <concepts>
#include <cstddef>
#include <deque>
#include <stdexcept>
#include <utility>


// SIRKIT_NAMESPACE_OPEN_V1
namespace sirkit {
#ifndef SIRKIT_PERSISTENT_STACK_DEFINED
#define SIRKIT_PERSISTENT_STACK_DEFINED

template <class T>
class PersistentStack
{
public:
    using version_type = std::size_t;
    static constexpr version_type kEmpty = 0;

    PersistentStack() = default;
    PersistentStack(const PersistentStack &) requires std::constructible_from<T, const T &> = default;
    PersistentStack(PersistentStack &&) = default;

    PersistentStack &operator=(PersistentStack other) noexcept
    {
        nodes_.swap(other.nodes_);
        return *this;
    }

    template <class... Args>
        requires std::constructible_from<T, Args...>
    [[nodiscard]] version_type emplace(version_type version, Args &&...args)
    {
        const auto new_size = size(version) + 1;
        nodes_.emplace_back(version, new_size, std::forward<Args>(args)...);
        return nodes_.size();
    }

    [[nodiscard]] version_type push(version_type version, const T &value)
        requires std::constructible_from<T, const T &>
    {
        return emplace(version, value);
    }

    [[nodiscard]] version_type push(version_type version, T &&value)
        requires std::constructible_from<T, T &&>
    {
        return emplace(version, std::move(value));
    }

    [[nodiscard]] version_type pop(version_type version) const
    {
        CheckVersion(version);
        return version == kEmpty ? kEmpty : nodes_[version - 1].previous;
    }

    [[nodiscard]] const T &top(version_type version) const
    {
        CheckVersion(version);
#ifndef SKIP_RUNTIME_CHECKS
        if (version == kEmpty)
        {
            throw std::out_of_range("PersistentStack: empty version");
        }
#endif
        return nodes_[version - 1].value;
    }

    [[nodiscard]] std::size_t size(version_type version) const
    {
        CheckVersion(version);
        return version == kEmpty ? 0 : nodes_[version - 1].size;
    }

    [[nodiscard]] bool empty(version_type version) const
    {
        CheckVersion(version);
        return version == kEmpty;
    }

    [[nodiscard]] std::size_t node_count() const noexcept
    {
        return nodes_.size();
    }

private:
    struct Node
    {
        T value;
        version_type previous;
        std::size_t size;

        template <class... Args>
        explicit Node(version_type parent, std::size_t length, Args &&...args)
            : value(std::forward<Args>(args)...), previous(parent), size(length)
        {
        }
    };

    void CheckVersion([[maybe_unused]] version_type version) const
    {
#ifndef SKIP_RUNTIME_CHECKS
        if (version > nodes_.size())
        {
            throw std::out_of_range("PersistentStack: invalid version");
        }
#endif
    }

    std::deque<Node> nodes_;
};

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


#include <string>
#include <unordered_map>

int main()
{
    int q;
    verify_in >> q;
    using Stack = sirkit::PersistentStack<int>;
    Stack stack;
    Stack::version_type current = Stack::kEmpty;
    std::unordered_map<int, Stack::version_type> notebook;
    notebook.reserve(static_cast<std::size_t>(q));
    std::string command;
    for (int i = 0; i < q; ++i)
    {
        verify_in >> command;
        if (command == "DELETE")
        {
            current = stack.pop(current);
        }
        else
        {
            int argument;
            verify_in >> argument;
            if (command == "ADD")
            {
                current = stack.push(current, argument);
            }
            else if (command == "SAVE")
            {
                notebook[argument] = current;
            }
            else
            {
                const auto saved = notebook.find(argument);
                current = saved == notebook.end() ? Stack::kEmpty : saved->second;
            }
        }
        verify_out << (stack.empty(current) ? -1 : stack.top(current)) << (i + 1 == q ? '\n' : ' ');
    }
}
