#pragma once
#include "join.hpp"
#define main recmain
#define pc popcnt_other
#include "support/seven.cpp"
#undef pc
#undef main
#include "memo.hpp"
struct Solver : Lattice {
  Rec cost;
#include "bound.inc"
  Memo memo;
  struct CostItem {
    U key = 0;
    int value = 0;
  };
  vector<CostItem> direct = vector<CostItem>(1 << 17);
  int rankcost(U fixed) {
    auto &e = direct[(fixed * 0x94d049bb133111ebULL) >> 47];
    if (e.key != fixed) {
      e.key = fixed;
      e.value = cost.value(fixed, 6);
    }
    return e.value;
  }
  vector<array<unsigned, 2>> forced;
  ID force(ID h, int r) {
    if (forced.size() <= h)
      forced.resize(h + 32);
    if (!forced[h][r]) {
      auto [x, y, z] = node[h];
      forced[h][r] = r ? make(1, y, z) : make(x, 1, 1);
    }
    return forced[h][r];
  }
  U states[5] = {}, visits = 0, prune = 0;
  U limit = 0;
  bool cutoff = false;
  Net ans;
  int order[6];
  vector<signed char> needs;
  bool sorted_plain(ID id) {
    if (id <= 2)
      return id != 0;
    if (needs.size() <= id)
      needs.resize(id + 1, -1);
    if (needs[id] >= 0)
      return needs[id];
    auto [a, b, c] = node[id];
    return needs[id] = sorted_plain(a) && sorted_plain(b);
  }
  ID greed(int t, int wt, int maxwt) {
    if (wt < maxwt)
      return 0;
    if (!wt)
      return 2;
    if (wt > maxwt + t)
      return 1;
    if (!t)
      return 2;
    // Fix the order in which child requirements are interned across compilers.
    ID keep = greed(t - 1, wt, maxwt);
    ID remove = greed(t - 1, wt - 1, maxwt);
    return make(keep, 0, remove);
  }
  void strengthen(Game &g) {
    FORBITS(x, ordinary)
    g[x] = meet(g[x], greed(4, pc(x), max(0, 2 * pc(x) - 7)));
  }
  bool normalize(Game &g, U &rows, U &fixed, U &must, U &deny) {
    U req = 0, no = 1;
    rows = fixed = must = deny = 0;
    for (int i = 0; i < 64; i++)
      if (ID k = g[i]) {
        auto [a, b, c] = node[k];
        if (a == 1)
          req |= up[i];
        if (b == 1)
          no |= down[i];
        if (req & no)
          return false;
        rows |= bit(i);
      }
    must = req & rows;
    deny = no & rows;
    FORBITS(i, rows) {
      ID k = g[i];
      auto [a, b, c] = node[k];
      if ((must >> i & 1) && a != 1)
        g[i] = force(k, 1);
      if ((deny >> i & 1) && b != 1)
        g[i] = force(k, 0);
      if (sorted_plain(g[i]))
        fixed |= bit(i);
    }
    return true;
  }
  bool exchange(Game &n, const Game &g, U rows, int p, int q) {
    n = g;
    FORBITS(i, rows & m[p] & ~m[q]) {
      int j = i ^ (1 << p) ^ (1 << q);
      n[i] = 0;
      n[j] = meet(g[j], g[i]);
      if (n[j] == 1)
        return false;
    }
    return true;
  }
  bool portstep(Game &n, const Game &g, U rows, int p) {
    n = {};
    FORBITS(i, rows) {
      auto [a, b, c] = node[g[i]];
      if (i >> p & 1) {
        if (b == 1)
          return false;
        n[i] = b;
        int j = i ^ (1 << p);
        n[j] = meet(n[j], c);
        if (n[j] == 1)
          return false;
      } else {
        if (a == 1)
          return false;
        n[i] = a;
      }
    }
    return true;
  }
  bool revisit(const Game &g, U rows, int t, int L) {
    U sig[6] = {};
    int per[6] = {0, 1, 2, 3, 4, 5};
    FORBITS(i, rows) {
      U k = (g[i] * 0xc6a4a7935bd1e995ULL);
      k ^= k >> 29;
      FORBITS(j, i) sig[j] += k;
    }
    int ind = 0;
    for (int i = 1; i < 6; i++) {
      int j = i;
      for (; j > 0 && sig[per[j - 1]] > sig[i]; j--)
        per[j] = per[j - 1];
      per[j] = i;
      ind = ind * (i + 1) + i - j;
    }
    if (!ind)
      return memo.revisit(g, rows, t, L, limit);
    auto &m = permutations[ind];
    if (!m[63])
      for (int i = 0; i < 64; i++)
        for (int j = 0; j < 6; j++)
          m[i] |= ((i >> per[j]) & 1) << j;
    Game key;
    U r = 0;
    FORBITS(i, rows) {
      int w = m[i];
      key[w] = g[i];
      r |= bit(w);
    }
    return memo.revisit(key, r, t, L, limit);
  }
  array<array<unsigned char, 64>, 720> permutations = {};
  bool finish(U rows, int L) {
    int v = rankcost(rows);
    if (v > L)
      return false;
    ans.clear();
    while (v) {
      int best = -1;
      for (int i = 0; i < 6 && best < 0; i++)
        for (int j = i + 1; j < 6; j++) {
          U y = cost.child(rows, i, j);
          if (y != rows && cost.value(y, 6) < v) {
            rows = y;
            ans.emplace_back(i, j);
            best = i;
            break;
          }
        }
      assert(best >= 0);
      v--;
    }
    iota(order, order + 6, 0);
    sort(order, order + 6,
         [&](int a, int b) { return pc(rows & m[a]) < pc(rows & m[b]); });
    return true;
  }
  bool solve(Game g, int t, int L) {
    if (cutoff)
      return false;
    ++visits;
    U rows = 0, fixed = 0, must = 0, deny = 0;
    if (t == 0) {
      for (int i = 0; i < 64; i++)
        if (g[i]) {
          if (g[i] == 1)
            return false;
          assert(g[i] == 2);
          rows |= bit(i);
        }
      return finish(rows, L);
    }
    if (!normalize(g, rows, fixed, must, deny))
      return false;
    if (!affordable(g, rows, fixed, L, t))
      return false;
    if (revisit(g, rows, t, L))
      return false;
    if (limit && states[0] >= limit) {
      cutoff = true;
      return false;
    }
    states[t]++;
    states[0]++;
    for (int i = 0; i < 6; i++)
      if (!(must & ~m[i]) && !(deny & m[i])) {
        Game n;
        if (portstep(n, g, rows, i) && solve(n, t - 1, L)) {
          ans.emplace_back(i, -1);
          return true;
        }
      }
    if (!L)
      return false;
    for (int i = 0; i < 6; i++)
      for (int j = i + 1; j < 6; j++) {
        if (!(rows & m[i] & ~m[j]) || !(rows & m[j] & ~m[i]))
          continue;
        Game n;
        if (!exchange(n, g, rows, i, j))
          continue;
        if (solve(n, t, L - 1)) {
          ans.emplace_back(i, j);
          return true;
        }
      }
    return false;
  }
  void show() {
    cerr << "nodes ";
    for (auto x : states)
      cerr << x << " ";
    cerr << "visits " << visits << " types " << node.size() << " cost "
         << cost.cache[6].size() << endl;
  }
  Net witness() {
    Net r = ans;
    // ans is accumulated backwards except for the sorted suffix.
    auto it = find_if(r.begin(), r.end(), [](auto q) { return q.second < 0; });
    reverse(r.begin(), it);
    reverse(r.begin(), r.end());
    return r;
  }
};
