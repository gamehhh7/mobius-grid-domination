"""Reproduce the finite proofs and check small graphs directly. Python >=3.10, C++17.
Run: python check.py   (a C++ compiler named g++ must be on PATH).
"""
from itertools import combinations
from pathlib import Path
import os
import subprocess

ROOT = Path(__file__).resolve().parent
# width, rule, matrix period and gain, first matrix identity, exceptional
# residues above the ceiling, finite corrections to the entire formula
CASES = [
    (4, "binary",     8, 14, 9, {0, 1}, {}),
    (5, "binary",     7, 15, 31, {0}, {}),
    (6, "binary",    11, 28, 19, {0, 9}, {}),
    (7, "binary",    18, 53, 23, {0, 1, 2, 5}, {5: -1}),
    (8, "binary",     3, 10, 25, set(), {3: 1}),
    (9, "binary",     3, 11, 22, {0}, {4: 1}),
    (10, "binary",    3, 12, 21, {0, 1, 2}, {}),
    (4, "weak",      12, 20, 19, {0, 1, 7, 10}, {}),
    (4, "rainbow",   12, 20, 19, {0, 1, 3, 7, 9, 10}, {}),
    (4, "singleton",  8, 14, 20, {0, 1}, {}),
]

def formula(n, p, gain, marked, adjustment):
    return (gain*n+p-1)//p + int(n%p in marked) + adjustment.get(n, 0)

def graph(width, length, twist=True):
    """An adjacency list made by inserting actual edges of the finite graph."""
    adj = [set() for _ in range(width*length)]
    def edge(u, v):
        adj[u].add(v)
        adj[v].add(u)
    for r in range(width):
        for c in range(length):
            v = r*length+c
            if r: edge(v, v-length)
            if c: edge(v, v-1)
        target = width-1-r if twist else r
        edge(r*length+length-1, target*length)
    return adj

def check_coloring(rows, twist):
    labels = "".join(rows)
    assert len({len(row) for row in rows}) == 1
    for v, neighbors in enumerate(graph(len(rows),len(rows[0]),twist)):
        if labels[v] == ".":
            assert {"R","B"} <= {labels[u] for u in neighbors}, (rows,v)
    return sum(x != "." for x in labels)

def direct_binary(width, length):
    adj = graph(width,length)
    universe = (1 << len(adj))-1
    masks = [sum(1<<u for u in a) for a in adj]
    for k in range(len(adj)+1):
        for subset in combinations(range(len(adj)),k):
            chosen = sum(1<<v for v in subset)
            holes = universe ^ chosen
            while holes:
                bit = holes & -holes
                if (masks[bit.bit_length()-1] & chosen).bit_count() < 2: break
                holes ^= bit
            else:
                return k

def small_graph_checks():
    tile = ["R.B.", "B..R", ".R..", "B.B."]
    for copies in range(1,9):
        rows = ["".join(tile[r if j%2 == 0 else 3-r] for j in range(copies))
                for r in range(4)]
        assert check_coloring(rows, bool(copies%2)) == 7*copies
    # Independently enumerate uncolored two-dominating sets on the actual graphs.
    for m,n,expected in [(4,3,6),(4,4,7),(4,5,9),(5,3,7),(6,3,8)]:
        assert direct_binary(m,n) == expected, (m,n)
    # Enumerate all weak labelings of weight <= 6 for M(4,4).
    # Unit support S and doubled subset D correspond to one labeling.
    adj = graph(4,4)
    for s in range(7):
        for support in combinations(range(16),s):
            support_set = set(support)
            holes = [a for v,a in enumerate(adj) if v not in support_set]
            for d in range(min(s,6-s)+1):
                for doubled in combinations(support,d):
                    extra = set(doubled)
                    assert any(len(a & support_set)+len(a & extra)<2 for a in holes)
    print("Direct graph, covering, and exhaustive small-instance checks passed.", flush=True)

def main():
    small_graph_checks()
    work = ROOT / "work"
    work.mkdir(exist_ok=True)
    binary = work / ("certificate.exe" if os.name == "nt" else "certificate")
    subprocess.run(["g++","-O3","-std=c++17",str(ROOT/"verify.cpp"),"-o",str(binary)],check=True)
    for m,rule,p,gain,k,marked,adj in CASES:
        result = subprocess.run([str(binary),str(m),str(p),str(gain),str(k+p),rule],
                                capture_output=True,text=True,check=True)
        header,*rows,last = result.stdout.splitlines()
        assert last == f"identity k={k} p={p} gain={gain}"
        assert len(rows) == k+p-2
        for expected_n, row in enumerate(rows,3):
            n,twisted,_cylinder = map(int,row.split())
            assert n == expected_n and twisted == formula(n,p,gain,marked,adj), (m,rule,row)
        print(f"{rule:9s} {header}, {last}", flush=True)
    print("All ten matrix identities and all reflected initial values passed.")

if __name__ == "__main__":
    main()

