#pragma once
#include "../common.hpp"

// 参照実装。法 m の Z/MZ 上で、割り算を使わずに特性多項式を求める。
// 上 Hessenberg の形に直す所では、要に単元が無い列を、行列式 1 の 2 行の互除法の組み換えで消す
// (行列式が -1 の組み換えを使うと、相似変換にならず -A の特性多項式になる)。
namespace reference_charpoly {

inline u32 addm(u32 x, u32 y, u32 m) {
    u32 s = x + y;
    return s >= m ? s - m : s;
}
inline u32 subm(u32 x, u32 y, u32 m) { return x >= y ? x - y : x + m - y; }
inline u32 mulm(u32 x, u32 y, u32 m) { return (u32)((u64)x * y % m); }

// A を上 Hessenberg 形 (i >= j + 2 の A[i][j] が 0) にする。相似変換なので特性多項式は変わらない。
inline void hessenberg(vector<vector<u32>>& A, u32 m) {
    const int n = (int)A.size();
    const i64 mm = m;
    auto md = [mm](i64 t) {
        i64 r = t % mm;
        if (r < 0) r += mm;
        return (u32)r;
    };
    for (int k = 0; k + 2 < n; ++k) {
        int p = k + 1;
        while (p < n - 1 && A[p][k] == 0) ++p;
        if (A[p][k] == 0) continue;
        if (p != k + 1) {
            swap(A[p], A[k + 1]);
            for (int i = 0; i < n; ++i) swap(A[i][p], A[i][k + 1]);
        }
        for (int i = k + 2; i < n; ++i) {
            if (A[i][k] == 0) continue;
            // x a + y b = g = gcd(a, b)。行列式 1 の [[x, y], [-b/g, a/g]] を 2 行に、
            // その逆行列 [[a/g, -y], [b/g, x]] を 2 列に掛ける。
            i64 a = A[k + 1][k], b = A[i][k], g = a, bb = b, x0 = 1, x1 = 0, y0 = 0, y1 = 1;
            while (bb) {
                const i64 q = g / bb;
                g -= q * bb, swap(g, bb);
                x0 -= q * x1, swap(x0, x1);
                y0 -= q * y1, swap(y0, y1);
            }
            const u32 cx = md(x0), cy = md(y0), cu = md(-(b / g)), cv = md(a / g);
            for (int j = k; j < n; ++j) {
                const u32 s = addm(mulm(cx, A[k + 1][j], m), mulm(cy, A[i][j], m), m);
                A[i][j] = addm(mulm(cu, A[k + 1][j], m), mulm(cv, A[i][j], m), m);
                A[k + 1][j] = s;
            }
            for (int r = 0; r < n; ++r) {
                const u32 s = subm(mulm(cv, A[r][k + 1], m), mulm(cu, A[r][i], m), m);
                A[r][i] = subm(mulm(cx, A[r][i], m), mulm(cy, A[r][k + 1], m), m);
                A[r][k + 1] = s;
            }
        }
    }
}

// 上 Hessenberg 形 H から、左上 k x k の特性多項式を順に求める。
inline vector<u32> charpoly(vector<vector<u32>> A, u32 m) {
    const int n = (int)A.size();
    hessenberg(A, m);
    vector<vector<u32>> P(n + 1);
    P[0] = {u32(1 % m)};
    for (int k = 0; k < n; ++k) {
        vector<u32>& q = P[k + 1];
        q.assign(k + 2, 0);
        for (int j = 0; j <= k; ++j) {
            q[j + 1] = addm(q[j + 1], P[k][j], m);
            q[j] = subm(q[j], mulm(A[k][k], P[k][j], m), m);
        }
        u32 t = u32(1 % m);
        for (int i = k - 1; i >= 0; --i) {
            t = mulm(t, A[i + 1][i], m);
            if (t == 0) break;
            const u32 coef = mulm(t, A[i][k], m);
            for (int j = 0; j <= i; ++j) q[j] = subm(q[j], mulm(coef, P[i][j], m), m);
        }
    }
    return P[n];
}
}  // namespace reference_charpoly

inline vector<u32> run(int n, u32 mod, const vector<vector<u32>>& M) {
    (void)n;  // n = M.size()
    return reference_charpoly::charpoly(M, mod);
}
