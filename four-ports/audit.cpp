#ifdef NDEBUG
#error Keep assertions enabled when verifying this proof.
#endif
// Stand-alone verifier for roots.txt. This translation unit uses only
// the standard library. No path automaton, generator or solver to link.
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <map>
#include <unordered_map>
#include <vector>
using namespace std;
using Word = uint64_t;
using Id = uint16_t;
using RowMap = array<Id, 64>;
using Triple = array<Id, 3>;
Word B(int x) { return Word(1) << x; }
int take(Word &w) {
  int j = countr_zero(w);
  w &= w - 1;
  return j;
}
struct KeyHash {
  size_t operator()(const RowMap &g) const {
    Word v = 31;
    for (int i = 0; i < 64; i += 4) {
      Word q = Word(g[i]) + (Word(g[i + 1]) << 16) + (Word(g[i + 2]) << 32) +
               (Word(g[i + 3]) << 48);
      v = rotl(v + q, 19) * 0xd1342543de82ef95ULL;
    }
    return v ^ (v >> 33);
  }
};
struct Info {
  Triple child;
  bool plain;
  unsigned oblig;
  array<signed char, 112> lower;
};
struct Audit {
  Word high[6] = {}, larger[64] = {}, smaller[64] = {};
  unordered_map<Word, int> price;
  unordered_map<RowMap, uint8_t, KeyHash> fail[5];
  map<Triple, Id> index;
  unordered_map<unsigned, Id> both;
  vector<Info> nodes;
  Word work = 0;
  Audit() {
    for (int v = 0; v < 64; v++) {
      for (int i = 0; i < 6; i++)
        if (v & (1 << i))
          high[i] |= B(v);
      for (int w = 0; w < 64; w++)
        if ((w & v) == v)
          larger[v] |= B(w), smaller[w] |= B(v);
    }
    for (int i = 0; i < 3; i++) {
      Info a{};
      a.child = {Id(i), Id(i), Id(i == 2 ? 0 : i)};
      a.plain = i != 0;
      a.oblig = i == 1 ? 15 : 0;
      index[a.child] = i;
      nodes.push_back(a);
    }
  }
  Id put(Triple p) {
    if (p[1] == 1 || p[2] == 1)
      p[1] = p[2] = 1;
    if (p[0] == 1 && p[1] == 1)
      return 1;
    if (auto it = index.find(p); it != index.end())
      return it->second;
    assert(nodes.size() < 65535);
    Id r = nodes.size();
    Info a{};
    a.child = p;
    a.plain = nodes[p[0]].plain && nodes[p[1]].plain;
    a.oblig = (p[0] == 1) | ((nodes[p[0]].oblig & nodes[p[1]].oblig & 7) << 1);
    a.lower.fill(99);
    index[p] = r;
    nodes.push_back(a);
    return r;
  }
  Id combine(Id a, Id b) {
    if (a > b)
      swap(a, b);
    if (!a || a == b)
      return b;
    if (a == 1)
      return 1;
    unsigned u = (unsigned(a) << 16) + b;
    if (auto it = both.find(u); it != both.end())
      return it->second;
    auto x = nodes[a].child, y = nodes[b].child;
    for (int i = 0; i < 3; i++)
      x[i] = combine(x[i], y[i]);
    return both[u] = put(x);
  }
  // Exact ordinary sorting cost up to permutation. Every productive
  // comparator either merges rows or strictly increases their total bit
  // positions.
  int cost(Word rows) {
    if (auto it = price.find(rows); it != price.end())
      return it->second;
    int best = 100;
    for (int a = 1; a < 6; a++)
      for (int b = 0; b < a; b++) {
        Word w = rows & high[b] & ~high[a];
        if (w && (rows & high[a] & ~high[b])) {
          Word r = (rows ^ w) | (w << ((1 << a) - (1 << b)));
          best = min(best, 1 + cost(r));
        }
      }
    return price[rows] = best == 100 ? 0 : best;
  }
  // Count guaranteed deletions on common ports, less one for an empty
  // terminal row. This bound ignores when refills can actually take place.
  int bill(Id a, int C, int weight) {
    if (a == 0)
      return -10;
    if (a == 1)
      return 10;
    if (a == 2)
      return weight ? 0 : -1;
    auto &z = nodes[a].lower[16 * weight + C];
    if (z != 99)
      return z;
    auto [x, y, r] = nodes[a].child;
    int k = bill(x, C / 2, weight);
    if (weight > 0)
      k = min(
          k, max(bill(y, C / 2, weight), bill(r, C / 2, weight - 1) + (C & 1)));
    return z = k;
  }
  bool reject(RowMap const &g, Word active, Word ordinary, int remain) {
    int v = cost(ordinary);
    if (v > remain)
      return true;
#ifdef ORDINARY_ONLY
    return false;
#else
    int C = 15, union_of_units = 0;
    Word supported = 0;
    for (int i = 0; i < 6; i++) {
      int u = 1 << i;
      if (ordinary & B(u)) {
        C &= nodes[g[u]].oblig;
        supported |= high[i];
        union_of_units |= u;
      }
    }
    if (!union_of_units)
      return false;
    Word S = supported & ordinary;
    int champion =
        has_single_bit(unsigned(union_of_units)) ? union_of_units : 0;
    auto test = [&](int m, int same, int slack) {
      if (popcount(unsigned(m)) + bool(same) <= slack)
        return false;
      Word a = active;
      while (a) {
        int x = take(a);
        int extra = same && !(x & same);
        if (bill(g[x], m, popcount(unsigned(x))) + extra > slack)
          return true;
      }
      return false;
    };
    Word other = ordinary & ~S & ~Word(1);
    if (!other)
      return test(C, champion, remain - v);
    int E = C;
    while (other)
      E &= nodes[g[take(other)]].oblig;
    if (test(E, 0, remain - v))
      return true;
    return (C != E || champion) && test(C, champion, remain - cost(S));
#endif
  }
  bool remembered(RowMap const &g, Word active, int t, int L) {
    array<pair<Word, int>, 6> pairs{};
    for (int i = 0; i < 6; i++) {
      Word w = high[i] & active, h = 0;
      while (w) {
        Word x = g[take(w)];
        h += x * x + 131 * x;
      }
      pairs[i] = {h, 1 << i};
    }
    sort(pairs.begin(), pairs.end());
    RowMap key{};
    while (active) {
      int x = take(active), v = 0;
      for (int i = 0; i < 6; i++)
        if (x & pairs[i].second)
          v += 1 << i;
      key[v] = g[x];
    }
    auto [it, inserted] = fail[t].try_emplace(key, L);
    if (!inserted && it->second >= L)
      return true;
    it->second = L;
    return false;
  }
  bool impossible(RowMap g, int t, int budget) {
    Word active = 0, ordinary = 0, must = 0, off = 1;
    for (int x = 0; x < 64; x++)
      if (g[x]) {
        if (g[x] == 1)
          return true;
        active |= B(x);
        if (!t) {
          assert(g[x] == 2);
          continue;
        }
        auto c = nodes[g[x]].child;
        if (c[0] == 1)
          must |= larger[x];
        if (c[1] == 1)
          off |= smaller[x];
      }
    if (!t)
      return cost(active) > budget;
    if (must & off)
      return true;
    // Restrict the current offer on comparable rows.
    for (Word w = active; w;) {
      int x = take(w);
      auto c = nodes[g[x]].child;
      if ((must & B(x)) && c[0] != 1)
        g[x] = put({1, c[1], c[2]});
      if ((off & B(x)) && c[1] != 1)
        g[x] = put({c[0], 1, 1});
      if (nodes[g[x]].plain)
        ordinary |= B(x);
    }
    if (reject(g, active, ordinary, budget) || remembered(g, active, t, budget))
      return true;
    ++work;
    if (budget)
      for (int j = 5; j > 0; j--)
        for (int i = j - 1; i >= 0; i--) {
          Word flipped = active & high[i] & ~high[j];
          if (!flipped || !(active & high[j] & ~high[i]))
            continue;
          RowMap h = g;
          bool stop = false;
          while (flipped) {
            int x = take(flipped), y = x + (1 << j) - (1 << i);
            h[y] = combine(g[x], g[y]);
            h[x] = 0;
            if (h[y] == 1) {
              stop = true;
              break;
            }
          }
          if (!stop && !impossible(h, t, budget - 1))
            return false;
        }
    for (int k = 5; k >= 0; k--) {
      if ((must & active & ~high[k]) || (off & high[k] & active))
        continue;
      RowMap h = {};
      // Work separately on the two endpoints of every k-edge.
      Word w = ~high[k];
      while (w) {
        int x = take(w), y = x + (1 << k);
        auto a = nodes[g[x]].child, b = nodes[g[y]].child;
        h[x] = combine(a[0], b[2]);
        h[y] = b[1];
      }
      if (!impossible(h, t - 1, budget))
        return false;
    }
    return true;
  }
};
int main(int argc, char **argv) {
  int s = argc > 1 ? atoi(argv[1]) : 0, d = argc > 2 ? atoi(argv[2]) : 1;
  assert(0 <= s && s < d);
  int n, k;
  cin >> n >> k;
  assert(n == 3049 && k == 275);
  vector<Triple> tree(n);
  for (auto &t : tree)
    cin >> t[0] >> t[1] >> t[2];
  for (int i = 0; i < k; i++) {
    int estimate, num;
    cin >> estimate;
    RowMap g;
    for (auto &x : g) {
      cin >> x;
      assert(x < n);
    }
    cin >> num;
    assert(cin && num == 0);
    if (i % d != s)
      continue;
    Audit a;
    for (int j = 0; j < n; j++) {
      if (j < 3) {
        assert(a.nodes[j].child == tree[j]);
        continue;
      }
      for (int v : tree[j])
        assert(v < j);
      auto code = a.put(tree[j]);
      assert(code == j);
    }
    if (!a.impossible(g, 4, 15)) {
      cerr << "counterexample " << i << endl;
      return 1;
    }
    cout << i << " UNSAT " << a.work << endl;
  }
}
