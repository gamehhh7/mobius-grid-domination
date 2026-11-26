# Two-domination on Möbius grid strips

[Read the four-page manuscript (PDF)](research-note.pdf) · [Editable manuscript (HTML)](research-note.html)

On the reflected 4 × 4 grid, the weak, ordinary, rainbow, and singleton rainbow 2-domination numbers all equal **7**. The manuscript gives a counting proof of optimality, an infinite family of counterexamples to the proposed strict lower bound, and exact formulas for ordinary 2-domination for widths 4 through 10 at every circumference of at least 3.

## The 16-vertex example

In the diagram, each empty cell must have both a red and a blue neighbor. Read the four rows from top to bottom. At the seam, the right end of row 1 meets the left end of row 4, row 2 meets row 3, and conversely.

```text
R . B .
B . . R
. R . .
B . B .
```

The seven occupied cells satisfy the singleton rainbow rule. For the lower bound, let $x$ be the total weak weight on the two outer rows and $y$ the total on the two inner rows. Counting neighbor contributions yields $4x+y\ge16$ and $x+5y\ge16$. A total weight of at most 6 would require $10/3\le x\le7/2$, an interval containing no integer. This proves the same optimum for all four rules.

## Reproduce the strip formulas

With Python 3.10 or later and a C++17 compiler available as `g++`, run from the repository root:

```sh
python check.py
```

The driver checks the tiles on actual finite graphs, enumerates the small cases, and compiles [the matrix verifier](verify.cpp). It compares every entry of the matrix powers used to certify eventual repetition and checks the initial values in [the formula table](check.py). A successful run ends with `All ten matrix identities and all reflected initial values passed.` The executable is built under `work/`.

## Sources and manuscript status

Žerovnik raised the reflected-strip question in §5. Garzón and coauthors developed the min-plus computation for cylinders and established the ordinary-rule matrix periods used here. This note evaluates the reflected endpoint and treats the additional labeling rules at width four. [Žerovnik (2025)](https://doi.org/10.1007/s40314-025-03201-2) · [Garzón et al. (2022)](https://doi.org/10.1007/s11227-022-04574-5)

This working manuscript and its verification code were prepared with OpenAI Codex. The verification driver passed before the initial GitHub publication. The manuscript has not undergone peer review.

## 中文摘要

在两端翻转粘合的四行四列方格上，四种 2-支配数都恰好等于 7。七个有色格子给出上界，对内外两组行分别计数可得下界。交替翻转并拼接这个图案，可以构造无穷多个反例。文中还给出宽度 4 至 10、任意长度至少为 3 的普通 2-支配数公式，以及宽度 4 的其他三种支配数公式。
