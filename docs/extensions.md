# A lower bound for extending a fixed sorting network

Let C be a sorting network on m wires. Add a new wire which always takes the smaller output at a contact with an edge of C. The original edge receives the larger output. This describes the inverse of removing one minimum path. Gates on independent wires may be interleaved in any order. Complementing values and reversing the wires gives the maximum version.

The object to preserve here is the wiring of C. Two networks of equal size with exactly the same sorted output set can have different extension costs. The extension problem has precedents, including the SAT experiments in [Baig, §§3.2 and 5.2](https://doi.org/10.5281/zenodo.24868884). Our bound uses simultaneous constraints on the first effective contact across a subcube of inputs.

## Why the first effective contact matters

Use a mark for a zero. Let X be the set of marked inputs of C and let e(X) be one if the corresponding edge is marked in the unmodified run. Every e is monotone under inclusion of X. The permitted edges are the original input edges and both outputs of each gate.

If the added input is zero, C is unaffected. If it is one, its first encounter with a zero changes that edge from zero to one. All later contacts leave C alone. To test this edit, resume the core after that edge. The test succeeds when the output equals the originally sorted row with its last zero changed to one. This test also covers an edit on a final output edge.

For each subset A let D(A) contain every edge active on A for which the edit succeeds whenever it fires on any X contained in A. Define

$$
H_C(\varnothing)=0,\qquad
H_C(A)=1+\min_{e\in D(A)}
  \max_{B\subseteq A,\ e(B)=0}H_C(B).
$$

The outer minimum exists for nonempty A because editing a marked input edge simply changes the input of a correct sorter. The inner maximum includes the empty set. All its arguments are strict subsets of A.

**Bound.** An extension correct for all X contained in A has at least $H_C(A)$ contacts whose original edges are active on A.

**Proof.** For nonempty A the added one must encounter a zero. Select the first contact active on A. By monotonicity, none of the preceding contacts can affect any input in this subcube. On each input that activates this edge the edit must therefore succeed, so the edge belongs to D(A). For any B allowed by the inner maximum, every contact through this first one is inactive on the entire subcube of B. The remaining contacts must solve that smaller problem. Induction gives at least $H_C(B)$ further contacts active on B and hence on A. Taking the maximum and then the minimum proves the bound.

**Projection.** Fix all inputs outside A to one, delete constant leads, and reconnect the surviving leads. Keep every comparator with two surviving inputs, even one that is redundant for ordinary sorting. Setting the new input to one only changes an old zero to one, so a constant one stays constant and a surviving edge still passes through a comparison with that constant on the low side. The same extension therefore works on this projection, with contacts on constant edges omitted and repeated contacts on a surviving edge permitted. A projection obstruction rules out the original extension.

## Computing the bound

The bound is monotone under inclusion. Given an optimal edge for A and a subset B, either it is inactive on B, in which case B was available to the maximizing player, or it stays safe and active on B with a narrower set of replies. Also, choosing input i first yields $H_C(A)\le 1+H_C(A\setminus\{i\})$. Consequently, for $h=\max_{i\in A}H_C(A\setminus\{i\})$, the new value is h or h + 1. For h positive we attain h exactly when some safe active edge hits every proper subset of value h. A singleton has value one.

The [C++ implementation](../extensions/minors.cpp) propagates the marks forwards and the possible final location of a one-bit edit backwards. It then computes the recurrence using bitsets of eligible edges. The [Python implementation](../extensions/check_small.py) edits each edge explicitly, executes the remaining circuit and evaluates the full minimum and maximum.

## A small separation

Both cores below sort all eight binary inputs on three wires. The Python implementation evaluates their bounds directly. The listed four-wire extensions supply the matching upper bounds, with the new input on wire 0 and the old labels shifted up by one.

| Three-wire core | Bound | Four-wire witness |
|---|---:|---|
| (0,1) (0,2) (1,2) | 3 | (0,1) (0,2) (0,3) (1,2) (1,3) (2,3) |
| (0,1) (1,2) (0,1) | 2 | (0,3) (1,2) (0,1) (2,3) (1,2) |

## Finite experiments

The two checked datasets contain randomized rewrites of 13-wire seeds from [Dobbelaere's table](https://bertdobbelaere.github.io/sorting_networks.html). Entries can be isomorphic. Every entry is checked on all 8,192 input rows. Each polarity is tested separately.

| Core size | Samples | Added gates allowed | Minimum-path exclusions | Maximum-path exclusions |
|---|---:|---:|---:|---:|
| 45 | 62,887 | 5 | 62,887 | 62,887 |
| 46 | 42,357 | 4 | 42,357 | 42,357 |

For each 45-gate sample and polarity, the census chooses one seven-wire witness. Grouping these 125,774 witnesses by their comparator dependency graphs gives [226 representatives](../extensions/cores7.txt). The first number on each line is its multiplicity. Of these, 42 have 16 gates and 184 have 17 gates. Direct simulation gives $H_C=6$ for all 226. This excludes any core containing one of those projections in the corresponding direction. The sample does not exhaust the 13-wire sorters.

Run the small check with Python 3.10 or newer. For the full sample calculation also use Make, gzip and a C++20 compiler with unsigned 128-bit integers. Keep assertions enabled.

```sh
python3 extensions/check_small.py
make samples
```

The second command checks the samples, searches both polarities for obstructions, regenerates the representative table, compares it to the supplied file, and runs the direct checker. The two four-wire witnesses are each checked on all 16 rows.
