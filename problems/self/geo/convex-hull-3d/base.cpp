// 3 次元凸包 (自作)。入力は n と、続く n 行の x y z (|座標| <= 10^9 の整数)。
// 提出は次を実装する。
//   vector<array<int, 3>> run(const vector<array<long long, 3>> &ps);
// 返す面の頂点は入力の添字で、外から見て反時計回り (外向き)。同じ点は 1 つにまとめ、
// 異なる点が 3 個以下か、全部の点が同一平面か同一直線なら空を返す。
// 面の分け方は 1 つに決まらないので、ハーネスが返された面を確かめる。
// (a) どの面についても、すべての点が面の外側にない (向きの判定 orient3d が 0 以下)。
// (b) 面がすべての有向辺をちょうど 1 回ずつ逆向きに共有する閉じた曲面になっている。
// (c) 体積の 6 倍 (面ごとの原点との向きの和、整数) は、参照の出力とトークンで比べる。
// 確かめが通れば体積の 6 倍だけを 10 進で出す。落ちたら invalid と出し、理由を stderr に書く。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

using i128 = __int128;

namespace {
// a, b, c が外から見て反時計回りの面なら、正は外側 (点 d が面の外)、0 は面上、負は内側。
i128 orient3d(const array<i64, 3> &a, const array<i64, 3> &b, const array<i64, 3> &c,
              const array<i64, 3> &d) {
  const i128 abx = (i128)b[0] - a[0], aby = (i128)b[1] - a[1], abz = (i128)b[2] - a[2];
  const i128 acx = (i128)c[0] - a[0], acy = (i128)c[1] - a[1], acz = (i128)c[2] - a[2];
  const i128 adx = (i128)d[0] - a[0], ady = (i128)d[1] - a[1], adz = (i128)d[2] - a[2];
  return abx * (acy * adz - acz * ady) - aby * (acx * adz - acz * adx) + abz * (acx * ady - acy * adx);
}

string to_dec(i128 v) {
  if (v == 0) return "0";
  bool neg = v < 0;
  unsigned __int128 u = neg ? (unsigned __int128)(-v) : (unsigned __int128)v;
  string s;
  while (u > 0) s.push_back(char('0' + (int)(u % 10))), u /= 10;
  if (neg) s.push_back('-');
  reverse(s.begin(), s.end());
  return s;
}

bool face_is_degenerate(const array<i64, 3> &a, const array<i64, 3> &b, const array<i64, 3> &c) {
  const i128 ux = (i128)b[0] - a[0], uy = (i128)b[1] - a[1], uz = (i128)b[2] - a[2];
  const i128 vx = (i128)c[0] - a[0], vy = (i128)c[1] - a[1], vz = (i128)c[2] - a[2];
  return uy * vz - uz * vy == 0 && uz * vx - ux * vz == 0 && ux * vy - uy * vx == 0;
}
}  // namespace

signed main() {
  FastScanner fs;
  const int n = fs.next_i32();
  vector<array<i64, 3>> ps(n);
  for (auto &p : ps) p[0] = fs.next_int(), p[1] = fs.next_int(), p[2] = fs.next_int();

  const auto t0 = chrono::steady_clock::now();
  vector<array<int, 3>> faces = run(ps);
  const auto t1 = chrono::steady_clock::now();

  const char *why = nullptr;
  auto fail = [&](const char *s) {
    if (!why) why = s;
  };
  // 面の数は、頂点が n 個の三角化された閉曲面なら 2n - 4 以下。
  if ((i64)faces.size() > 2 * (i64)n + 4) fail("too many faces");
  vector<array<i128, 3>> normals;
  if (!why) {
    normals.resize(faces.size());
    for (size_t i = 0; i < faces.size(); ++i) {
      const auto &f = faces[i];
      for (int t = 0; t < 3; ++t) {
        if (f[t] < 0 || n <= f[t]) fail("index out of range");
      }
      if (why) break;
      const auto &a = ps[f[0]], &b = ps[f[1]], &c = ps[f[2]];
      if (face_is_degenerate(a, b, c)) fail("degenerate face");
      const i128 ux = (i128)b[0] - a[0], uy = (i128)b[1] - a[1], uz = (i128)b[2] - a[2];
      const i128 vx = (i128)c[0] - a[0], vy = (i128)c[1] - a[1], vz = (i128)c[2] - a[2];
      normals[i] = {uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx};
    }
  }
  // (a) どの面についても、すべての点が面の外側にない。面の外側の向きは、法線 (b-a)x(c-a) と
  // (p-a) の内積で見る (orient3d と同じ式で、面ごとに法線を 1 回だけ作る)。
  if (!why) {
    for (size_t i = 0; i < faces.size(); ++i) {
      const auto &f = faces[i];
      const auto &a = ps[f[0]];
      const i128 nx = normals[i][0], ny = normals[i][1], nz = normals[i][2];
      for (int t = 0; t < n; ++t) {
        const auto &p = ps[t];
        if (nx * ((i128)p[0] - a[0]) + ny * ((i128)p[1] - a[1]) + nz * ((i128)p[2] - a[2]) > 0) {
          fail("point outside face");
          break;
        }
      }
      if (why) break;
    }
  }
  // (b) すべての有向辺が逆向きの辺とちょうど 1 回ずつ組になる。
  if (!why) {
    vector<u64> es;
    es.reserve(faces.size() * 3);
    for (const auto &f : faces) {
      for (int e = 0; e < 3; ++e) {
        const u64 u = (u64)(u32)f[e], v = (u64)(u32)f[(e + 1) % 3];
        es.push_back((u << 32) | v);
      }
    }
    sort(es.begin(), es.end());
    for (size_t i = 1; i < es.size(); ++i) {
      if (es[i] == es[i - 1]) {
        fail("duplicate directed edge");
        break;
      }
    }
    if (!why) {
      for (const u64 k : es) {
        const u64 rev = ((k & 0xffffffffULL) << 32) | (k >> 32);
        if (!binary_search(es.begin(), es.end(), rev)) {
          fail("unpaired directed edge");
          break;
        }
      }
    }
  }
  // (c) 体積の 6 倍。外向きの面なら面ごとの a . (b x c) の和になる。
  i128 vol6 = 0;
  if (!why) {
    const array<i64, 3> zero = {0, 0, 0};
    for (const auto &f : faces) vol6 += orient3d(zero, ps[f[0]], ps[f[1]], ps[f[2]]);
  }

  if (!why) {
    const string s = to_dec(vol6);
    fputs(s.c_str(), stdout);
    fputc('\n', stdout);
  } else {
    fprintf(stderr, "invalid: %s\n", why);
    fputs("invalid\n", stdout);
  }
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
