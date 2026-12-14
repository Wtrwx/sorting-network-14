# Four crossings with 18 internal comparisons on one side

[详细中文证明](../four-ports/README.md) · [Repository overview](../README.md)

**Computer-assisted theorem.** Consider a 14-input sorting network satisfying all four conditions.

1. Seven disjoint comparisons pair previously untouched inputs.
2. Every path that can carry the global minimum or maximum visits at most four comparators. For each extreme, any comparison touching a live candidate for that extreme merges two such candidates. We call a visit involving just one candidate a *unary visit*.
3. After the initial pairs, exactly four comparisons join opposite groups in the reference run defined below.
4. One group has exactly 18 internal comparisons after the pairs.

Then the other group requires at least 22 internal comparisons. The total size is at least $7+18+22+4=51$.

If the other group had fewer than 21 comparisons, we could pad its sorted output to 21 using comparisons between nonextreme wires in that group. Reversing the order and complementing the bits exchanges the two sides. It therefore suffices to exclude the split $18+21$. The proof uses no assumption about the optimum on 13 inputs. It leaves the $19+20$ split, unary visits and the unrestricted 14-input problem open here.

## Reproduce the calculation

Run from the repository root with Python 3.10 or later and a C++20 compiler. The theorem check uses the standard libraries only. It builds three stand-alone executables in a temporary directory, with assertions enabled. Each search worker has a separate cache. Start with one worker if memory is limited.

| Command | What it checks |
|---|---|
| `make four-ports` | Full theorem check with one right-side worker |
| `make four-ports JOBS=5` | The same check with five workers on disjoint subsets of the 275 roots |
| `make four-ports-examples` | Tight examples for the overlap inequality and exhaustive binary tests of the logged candidates |
| `make four-ports-rebuild` | Optional reconstruction of the published roots from the original grouping hints |

Running `python3 four-ports/verify.py -j 5` directly also works. The [driver](../four-ports/verify.py) checks both SHA-256 digests below. For citations, include the commit identifier.

| Input | SHA-256 |
|---|---|
| [roots.txt](../four-ports/roots.txt), 92,668 bytes | `ed2ad57bcdbb7c6758126bdbbc9455dd91eedbca71e7dd494786fb4c2ebcdb47` |
| Left records in enumeration order, including repeats | `2d09089099ca2173609b88aad28b70cc7f4cba60568778afa3eaa5ec4df05d54` |

The roots describe subproblems. Checking them requires a new search. The [recorded counts](../four-ports/logs/audit.log) serve as a regression check after the search. The original solver and the separate checking implementation were written in the same research project. No external verification or proof-assistant formalization is claimed.

## From 14 wires to two six-wire programs

Move the seven disjoint first comparisons to the start. In a reference run each pair has one zero and one one. The wires carrying reference zeros form the left group and those carrying ones form the right group. Across a mixed comparison the low output continues the left group and the high output continues the right group.

In an actual run mark ones on the left and zeros on the right. Reverse the right-hand order so both sides sort marks toward higher labels. A crossing removes one mark from each side precisely when both endpoints have a mark. Call each endpoint a *port*. With initial mark sets $A,B$ and a bijection $\pi$ from left labels to right labels, the pair is reachable exactly when $\pi(A)\cap B=\varnothing$. An input pair supplies a left mark, a right mark or neither. Sorting requires both sides to finish sorted and at least one side to finish empty.

Contract the first comparisons. Each extreme now has a full binary tree with seven leaves and height at most three. By Kraft equality, six leaves have depth three and one has depth two. This determines the tree up to labeling. No unary visit can interrupt a candidate before its next merge. The merges can therefore commute forward on both sides. Use the following tree on labels 0 through 6 on each side and keep the relative labeling as $\pi$.

```text
(0,1) (2,3) (4,5) (0,2) (4,6) (0,4)
```

The extreme output cannot be used again. It is unmarked except on the all-marked input, whose opposite side is necessarily empty and which already stays sorted. Dropping these two trivial cases leaves 38 reachable six-bit rows on each side. Internal comparisons can be oriented by relabeling the suffix. On ordinary runs with the opposite side empty, the sorted chain is reachable and stays fixed under these orientations. This fixes the left output order. Allowing a common output permutation on the right is a safe relaxation.

The remaining budgets are 12 left comparisons, 15 right comparisons and four ordered crossings, since

$$
50=7+(6+12)+(6+15)+4.
$$

## Enumerating the left side

[independent_left.cpp](../four-ports/independent_left.cpp) enumerates interleavings of the 12 comparisons and four ports. It retains a lexicographically first ordering of commuting operations, giving ports priority and preserving their mutual order. The following necessary tests prune partial programs.

* With no removals, all 38 rows must be sorted.
* Place one opposite mark at the partner of label zero. Its offers up to its first removal follow a fixed schedule. Enumerate the possible schedules. Every nonempty left input avoiding zero must lose one mark and finish sorted.
* For $a$ initial marks, an opposite set of size $7-a$ is possible. The correct left output then has $b=\max(0,2a-7)$ marks. Clearing every available port gives a row bounded coordinatewise by the real run, by monotonicity. Its final weight is at most $b$, with equality forcing the same sorted row. With $z$ ports left, a row of weight $b+z$ must hit the next port and a heavier row is impossible.

At each leaf fix the opposite mark set. Allow its offers to depend on the previous joint removals, with the same choice for all left rows having the same history. Every real opponent satisfies this condition, even though different opposite sets can choose independent strategies in this test. Of 4,615,136 leaves, 173,225 records survive. Multiple schedules can yield the same program.

## Keeping one matching for the whole network

For each of the $7!=5{,}040$ bijections, enumerate all $3^7$ first-pair outcomes and apply both fixed trees. For each right row $y$, store the set $M(y)$ of jointly reachable left rows. Two bijections giving identical tables allow exactly the same future behaviors. There are 120 distinct tables. This reduction requires no symmetry assumption about the suffixes.

Fix a left program, one such table and a right row. At a port let $H$ be the subset of current left histories offering a mark. Record a triple of successor requirements.

| Right endpoint | Left histories | Successor on the right |
|---|---|---|
| Empty | All | Unchanged row, requirement $a$ |
| Marked | Outside $H$ | Unchanged row, requirement $b$ |
| Marked | In $H$ | Cleared row, requirement $c$ |

A marked right endpoint must satisfy both $b$ and $c$. After the last port, the left row must be sorted and at least one side empty. Each remaining right row must be sorted. Only three terminal requirements are needed, namely no obligation, impossible, and ordinary sorting.

When two histories yield the same right row, the same fixed suffix must work for both. Intersect their requirements component by component. The recursion is exact by induction on the number of remaining ports. Each search state thus stores at most 64 requirements together with the two budgets.

A problem is covered by an impossible weaker problem if its requirements imply the weaker ones at every row. [interfaces.cpp](../four-ports/interfaces.cpp) checks these implications recursively, table by table. It uses monotonicity of offers and the forced-clearance test above. For the remaining cases it splits on the four ordinary singleton trajectories, including the all-zero offer schedule. Once two singleton marks offer at the same port, they follow the same wire thereafter on ordinary runs. This forces their remaining offer schedules to agree.

The [coverage check](../four-ports/logs/matrices.log) finds 22,938 distinct left histories and 549,671 distinct right requirement maps after filtering. Of these maps, 2,882 need the singleton split. Every remaining case implies one of the 275 published problems. Hence excluding all 275 suffices. The verifier uses neither the [discovery hints](../four-ports/hints/) nor a choice of matching that varies by input.

## Overlap lower bound

This inequality applies at any width. Let $F$ be a family of rows that must be sorted without removals, and let $D(F)$ be the minimum number of internal comparisons for this task, allowing a common permutation of the output wires. Identify rows with sets of marked positions. Choose a reference row $a\in F$ of size $k$ comparable by inclusion with every member of $F$.

Run a second row $x$ through the same program, allowing removals at ports. Let $w$ be its final weight. Count in $d$ each actual removal at a position occupied at that instant by the unperturbed reference. If both final rows must be sorted in the same order, the number $L$ of internal comparisons satisfies

$$
L \ge D(F)+d+\min(k,w)-|a\cap x|.
$$

**Proof.** Follow the size of the intersection of the two runs. A comparison increases it by one exactly when the two rows show opposite unequal pairs at its endpoints. Otherwise the comparison preserves it. Each removal counted in $d$ subtracts one. The final intersection is $\min(k,w)$, so exactly $d+\min(k,w)-|a\cap x|$ comparisons increased the intersection.

At each such comparison the reference has one marked and one empty endpoint. Inclusion is preserved on ordinary runs. Every ordinary row below the reference has the same empty endpoint, and every row above it has the same marked endpoint. The comparison therefore acts on all ordinary rows as one fixed permutation. Delete it and relabel the remaining wires. Doing this for every counted comparison leaves a program that must still sort $F$, proving the bound.

The same counting argument can begin at a later cut once comparability holds. In the checker, consider ordinary singleton rows required to offer a mark at common future ports. At their first common port these singletons coalesce. Every ordinary row containing one of them contains that shared mark thereafter. If a disturbed row loses $d$ marks at common ports, it needs at least $d$ extra comparisons when it finishes nonempty, or $d-1$ when empty. Charge these comparisons against the ordinary cost of the family containing the singletons. The checker can use the entire family when all nonempty ordinary rows must offer at the chosen ports.

[rank.py](../four-ports/rank.py) checks 20 instances attaining equality on three to six wires. On roots 251 through 274 alone, the [ordinary bound](../four-ports/logs/ordinary.log) expands 22,753,516 states and the [overlap bound](../four-ports/logs/audit.log) expands 3,146,628, a reduction of 86.2% in this subset.

## Checking a right-side problem

[audit.cpp](../four-ports/audit.cpp) starts with four ports and at most 15 internal comparisons. It considers every useful pair of wires and each of six locations for the next port. A comparison acting as one fixed permutation on all active rows can be deleted by permuting the suffix, including future ports. Offers obey inclusion, so a forced offer on a subset and a forced refusal on its superset are incompatible. The search memoizes full row maps up to wire relabeling. A failure at a given budget rules out smaller budgets for the same map and remaining port count.

With no ports left the cost $D(F)$ is zero if the columns form a chain under inclusion. Otherwise minimize one plus the successor cost over all incomparable column pairs. Each comparison merges rows or strictly increases the sum of row encodings at fixed cardinality. This recursion terminates and is exact.

The [primary solver](../four-ports/logs/roots.log) expanded 312,666,721 states. The [separate replay](../four-ports/logs/verify.log) expanded 348,546,485 and rejected all 275 roots. This finishes the restricted lower bound.

An earlier seven-worker run of the primary solver expanded 312,666,724 states. Reusing requirement IDs across roots made cache placement depend on the partition. Reinitializing the IDs for each root reduced the counts for roots 9 and 10 by two and one respectively. All verdicts, the published root file and the independent audit counts are unchanged.

## Discovery and candidate tests

[joint.cpp](../four-ports/joint.cpp) searches for a right-hand program and a matching together. It first relaxes requirements across a set of tables. A failed search excludes the whole set. When a trial program passes the relaxation, simulate its behavior on each reachable pair. Split the tables into groups sharing a failing pair and repeat the synthesis within each group. For example, on left record 9,395 the first failure pair $(53,48)$ occurs in 114 tables. The other six share $(48,15)$. The [trace](../four-ports/logs/joint.log) records the later splits and exclusions.

The [candidate replay](../four-ports/candidates.py) assembles 17 trial programs with all 5,040 matchings and tests all 16,384 binary inputs for each network. The [85,680 trials](../four-ports/logs/candidates.log) include repetitions. None sort. The [example with 141 errors](../four-ports/logs/failed50.txt) is a failed trial. The proof relies on exhaustive coverage and the 275 exclusions, independently of these examples.

### Optional replay of the original search

The following commands regenerate the left records, run the joint search on the eight recorded examples and check the original solver on all 275 roots. They are separate from `make four-ports`. The two arguments before the record numbers on the `joint` line are the right-side budget after the tree and a search limit, where zero means unlimited.

```sh
mkdir -p build/r4
for p in generate joint prove
do
    c++ -std=c++20 -O3 "four-ports/$p.cpp" -o "build/r4/$p"
done
build/r4/generate > build/r4/records
build/r4/joint 15 0 9395 12207 15414 18593 49428 82098 104189 107156 \
    < build/r4/records > build/r4/joint.log
cmp four-ports/logs/joint.log build/r4/joint.log
build/r4/prove < four-ports/roots.txt > build/r4/roots.log
cmp four-ports/logs/roots.log build/r4/roots.log
```

For parallel runs, `build/r4/prove i n` selects root indices congruent to `i` modulo `n`, with $0\le i<n$. Sort the combined output numerically by its first column before comparison. Each problem starts with fresh requirement IDs to keep cache behavior independent of the partition. The columns are the root index, verdict, expanded states, visits and expanded states with one through four ports left.
