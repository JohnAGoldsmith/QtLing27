#!/usr/bin/env python3
"""Draws the distribution of letters in a corpus, and beneath it the distribution of
stem-final letters in one or more signatures, as an SVG file.

    letters.py words.txt output.svg NULL=ed=ing=s [another signature ...]

Each word counts once, in lower case. The stems and signatures are found as in Crab 1 of QtLing27."""

import os, sys
from collections import Counter, defaultdict
from html import escape

MIN_STEM, MAX_AFFIX, MIN_STEMS = 2, 10, 2       # the defaults of QtLing27
THRESHOLD = 0.015                               # letters rarer than this in the corpus go into "other"
PASTELS = ["#F9C9C5", "#C5DDF3", "#CDE8C4", "#FBE6A8"]
WIDTH, LEFT, RIGHT, TOP, BOX, GAP = 1650, 175, 20, 40, 46, 6

def read_words(path):
    with open(path, encoding="utf-8") as f:
        return sorted({line.strip().lower() for line in f if line.strip()})

def find_signatures(words):
    protostems = set()
    for a, b in zip(words, words[1:]):
        p = os.path.commonprefix([a, b])
        if len(p) >= MIN_STEM: protostems.add(p)
    affixes = defaultdict(set)
    for w in words:
        for i in range(max(MIN_STEM, len(w) - MAX_AFFIX), len(w) + 1):
            if w[:i] in protostems: affixes[w[:i]].add(w[i:] or "NULL")
    signatures = defaultdict(list)
    for stem, a in affixes.items(): signatures["=".join(sorted(a))].append(stem)
    return {s: stems for s, stems in signatures.items() if len(stems) >= MIN_STEMS}

def binned(counts, letters):
    total = sum(counts.values())
    shares = {c: counts[c] / total for c in letters}
    shares["other"] = sum(n for c, n in counts.items() if c not in letters) / total
    return shares

def draw(title, rows, letters, rare):
    """rows: (label, shares, counts). A letter's column is as wide as its widest box in any row,
    so that it begins at the same place in every row."""
    columns = letters + ["other"]
    widest = {c: max(shares[c] for _, shares, _ in rows) for c in columns}
    scale = (WIDTH - LEFT - RIGHT) / sum(widest.values())
    notes = [[c for c in rare if not counts[c]] for _, _, counts in rows]
    height = TOP + len(rows) * (BOX + GAP) + 64
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {WIDTH} {height}" width="{WIDTH}" height="{height}" '
           'font-family="Helvetica, Arial, sans-serif">',
           '<rect width="100%" height="100%" fill="white"/>',
           f'<text x="12" y="24" font-size="16" font-weight="bold">{escape(title)}</text>']
    y = TOP
    for r, (label, shares, counts) in enumerate(rows):
        x = LEFT
        for line, text in enumerate(label):
            out.append(f'<text x="12" y="{y + 20 + 17 * line}" font-size="13">{escape(text)}</text>')
        for i, c in enumerate(columns):
            w = shares[c] * scale
            if w > 0:
                out.append(f'<g><title>{escape(c)}: {100 * shares[c]:.2f}%</title>'
                           f'<rect x="{x:.2f}" y="{y}" width="{w:.2f}" height="{BOX}" fill="{PASTELS[i % len(PASTELS)]}" '
                           'stroke="#777" stroke-width="0.6"/>')
                size = 14 if c == "other" else 22 if w >= 18 else 14 if w >= 9 else 11
                if w >= (6 if c != "other" else 36):
                    out.append(f'<text x="{x + w / 2:.2f}" y="{y + BOX / 2 + size * .35:.1f}" font-size="{size}" text-anchor="middle">{escape(c)}</text>')
                else:       # too narrow: the letter goes just to the right of the box
                    out.append(f'<text x="{x + w + 3:.2f}" y="{y + BOX / 2 + 5}" font-size="13">{escape(c)}</text>')
                out.append('</g>')
            x += widest[c] * scale
        y += BOX + GAP
    y += 12
    for (label, _, _), absent in zip(rows[1:], notes[1:]):
        if absent:
            out.append(f'<text x="{WIDTH - RIGHT}" y="{y}" font-size="13" text-anchor="end">{escape(label[0])}: in “other”, never final: {" ".join(absent)}</text>')
        y += 18
    out.append(f'<text x="{LEFT}" y="{y + 4}" font-size="12" fill="#555">other = {" ".join(rare)} (each under {100 * THRESHOLD:g}% of the corpus)</text>')
    return "\n".join(out + ["</svg>"]) + "\n"

if __name__ == "__main__":
    words_file, output, wanted = sys.argv[1], sys.argv[2], sys.argv[3:]
    words = read_words(words_file)
    signatures = find_signatures(words)
    corpus = Counter(c for w in words for c in w)
    total = sum(corpus.values())
    order = [c for c, _ in corpus.most_common()]
    letters = [c for c in order if corpus[c] / total >= THRESHOLD]
    rare = [c for c in order if c not in letters]
    rows = [(("All letters", f"{len(words):,} words"), binned(corpus, letters), corpus)]
    for s in wanted:
        s = "=".join(sorted(s.split("=")))
        final = Counter(stem[-1] for stem in signatures[s])
        rows.append(((s, f"{len(signatures[s]):,} stems: final letter"), binned(final, letters), final))
        print(s, len(signatures[s]), final.most_common())
    with open(output, "w", encoding="utf-8") as f:
        f.write(draw("Corpus letters and stem-final letters", rows, letters, rare))
