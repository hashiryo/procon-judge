#pragma once
#include "common.hpp"

// 愚直解。Samuelson–Berkowitz の方法で、割り算を使わずに特性多項式を求める O(n^4)。
// どの可換環でも成り立つので、法が合成数でも素数でも同じ道で求まる。参照実装とは別の考え方。
// 返すのは x^n, x^(n-1), ..., x^0 の係数 (v[0] = 1) なので、最後に逆順にして返す。
namespace berkowitz_brute {

inline u32 addm(u32 x, u32 y, u32 m) {
    u32 s = x + y;
    return s >= m ? s - m : s;
}
inline u32 subm(u32 x, u32 y, u32 m) { return x >= y ? x - y : x + m - y; }
inline u32 mulm(u32 x, u32 y, u32 m) { return (u32)((u64)x * y % m); }

// det(xI - A)。A_k を右下の (n-k) x (n-k) の小行列として、v <- T_k v を k = n-1 から 0 まで回す。
// T_k は (sz+1) x sz の Toeplitz 行列で、T[i][j] は i - j = 0 で 1、1 で -a_{kk}、d >= 2 で -R A^(d-2) C。
// R は A_k の 0 行目の右、C は 0 列目の下。
inline vector<u32> charpoly(const vector<vector<u32>>& A, u32 m) {
    const int n = (int)A.size();
    vector<u32> v(1, u32(1 % m));
    for (int k = n - 1; k >= 0; --k) {
        const int sz = n - k;
        vector<u32> z(sz - 1), w(sz - 1);
        for (int i = 0; i + 1 < sz; ++i) z[i] = A[k + 1 + i][k];
        for (int j = 0; j < sz - 1; ++j) {
            u32 s = 0;
            for (int i = 0; i + 1 < sz; ++i) s = addm(s, mulm(A[k][k + 1 + i], z[i], m), m);
            w[j] = s;
            vector<u32> nz(sz - 1, 0);
            for (int i = 0; i + 1 < sz; ++i)
                for (int l = 0; l + 1 < sz; ++l) nz[i] = addm(nz[i], mulm(A[k + 1 + i][k + 1 + l], z[l], m), m);
            z.swap(nz);
        }
        vector<u32> nv(sz + 1, 0);
        for (int i = 0; i <= sz; ++i)
            for (int j = 0; j < sz; ++j) {
                const int d = i - j;
                if (d == 0) nv[i] = addm(nv[i], v[j], m);
                else if (d == 1) nv[i] = subm(nv[i], mulm(A[k][k], v[j], m), m);
                else if (d >= 2) nv[i] = subm(nv[i], mulm(w[d - 2], v[j], m), m);
            }
        v.swap(nv);
    }
    reverse(v.begin(), v.end());
    return v;
}
}  // namespace berkowitz_brute

inline vector<u32> run(int n, u32 mod, const vector<vector<u32>>& M) {
    (void)n;  // n = M.size()
    return berkowitz_brute::charpoly(M, mod);
}
