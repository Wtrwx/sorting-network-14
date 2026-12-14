#include "solve.hpp"
#include <bitset>
Net expand(const Net &P, const Net &Q, const Perm &pi) {
  Net n;
  for (int i = 0; i < 7; i++)
    n.emplace_back(i, 13 - pi[i]);
  for (auto [i, j] : tree)
    n.emplace_back(i, j);
  for (auto [i, j] : tree)
    n.emplace_back(13 - j, 13 - i);
  int l = 0, r = 0;
  for (int t = 0; t <= 4; t++) {
    while (l < P.size() && P[l].second >= 0) {
      auto [i, j] = P[l++];
      n.emplace_back(i + 1, j + 1);
    }
    while (r < Q.size() && Q[r].second >= 0) {
      auto [i, j] = Q[r++];
      n.emplace_back(12 - j, 12 - i);
    }
    if (t < 4) {
      assert(l < P.size() && r < Q.size());
      n.emplace_back(P[l++].first + 1, 12 - Q[r++].first);
    }
  }
  assert(l == P.size() && r == Q.size());
  return n;
}
using V14 = bitset<16384>;
array<V14, 14> in;
V14 direct(const Net &n) {
  auto a = in;
  for (auto [i, j] : n) {
    assert(0 <= i && i < j && j < 14);
    auto u = a[i];
    a[i] &= a[j];
    a[j] |= u;
  }
  V14 f;
  for (int i = 1; i < 14; i++)
    f |= a[i - 1] & ~a[i];
  return f;
}
// Replay the game obligations without the search, pruning, or column renaming.
bool accepts(Solver &s, Game g, Net q) {
  for (auto [i, j] : q) {
    Game h = {};
    for (int v = 0; v < 64; v++)
      if (g[v]) {
        if (g[v] == 1)
          return false;
        if (j >= 0) {
          int w = applygate(v, i, j);
          h[w] = s.meet(h[w], g[v]);
        } else {
          auto [x, y, z] = s.node[g[v]];
          if (v >> i & 1) {
            h[v] = s.meet(h[v], y);
            int w = v ^ (1 << i);
            h[w] = s.meet(h[w], z);
          } else
            h[v] = s.meet(h[v], x);
        }
      }
    g = h;
  }
  for (int v = 0; v < 64; v++)
    if (g[v] && (g[v] != 2 || v != goal(6, v)))
      return false;
  return true;
}
struct Dual {
  unsigned char trace[64][64], bad[64][64];
  void prepare(const Net &p, const Net &q) {
    for (int i = 0; i < 64; i++)
      for (int j = 0; j < 64; j++) {
        int x = i, y = j, m = 0, l = 0, r = 0;
        for (int t = 0; t <= 4; t++) {
          while (l < p.size() && p[l].second >= 0) {
            auto [a, b] = p[l++];
            x = applygate(x, a, b);
          }
          while (r < q.size() && q[r].second >= 0) {
            auto [a, b] = q[r++];
            y = applygate(y, a, b);
          }
          if (t < 4) {
            int a = p[l++].first, b = q[r++].first;
            if ((x >> a & 1) && (y >> b & 1)) {
              x ^= 1 << a;
              y ^= 1 << b;
              m |= 1 << t;
            }
          }
        }
        trace[i][j] = m;
        bad[i][j] =
            (pc(m) != min(pc(i), pc(j)) || x != goal(6, x) || y != goal(6, y));
      }
  }
};
#ifndef CHECK_NO_MAIN
int main(int argc, char **argv) {
  Pairings pairs;
  Solver s;
  for (int x = 0; x < 16384; x++)
    for (int i = 0; i < 14; i++)
      in[i][x] = x >> i & 1;
  string line;
  int i = 0;
  Net p;
  while (getline(cin, line))
    if (++i == atoi(argv[1])) {
      p = parse(line);
      break;
    }
  Net q = p;
  if (string(argv[2]) == "eager") {
    assert(s.finish(ordinary, 10));
    q = s.ans;
    for (int t = 0; t < 4; t++) {
      q.emplace_back(5, -1);
      for (int i = 4; i >= 0; i--)
        q.emplace_back(i, i + 1);
    }
  } else if (string(argv[2]) == "pad") {
    for (int j = 0; j < 3; j++)
      q.emplace_back(j, j + 1);
  } else
    q = readfile(argv[2]);
  Left L(s, p);
  Dual z;
  z.prepare(p, q);
  vector<int> sat;
  for (auto &M : pairs.reach) {
    Game g = {};
    bool ok = L.game(M, g) && accepts(s, g, q);
    if (ok) {
      s.strengthen(g);
      assert(s.fullports(g) && accepts(s, g, q));
    }
    sat.push_back(ok);
  }
  long long failures = 0;
  int hits = 0, best = 16385;
  for (int k = 0; k < pairs.full.size(); k++) {
    auto pi = pairs.full[k];
    auto n = expand(p, q, pi);
    V14 f = direct(n);
    Matrix W = {};
    // Independently decode the raw 14-bit inputs using the actual first gates.
    int m[128] = {}, r[128] = {};
    for (int j = 0; j < 128; j++)
      for (int v = 0; v < 7; v++)
        if (j >> (6 - pi[v]) & 1)
          m[j] |= 1 << v;
    for (int j = 0; j < 128; j++)
      for (int v = 0; v < 7; v++)
        if (j >> v & 1)
          r[j] |= 1 << pi[v];
    for (int x = 0; x < 16384; x++) {
      int a = x & 127, b = m[x >> 7];
      int i = a & b, j = r[(a | b) ^ 127];
      if (i == 127 || j == 127) {
        assert(!f[x]);
        continue;
      }
      W[row[j]] |= bit(row[i]);
      assert(f[x] == z.bad[row[i]][row[j]]);
    }
    assert(pairs.reach[pairs.index[k]] == W);
    assert(sat[pairs.index[k]] == f.none());
    if (f.none())
      hits++;
    failures += f.count();
    if (f.count() < best) {
      best = f.count();
      if (argc >= 4) {
        ofstream out(argv[3]);
        out << repr(n) << "\n";
      }
    }
  }
  cout << "line " << argv[1] << " right " << argv[2] << " size "
       << p.size() + q.size() + 15 << " pairings " << pairs.full.size()
       << " exact_rows " << pairs.full.size() * 16384 << " tables "
       << pairs.reach.size() << " valid_networks " << hits << " best_errors "
       << best << " error_sum " << failures << endl;
}
#endif
