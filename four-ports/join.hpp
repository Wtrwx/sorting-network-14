#pragma once
#include "game.hpp"
// Relax disjunction of games by permitting future choices to differ for
// each state and each history. Failure of this relaxation excludes the union.
struct Lattice : Algebra {
  unordered_map<U, ID> joined;
  ID join(ID a, ID b) {
    if (!a || !b)
      return 0;
    if (a == 1 || a == b)
      return b;
    if (b == 1)
      return a;
    if (a > b)
      swap(a, b);
    U key = U(a) << 32 | b;
    auto it = joined.find(key);
    if (it != joined.end())
      return it->second;
    auto A = node[a], B = node[b];
    ID i = join(A[0], B[0]), j = join(A[1], B[1]), k = join(A[2], B[2]);
    ID ans = make(i, j, k);
    joined.emplace(key, ans);
    return ans;
  }
  Game relax(const Game &a, const Game &b) {
    Game g = {};
    for (int i = 0; i < 64; i++)
      g[i] = join(a[i], b[i]);
    return g;
  }
  U down[64] = {}, up[64] = {}, m[6] = {};
  Lattice() {
    for (int i = 0; i < 64; i++) {
      for (int j = 0; j < 64; j++)
        if ((i & j) == i)
          up[i] |= bit(j), down[j] |= bit(i);
      for (int j = 0; j < 6; j++)
        if (i >> j & 1)
          m[j] |= bit(i);
    }
  }
  bool monotone(const Game &g) {
    U must = 0, off = 0;
    for (int x = 0; x < 64; x++)
      if (g[x]) {
        auto t = node[g[x]];
        if (t[0] == 1)
          must |= up[x];
        if (t[1] == 1)
          off |= bit(x);
      }
    return !(must & (off | 1));
  }
  void print(const Game &g) {
    for (int i = 0; i < 64; i++)
      if (g[i]) {
        auto [a, b, c] = node[g[i]];
        cerr << i << "=" << g[i] << "(" << a << "," << b << "," << c << ") ";
      }
    cerr << endl;
  }
};
