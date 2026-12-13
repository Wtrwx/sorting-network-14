# Sorting networks on 14 inputs

**The four-layer prefix p009 has minimum total size 51 at unrestricted suffix depth.** The 26 comparators in the prefix produce 187 distinct binary rows. A replayable certificate proves that sorting those rows requires at least 25 more comparators. A known 51-comparator network attains the bound.

This is a result about a specified family. Whether an arbitrary 14-input sorting network can use 50 comparators remains open in this work. The proof uses no assumed optimum for 13 inputs.

**中文摘要**　固定 p009 的四层共 26 个比较器后，任意深度的后缀至少还要 25 门。公开的 51 门网络达到该下界。这个结论只适用于指定前缀，不依赖 13 路最优值。

## Verify the result offline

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
