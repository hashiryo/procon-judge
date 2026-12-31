#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12"
# ///
"""複素 FFT の往復 (self-ntt-fft-roundtrip) の入力 (1 ケース 1 行の「n t fill seed」) を作る。

seed 0〜6 は本番のケース。2 の冪の大きさごとに、小さいほど t を大きくして 1 回の手間をそろえる。
fill = 0 は一様乱数、1 は全部 M - 1、2 は全部 0。seed 1000 以上は小さい入力。
"""
import sys

# (n, t, fill)
CASES = [
    (1 << 10, 24, 0),
    (1 << 12, 12, 0),
    (1 << 14, 6, 0),
    (1 << 16, 4, 0),
    (1 << 18, 2, 0),
    (1 << 20, 2, 0),
    (1 << 16, 2, 1),
    (1 << 14, 4, 2),
    (1 << 10, 8, 0),
]


def main() -> None:
    seed = int(sys.argv[1])
    if seed < 1000:
        n, t, fill = CASES[seed]
    else:
        n = 1 << (3 + seed % 8)
        t = 1 + seed % 3
        fill = (seed // 7) % 3
    print(f"{n} {t} {fill} {seed * 1_000_003 + 17}")


if __name__ == "__main__":
    main()
