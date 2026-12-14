#include "../../net.hpp"
#include <bitset>
#include <map>
#include <unordered_set>
using namespace std;
using V = unsigned __int128;
using Pair = array<Net, 2>;
// Both chambers sort tokens to the right. Opposite tokens annihilate on
// contact.
struct Split {
  Pair P;
  vector<pair<int, int>> links;
  int m, n;
  bool load(const Net &v, int k) {
    n = 2 * k;
    m = k;
    int first = 0, j = 0, p[20], last[20];
    U done = 0;
    P = {};
    links.clear();
    for (int i = 0; i < v.size(); i++) {
      auto [a, b] = v[i];
      int z = (1 << a) | (1 << b);
      if (!(first & z)) {
        p[a] = j;
        p[b] = j + k;
        j++;
        done |= 1ULL << i;
      }
      first |= z;
    }
    if (j != m)
      return false;
    for (int i = 0; i < n; i++)
      last[i] = i % m;
    for (int i = 0; i < v.size(); i++)
      if (!(done >> i & 1)) {
        auto [a, b] = v[i];
        if (p[a] > p[b])
          swap(p[a], p[b]);
        int r = p[a], s = p[b];
        if (r < m && s >= m)
          links.push_back({last[r], last[s]});
        else {
          int h = r >= m;
          auto &t = P[h];
          int x = m + 2 * t.size();
          t.emplace_back(r % m, s % m);
          last[r] = x + h;
          last[s] = x + 1 - h;
        }
      }
    for (auto &[a, b] : P[1]) {
      int x = m - 1 - a, y = m - 1 - b;
      a = y;
      b = x;
    }
    for (auto &[a, b] : links)
      if (b < m)
        b = m - 1 - b;
    return true;
  }
};
struct Chamber {
  int m, t, L, u[50], v[50], last[8], wire[64], support[64];
  U anc[64];
  V rows[64], hit[64];
  Net net;
  void init(Net w, int k = 7) {
    m = k;
    net = w;
    L = w.size();
    t = m + 2 * L;
    assert(t <= 63);
    for (int i = 0; i < m; i++) {
      last[i] = wire[i] = i;
      rows[i] = anc[i] = 0;
      for (int j = 0; j < (1 << m); j++)
        if (j >> i & 1)
          rows[i] |= V(1) << j;
    }
    for (int i = 0, p = m; i < L; i++, p += 2) {
      auto [a, b] = w[i];
      int x = u[i] = last[a], y = v[i] = last[b];
      rows[p] = rows[x] & rows[y];
      rows[p + 1] = rows[x] | rows[y];
      anc[p] = anc[p + 1] = anc[x] | anc[y] | (1ULL << x) | (1ULL << y);
      wire[p] = a;
      wire[p + 1] = b;
      last[a] = p;
      last[b] = p + 1;
    }
    for (int i = 0; i < m; i++) {
      hit[last[i]] = 0;
      for (int j = 1; j < (1 << m); j++)
        if (m - __builtin_popcount(j) == i)
          hit[last[i]] |= V(1) << j;
      if (i)
        assert(!(rows[last[i - 1]] & ~rows[last[i]]));
    }
    for (int i = L - 1; i >= 0; i--) {
      int p = m + 2 * i, x = u[i], y = v[i];
      hit[x] = (hit[p] & rows[y]) | (hit[p + 1] & ~rows[y]);
      hit[y] = (hit[p] & rows[x]) | (hit[p + 1] & ~rows[x]);
    }
    for (int i = 0; i < t; i++) {
      support[i] = 0;
      hit[i] &= rows[i];
      for (int j = 0; j < m; j++)
        if (rows[i] >> (1 << j) & 1)
          support[i] |= 1 << j;
    }
  }
};
inline int first(V x) {
  return U(x) ? __builtin_ctzll(x) : 64 + __builtin_ctzll(x >> 64);
}
inline int first(U x) { return __builtin_ctzll(x); }
inline int pc(U x) { return __builtin_popcountll(x); }
inline int count(V x) { return pc(U(x)) + pc(U(x >> 64)); }
