# When three cross-group comparisons cannot suffice

**Claim.** Consider a 14-input sorter with seven disjoint comparisons of previously untouched inputs. Suppose every path carrying the minimum or maximum visits at most four gates. If exactly three comparisons after the seven pairs join opposite groups as defined below, then the network has at least 51 comparators.

The 51 here is a lower bound for this family. The argument does not need a 13-input lower bound. It uses a finite enumeration of one side at a time. The final obstruction has a separate Python check. Completeness of the enumeration relies on the reduction below and its C++ implementation.

## Two groups

Commute the seven pair comparisons to the start. In a reference run give each pair one zero and one one. Call the wires carrying reference zero L and the wires carrying reference one R. After a mixed comparison the low output continues L and the high output continues R. A cross-group gate is defined by these reference values, regardless of its physical wire indices.

In an actual binary run, mark the ones in L and the zeros in R. Reverse the order in R so that each side sorts marks toward its larger labels. Each input pair is 11, 00 or mixed, contributing respectively a mark in L, a mark in R or neither. Thus the initial sets of marks are arbitrary disjoint subsets of the seven pair labels. A cross-group gate removes one mark from each side exactly when both endpoints have marks. Call its position on a single side a port. In a sorted output at least one side has no marks, so the number of joint removals is the smaller initial mark count.

With the other side empty each side must sort all of its own binary inputs. The decomposition by reference values is related to [Kahale et al., §2.1](https://doi.org/10.1145/225058.225178). The proof below uses when those two sorts can interact.

## Saturation and the single-side constraints

Three disjoint marks on each side require all three ports to remove marks. Every triple on one side has a disjoint triple on the other side. Thus a single side starting with any triple must have a mark at every port when each earlier port was cleared. Adding initial marks or skipping earlier clearings can only increase its bits by monotonicity. Every input with at least three marks therefore supplies all three ports under any clearing history. This argument also works for k ports on 2k + 1 pairs.

Every realizable side has to pass the following simultaneous tests.

1. With no clearings, sort every input.
2. With up to four initial marks, try to clear every port and finish sorted. The other side can hold three disjoint marks, so it supplies all ports.
3. Put one mark at the partner of label 0 on the other side. Record the nonempty set M of its available ports in a run without clearing. For every nonempty input avoiding 0, the first offered port in M with a mark must clear one mark and leave a sorted result after the remaining internal comparisons.
4. Put two marks at the partners of labels 0 and 1. For any input of size at least three avoiding both labels, our side supplies every port. The other side therefore clears at two fixed times E. Our side must clear exactly then and finish sorted. Adding the second mark cannot postpone the first available time. More precisely, the first time in M must be in E. Before that time, if the extra mark was already cleared, the larger run coincides with the singleton run by monotonicity and equality of mark counts. Otherwise it dominates the singleton run.

The low bit of a mask denotes the earliest port. The fourteen possible (M,E) pairs are listed in the [Makefile](../Makefile), using one digit for each mask.

## Why the enumeration has two branches

Contract each initial pair in the minimum tree on L or maximum tree on R. A cross-group gate touching a live extreme lead counts as a unary visit. Each tree now has seven leaves, and at most three visits along any path. Contracting unary visits gives a full binary tree with six leaves at depth three and one at depth two, by the Kraft equality. Only the short leaf can have an extra visit. The underlying tree is unique up to relabeling. Related shape constraints appear in [Tomar, §§14–15](https://doi.org/10.5281/zenodo.24845910).

* **No unary visit.** Move the six merges forward by commuting independent gates. Label them (0,1), (2,3), (4,5), (0,2), (4,6), (0,4). Unless all seven inputs are marked, output 0 is now empty and cannot be used again under the height bound. The all-marked input permits only an empty opposite side and is already sorted. The residual task has six wires.
* **One unary visit.** A port on the short leaf before its merge would be empty on a triple avoiding that leaf, contradicting saturation. For an internal visit, move the first four merges above forward. The only available nonextreme wires before the visit are 1, 2, 3 and 5. The short leaf 6 meets one of them. The triple {4,5,6} supplies just one mark on these four wires, so at most one port can precede that visit. Enumerate the possible preceding internal gates and port, then the visit, and move the last two merges forward. The remaining task again has six wires.

Wire permutations allow orienting a comparator in the standard direction and relabeling subsequent uses. The two branches start at [pure.cpp](../ports/pure.cpp) and [extra.cpp](../ports/extra.cpp).

## How enumeration is checked

The [state representation](../ports/state.hpp) uses a set of six-bit rows for each outstanding obligation. One internal gate acts identically on all sets. At a port, update each set according to its clearing rule, transferring rows with fulfilled obligations to ordinary sorting. Prune if ordinary rows alone require more gates than remain. Their cost follows from an exact recursion over incomparable columns. Each such comparison either merges rows or strictly increases the sum of squared column populations, so this recursion terminates.

The [feasibility test](../ports/feasibility.hpp) memoizes full states after a common column permutation. It considers every next port and useful internal gate. On the union of all current tasks, a comparison acting as the identity or a fixed exchange can be dropped and the suffix relabeled. Rejecting every budget of 19 or less also rules out such dispensable gates in a 20-gate program. The [generator](../ports/generator.hpp) suppresses repeated orderings of independent comparisons. It moves a port as early as possible without changing port order and orders commuting internal comparisons lexicographically. For the unary case the short leaf can meet its chosen partner immediately after that partner is produced.

The lower-budget checks require at least 20 internal gates on each side. At a total budget of 50 only 7 + 20 + 20 + 3 remains. The generator yields 129,254 records without a unary visit and 297,975 with one. Different masks may give repeated programs.

## First available time gives a contradiction

On a side P let $t_P(j)$ be the earliest port supplied by the singleton j without clearing. If a singleton never supplies a port, pairing it with an opposite disjoint triple already fails.

For each time t, collect the inputs A with three to six marks that finish unsorted after clearing just port t. Define $I_P(t)$ as the intersection of those failing input sets. The intersection of an empty family is all seven labels.

Suppose a bijection $\pi$ pairs P with Q. For each label i, put one mark at $\pi(i)$ in Q. On P every set A of three to six marks avoiding i is permitted. P offers all ports by saturation, so the sole joint removal is at $t_Q(\pi(i))$. Every failing A for this time must therefore contain i. In particular

$$
i \in I_P\big(t_Q(\pi(i))\big).
$$

The [independent simulation](../ports/check_first_port.py) checks all 128 rows per side and evaluates these intersections. It reads the generated programs and shares no C++ code with the enumeration.

| Outcome | Records |
|---|---:|
| The three intersections fail to cover the labels | 315,345 |
| Only time 1 has nonempty intersection, equal to all labels | 104,704 |
| Only time 2 has nonempty intersection, equal to all labels | 7,180 |

Every one of the 111,884 remaining records requires the opposite side to have a **single common first time** across all seven singletons. Every such record itself exhibits **at least two different first times**. Thus no two records can pair. This proves the claim within the enumerated family.

## A second check by weighted schedules

Write $o_P(i)$ for all times offered by a singleton without clearing. Let $R_P(i)$ be the family of schedules on which P can clear once at the first joint offer and sort every nonempty input avoiding i. Empty families rule out a program immediately. A valid pair must have $o_Q(\pi(i))\in R_P(i)$ and the reverse inclusion for the paired labels. For any cost function c on schedules, set

$$
D_c(P) = \sum_i \left(\min_{M\in R_P(i)}c(M)-c(o_P(i))\right).
$$

Summing in both directions cancels the permutation and gives $D_c(P)+D_c(Q)\le 0$. The [weighted check](../ports/prices.cpp) sums port weights 120, 101 and 100 over a schedule. It rejects 319,196 records by empty families. The remaining 108,033 all have positive gap, with minimum 1. Its survivor count differs because it tests all nonempty inputs avoiding a label, including small sets for which the time of first availability alone is insufficient.

## Reproduce

Use Python 3.10 or later, Make and a C++20 compiler with unsigned 128-bit integers. Keep assertions enabled.

```sh
make ports
```

This generates 28 files under `build/ports/` and runs both checks. To repeat just the first-time test on these files, run `python3 ports/check_first_port.py`. The format (i,−1) denotes a port on wire i. Files named `pure_*` omit the six fixed merges and use six residual wire indices. The checker restores the merges before simulation.
