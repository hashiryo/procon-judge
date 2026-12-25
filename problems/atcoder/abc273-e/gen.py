"""abc273-e (Notebook) の入力を作る。Q と Q 個のクエリ (ADD x、DELETE、SAVE y、LOAD z) を出す。

seed が 0 から count - 1 までは本番のケース。例の 2 つ、角のケース、Q = 5 × 10^5 のクエリの列を並べる。
ADD だけ、DELETE だけ、SAVE と LOAD ばかり、同じページへの上書き、深い版からの LOAD などを入れる。
seed が 1000 以上なら、ページごとに列を丸ごと写す愚直解で解ける小さいクエリ列を出す (pj testdata crosscheck 用)。
2000 以上なら、同じ愚直解でまだ解ける Q = 300 までのクエリ列を出す。
"""

import random
import sys

MAX_Q = 500000
MAX_V = 10**9

SAMPLES = [
    ["ADD 3", "SAVE 1", "ADD 4", "SAVE 2", "LOAD 1", "DELETE", "DELETE", "LOAD 2", "SAVE 1", "LOAD 3", "LOAD 1"],
    [
        "ADD 4", "ADD 3", "DELETE", "ADD 10", "LOAD 7", "SAVE 5", "SAVE 5", "ADD 4", "ADD 4", "ADD 5", "SAVE 5",
        "ADD 2", "DELETE", "ADD 1", "SAVE 5", "ADD 7", "ADD 8", "DELETE", "ADD 4", "DELETE", "LOAD 5",
    ],
]

FIXED = [
    ["ADD 1000000000"],
    ["DELETE"],
    ["SAVE 1000000000"],
    ["LOAD 1000000000"],
    ["ADD 1", "DELETE", "DELETE"],
    ["ADD 5", "LOAD 7", "ADD 6"],
    ["ADD 1", "SAVE 1", "ADD 2", "SAVE 1", "LOAD 1"],
    ["ADD 1", "SAVE 1", "ADD 2", "SAVE 2", "DELETE", "DELETE", "LOAD 2", "DELETE", "ADD 9"],
    ["ADD 7", "SAVE 1000000000", "DELETE", "ADD 8", "LOAD 1000000000", "LOAD 1"],
    ["LOAD 5", "SAVE 5", "LOAD 5", "ADD 3", "SAVE 5", "DELETE", "LOAD 5"],
]


def plan(seed: int, rng: random.Random) -> list[str]:
    q = MAX_Q
    ops: list[str] = []
    if seed == 0:
        for _ in range(q):
            ops.append(f"ADD {rng.randint(1, MAX_V)}")
    elif seed == 1:
        for i in range(q):
            ops.append(f"ADD {rng.randint(1, MAX_V)}" if i % 2 == 0 else "DELETE")
    elif seed == 2:
        for _ in range(q):
            r = rng.random()
            if r < 0.4:
                ops.append(f"ADD {rng.randint(1, MAX_V)}")
            elif r < 0.6:
                ops.append("DELETE")
            elif r < 0.8:
                ops.append(f"SAVE {rng.randint(1, 1000) if rng.random() < 0.5 else rng.randint(1, MAX_V)}")
            else:
                ops.append(f"LOAD {rng.randint(1, 1000) if rng.random() < 0.5 else rng.randint(1, MAX_V)}")
    elif seed == 3:
        half = q // 2
        for i in range(half // 2):
            ops.append(f"ADD {rng.randint(1, MAX_V)}")
            ops.append(f"SAVE {i + 1}")
        while len(ops) < q:
            if len(ops) % 2 == 0:
                ops.append(f"LOAD {rng.randint(1, half // 2)}")
            else:
                ops.append("DELETE")
    elif seed == 4:
        ops.append("ADD 123456789")
        ops.append("SAVE 1000000000")
        for i in range(1, q // 2):
            ops.append(f"SAVE {MAX_V - i}")
            ops.append(f"LOAD {rng.randint(1, q // 2) if i % 2 else MAX_V - rng.randint(0, i - 1)}")
    elif seed == 5:
        for i in range(q // 4):
            ops.append(f"ADD {rng.randint(1, MAX_V)}")
            ops.append(f"SAVE {i + 1}")
            ops.append(f"LOAD {rng.randint(1, i + 1)}")
            ops.append(f"DELETE")
    elif seed == 6:
        for _ in range(5):
            ops.append(f"ADD {rng.randint(1, MAX_V)}")
        while len(ops) < q:
            ops.append("DELETE")
    elif seed == 7:
        for i in range(q):
            r = rng.random()
            if r < 0.3:
                ops.append(f"ADD {rng.randint(1, MAX_V)}")
            elif r < 0.5:
                ops.append("DELETE")
            elif r < 0.75:
                ops.append("SAVE 42")
            else:
                ops.append("LOAD 42")
    elif seed == 8:
        for i in range(q // 2):
            ops.append(f"ADD {rng.randint(1, MAX_V)}")
        for i in range(q - q // 2):
            ops.append("DELETE")
    else:
        assert False, seed
    assert len(ops) == q
    return ops


def small_case(seed: int, rng: random.Random, limit_q: int) -> list[str]:
    q = rng.randint(1, limit_q)
    ops: list[str] = []
    for _ in range(q):
        r = rng.random()
        if r < 0.45:
            ops.append(f"ADD {rng.randint(1, 20)}")
        elif r < 0.65:
            ops.append("DELETE")
        elif r < 0.8:
            ops.append(f"SAVE {rng.randint(1, 5)}")
        else:
            ops.append(f"LOAD {rng.randint(1, 5)}")
    return ops


def validate(ops: list[str]) -> None:
    assert 1 <= len(ops) <= MAX_Q
    for line in ops:
        parts = line.split()
        if parts[0] == "DELETE":
            assert len(parts) == 1
        else:
            assert parts[0] in ("ADD", "SAVE", "LOAD") and len(parts) == 2
            v = int(parts[1])
            assert 1 <= v <= MAX_V


def main() -> None:
    seed = int(sys.argv[1])
    rng = random.Random(seed)
    if seed >= 2000:
        ops = small_case(seed, rng, 300)
    elif seed >= 1000:
        ops = small_case(seed, rng, 50)
    elif seed < len(SAMPLES):
        ops = SAMPLES[seed]
    else:
        idx = seed - len(SAMPLES)
        if idx < len(FIXED):
            ops = FIXED[idx]
        else:
            ops = plan(idx - len(FIXED), rng)
    validate(ops)
    sys.stdout.write(str(len(ops)) + "\n" + "\n".join(ops) + "\n")


if __name__ == "__main__":
    main()
