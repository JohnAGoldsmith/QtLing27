#!/usr/bin/env python3
"""Similarity of strings and of signatures with the same number of affixes.

usage: similarity.py signatures.tsv [number of affixes = 4] [how many = 10]

Strings: add # to both ends of S. E(S) is the multiset of all substrings of the result,
except # by itself. For S and T, shared = |E(S) & E(T)| and larger = max(|E(S)|, |E(T)|).
Signatures: the affixes are aligned one to one. The similarity is the sum of "shared" over
the aligned pairs, divided by the sum of "larger"; the alignment is the one for which this
fraction is greatest. Every alignment is tried, so the maximum is exact.
"""
import sys
from collections import Counter
from fractions import Fraction
from itertools import combinations, permutations


def explosion(s):
    s = "#" + ("" if s == "NULL" else s) + "#"
    e = Counter(s[i:j] for i in range(len(s)) for j in range(i + 1, len(s) + 1))
    del e["#"]
    return e


def compare_strings(s, t):
    """(shared, larger)"""
    a, b = explosion(s), explosion(t)
    return (a & b).total(), max(a.total(), b.total())


def signature_similarity(x, y):
    """The similarity, and every alignment that reaches it."""
    a, b = x.split("="), y.split("=")
    assert len(a) == len(b)
    table = [[compare_strings(s, t) for t in b] for s in a]
    values = {}
    for p in permutations(range(len(b))):
        values[p] = Fraction(sum(table[i][j][0] for i, j in enumerate(p)), sum(table[i][j][1] for i, j in enumerate(p)))
    best = max(values.values())
    return best, [[(a[i], b[j], table[i][j]) for i, j in enumerate(p)] for p, value in values.items() if value == best]


def main():
    size = int(sys.argv[2]) if len(sys.argv) > 2 else 4
    top = int(sys.argv[3]) if len(sys.argv) > 3 else 10
    with open(sys.argv[1]) as f:
        rows = [line.rstrip("\n").split("\t") for line in f][1:]
    rows = [r for r in rows if len(r[0].split("=")) == size]
    rows.sort(key=lambda r: (-int(r[3]), r[0]))
    print(f"{len(rows)} signatures with {size} affixes; the {top} most robust:\n")
    rows = rows[:top]
    for i, (name, _, stems, robustness) in enumerate(rows, 1):
        print(f"{i:3} {name:28} {stems:>6} stems {robustness:>8}")
    names = [r[0] for r in rows]
    result = {(i, j): signature_similarity(names[i], names[j]) for i, j in combinations(range(len(names)), 2)}
    print("\n    " + "".join(f"{j + 1:6}" for j in range(len(names))))
    for i in range(len(names)):
        print(f"{i + 1:3} " + "".join("  1.00" if i == j else f"{float(result[min(i, j), max(i, j)][0]):6.2f}"
                                      for j in range(len(names))))
    print("\nAlignments, most similar pair first:")
    for (i, j), (value, alignments) in sorted(result.items(), key=lambda r: -r[1][0]):
        ties = f"   ({len(alignments)} alignments tie; one shown)" if len(alignments) > 1 else ""
        print(f"\n{float(value):.3f}  {i + 1} {names[i]}  ~  {j + 1} {names[j]}{ties}")
        print("       " + ", ".join(f"{s}-{t} {shared}/{larger}" for s, t, (shared, larger) in alignments[0]))


if __name__ == "__main__":
    main()
