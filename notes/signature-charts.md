# Charts of signatures: where we are

Last updated: 1 January 2027

## The aim

To have Linguistica write the charts of signatures that John used to draw by hand (in `Dropbox/slides/lxa slides/lattices`). Apart from the choice of signatures and their left-to-right order, everything in those charts is already in the signatures that Linguistica computes.

## What John has decided

- **Input.** What the input is, is John's decision.
- **Starting signature (the seed).** At first, the most robust signature. Since then John has also asked for charts from NULL=ly=ness and NULL=ed=ing=s.
- **Contents.** The seed and all the signatures that contain it, built upward from the seed.
- **Cutoff.** There must be one, by robustness or stem count. We started with a stem count of 5.
- **Left-to-right order.** The one that minimizes line-crossing. This means the arrangement with fewer crossings than any other *that we have already looked at*. It does not mean the fewest of all possible arrangements.
- **Corpus.** Tom Sawyer is too small to judge by; Encarta is a more reasonable size. The charts so far use `Dropbox/data/english/words_alpha-370K.txt`.
- **Running the program.** Use the release version.

## What the program does now

In QtLing27, after an analysis, **File > Signature Chart...** shows how many signatures survive at several cutoffs, asks for the cutoff, and writes a LaTeX file (`pspicture`) for use with `\input`.

- Rows are by number of affixes, with the seed at the bottom. Sizes that do not occur get no row.
- A line joins two signatures if one contains the other and no signature in the chart comes between them.
- The search starts with each row in order of robustness. It moves boxes toward the ones they are joined to, exchanges neighbours, then disturbs the best arrangement so far and tries again. It stops after 20,000 rounds or 5 seconds, and reports how many arrangements it tried.
- A chart too wide for LaTeX is refused, with a message.

The code is in `signature_chart.h`, `signature_chart.cpp` (the chart) and `write_chart.cpp` (the menu command). **It is not yet committed to git.**

The menu command always starts from the most robust signature. The other two charts were made outside the program, from the saved list of signatures.

## Results for the 370K word list

These are from the suffix analysis made by Ctrl+S (Crab 1) alone. It has 6,840 signatures.

| Seed | Stems of seed | Signatures containing it | Cutoff | In the chart | Lines | Crossings at first | Best found |
|---|---|---|---|---|---|---|---|
| NULL=s | 17,982 | 749 | 5 | 232 | 332 | 4,701 | 395 |
| | | | 25 | 53 | 65 | 152 | 4 |
| | | | 50 | 32 | 38 | 51 | 0 |
| NULL=ly=ness | 3,920 | 77 | 5 | 19 | 20 | 15 | 0 |
| | | | 10 | 10 | 10 | 2 | 0 |
| | | | 25 | 5 | 5 | 0 | 0 |
| NULL=ed=ing=s | 831 | 131 | 5 | 35 | 49 | 76 | 8 |
| | | | 10 | 17 | 19 | 12 | 0 |
| | | | 25 | 5 | 4 | 0 | 0 |

The signatures, counts, lines and crossings of these charts were confirmed by a separate program (`check_chart.py`). The NULL=s chart at cutoff 5 is far too wide for a slide.

## Observations (Claude's readings, for John to judge)

- **Suffixes that come as a unit.** *er/est*, *r/st* and *ler/lest* go straight down to NULL=ly=ness, skipping a row: no signature with only one of the pair reaches 5 stems. *led/ling* does the same above NULL=ed=ing=s. John's hand-drawn *-y* adjective chart shows the same thing, with 0 stems for the signatures that lack just *ier* or just *iest*.
- **Spelling divides one pattern into several.** NULL=ed=ing=s (831) and NULL=d=s (1,674) start separate branches; the second is presumably the verbs in silent *e*.
- ***ers* implies *er*.** Above NULL=ed=ing=s, every signature in the chart with *ers* also has *er*.
- **The charts are partially ordered sets of attested signatures**, not strictly lattices.

## Open questions

1. Should the menu let the user choose the seed, and how would it be specified?
2. Should *er* and *ers* be treated as one element, `er(s)`, as in the hand-drawn charts? If so, does it count as one affix or two in choosing the row?
3. Should unattested signatures be shown, like the red boxes with 0 stems?
4. Should some boxes be emphasized, like the blue ones, and by what rule?
5. Should boxes show the whole signature, as now, or only the affixes they add, as in the `1a` versions?
6. Are straight lines right, or should they have right angles as in the hand-drawn charts? Straight ones were Claude's choice, so that the crossings counted are the ones seen.
7. Encarta itself has not been run. A file is at `Dropbox/data/english/dx1/english-encarta-75k.dx1`.

## Files in `notes/signature-charts/`

- `chart-370K-min5.pdf`, `-min25`, `-min50`: seed NULL=s
- `chart-370K-NULL-ly-ness-min5.pdf`, `-min10`, `-min25`
- `chart-370K-NULL-ed-ing-s-min5.pdf`, `-min10`, `-min25`
- `signatures-words_alpha-370K.tsv`, `signatures-TomSawyer.tsv`: every signature, with its stem count and robustness
- `check_chart.py`: the separate check
