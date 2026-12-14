# Sorting networks on 14 inputs

**The four-layer prefix p009 has minimum total size 51 at unrestricted suffix depth.** The 26 comparators in the prefix produce 187 distinct binary rows. A replayable certificate proves that sorting those rows requires at least 25 more comparators. A known 51-comparator network attains the bound.

**Four crossings, 18 + 21 excluded.** Suppose seven disjoint comparisons pair previously untouched inputs. Every minimum and maximum path has length at most four, neither extreme tree has a unary visit, and exactly four comparisons cross between groups after the pairs. Then 18 internal comparators on one side force at least 22 on the other, for a total of at least 51. See the [proof and replay instructions](docs/four-ports.md) or the [detailed Chinese account](four-ports/README.md).

**Six fresh pairs, 19 + 19 excluded.** If exactly six pairs compare untouched inputs, both extreme path lengths are bounded by four and both eight-wire projections use 19 gates, at least 51 gates are needed in total. The [computation](six-pairs/README.md) uses single-mark responses and a common set of contacts for both projections. The two terminal checks agree on all 30 surviving skeletons.

These results concern specified families. Whether an arbitrary 14-input sorting network can use 50 comparators remains open in this work. None of these proofs assumes an optimum for 13 inputs.

**中文摘要**　固定 p009 的四层共 26 个比较器后，任意深度的后缀至少还要 25 门。公开的 51 门网络达到该下界。这个结论只适用于指定前缀，不依赖 13 路最优值。

**[四次跨组比较的受限下界](four-ports/README.md)**　若 14 路网络有七个原始首比对，所有极值路径长度均不超过 4，两棵极值树均无单支接触，首比后恰有四次跨组比较，且一侧有 18 个组内门，则另一侧至少需要 22 门，总计至少 51 门。独立核验覆盖全部 5,040 种标签配对。全局最优性和 19＋20 分支仍待解决。

**[六个首比对的受限下界](six-pairs/README.md)**　若恰有六个首比对，极值路径均长至多 4，且两个八路投影各有 19 门，则总计至少需要 51 门。矩形覆盖和首次有效接触的次序约束可用于其他规模。

## Additional results

| Result | Scope | Reproduce |
|---|---|---|
| [Six fresh pairs](six-pairs/README.md) | Rebuild all minimum eight-wire arms and their interleavings. Check all remaining skeletons with and without the first-contact order filter. | `make six-pairs six-pairs-check` |
| [Disjoint certificates](packing/README.md) | Integer potentials and an equality-case obstruction. The seven-wire calculation verifies 7,262 transitions and 176 multisets of types. | `make packing` |
| [First effective contact](docs/extensions.md) | A lower bound for extending a fixed sorting core. A three-wire example separates extension costs 3 and 2. Direct checks cover 226 seven-wire projections. | `make small` |
| [Extension experiments](docs/extensions.md#finite-experiments) | Both directions excluded for 62,887 samples of size 45 and 42,357 of size 46 on 13 wires. These are finite samples. | `make samples` |
| [Three cross-group comparisons](docs/three-ports.md) | At least 51 gates with seven untouched input pairs, both extreme path lengths bounded by four, and exactly three cross-group gates after the pairs. A first-time constraint excludes all pairings of the enumerated sides. | `make ports` |
| [Four cross-group comparisons](docs/four-ports.md) | Recompute the 18 + 21 exclusion under the hypotheses above. The checker enumerates the left side, verifies coverage for every pairing and solves 275 right-side problems. | `make four-ports` |
| [Overlap lower bound](docs/four-ports.md#overlap-lower-bound) and [candidate replay](four-ports/candidates.py) | 20 tight examples on up to six wires and 85,680 candidate checks on 14 wires, including repetitions. | `make four-ports-examples` |

The additional experiments use Python 3.10+, Make, gzip and C++20 with unsigned 128-bit integers. Leave assertions enabled. Each structural argument can be checked independently of the p009 certificate. For parallel checking of the four-crossing case use `make four-ports JOBS=5` if memory permits. To regenerate its input file from the original search groups use `make four-ports-rebuild`.

**其他结果**　[首次有效接触递推](docs/extensions.md)用小规模投影排除固定核心的极值路径扩展。13 路实验只覆盖给出的样本。[三次跨组比较的排除](docs/three-ports.md)适用于七个原始首比对、两种极值路径长度均不超过 4、首比后恰有三次跨组比较的网络。单侧程序要求对面的单标记首次可用时刻全部相同，自身却至少有两种时刻，导致任何配对都不成立。

## Verify p009 offline

From the repository root with Python 3.10 or later, run both commands. Only the standard library is needed.

```sh
python3 verify.py 14 seeds/14_51_10.txt
python3 check_proof.py proofs/prefix26.gz seeds/14_51_10.txt 14 26 25
```

| Check | Expected result |
|---|---|
| Upper bound | 51 comparators, depth 10, 16,384 inputs, 0 errors |
| Lower bound | 255,885 certified states, 26 + at least 25 = at least 51 |

The [proof notes](docs/p009.md) give the exact prefix, the certificate rules, the forbidden sibling test, and commands for regenerating the proof. The [Python checker](check_proof.py) is separate from the [C++ generator](boundary.cpp). This is a computer-assisted proof with an executable checker. A proof-assistant formalization is outside its scope.

## Match the published identifier

The [14-input prefix project](https://github.com/arcuiedshiki/sorting-network-14-prefix-optimality) lists p009 among the unresolved cases in its 335-prefix archive. Download that [pinned ZIP](https://github.com/arcuiedshiki/sorting-network-14-prefix-optimality/raw/dc4c0f103122abd49eee1406492880bf8e983763/prefix-optimality-335.zip) to this directory for the optional comparison.

```sh
python3 scripts/check_p009.py prefix-optimality-335.zip
```

This checks the archive digest, the unresolved entry, all 26 ordered comparator pairs, the 187-row support, and both bounds. It reads two JSON files from the archive and runs no third-party code.

## Attribution and citation

The 51-comparator witness is from [Bert Dobbelaere's sorting network table](https://bertdobbelaere.github.io/sorting_networks.html#N14L51D10). The proof extends the extreme-path and Huffman approach described in [Jannis Harder, §§3.1–3.2](https://arxiv.org/abs/2012.04400v3). The additional restriction records pairs of leaves that cannot meet at their first comparison.

This repository documents AI-assisted mathematical research by [Wtrwx](https://github.com/Wtrwx) with OpenAI Codex. For a reproducible citation, use a permalink to the exact commit and the certificate digest given in the proof notes.
