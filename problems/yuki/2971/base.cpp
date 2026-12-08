// yukicoder No.2971「無理積分」。N を受けて ∫_0^1 sqrt(x^3 + N^3) dx を出す。
// 提出は次を実装する。
//   long double run(long long N);
// 計測はこの 1 回の積分だけで、出力は計測の外で行う。
#include "pj.hpp"
#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
 long long N;
 must_scan(scanf("%lld", &N), 1);

 auto t0= chrono::steady_clock::now();
 long double ans= run(N);
 auto t1= chrono::steady_clock::now();

 printf("%.10Lf\n", ans);
 report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
 return 0;
}
