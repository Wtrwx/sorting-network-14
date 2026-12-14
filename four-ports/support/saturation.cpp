#define main oldSeven
#include "seven.cpp"
#undef main
#include <array>
#include <numeric>
// A task is (row, future set of forced deletions). A zero mask
// means the row is committed to ordinary sorting. No arbitrary output
// permutation may distinguish the tasks.
struct Bag {
  U x[8] = {};
  bool operator==(const Bag &b) const { return !memcmp(x, b.x, sizeof(x)); }
};
struct HB {
  size_t operator()(const Bag &b) const {
    U h = 31;
    for (auto z : b.x)
      h = h * 0xd6e8feb86659fd93ULL + (z ^ (z >> 19));
    return h;
  }
};
struct DP : Rec {
  unordered_map<Bag, int, HB> cache3[4];
  long long nodes[4] = {};
  int n = 6;
  U rows[128];
  int w[128];
  U allU[4] = {}, one[7] = {}, two[7][7] = {};
  void start(int width) {
    n = width;
    for (int a = 0; a < 127; a++) {
      int x = a;
      if (n == 6) {
        for (auto [i, j] : Net{{0, 1}, {2, 3}, {4, 5}, {0, 2}, {4, 6}, {0, 4}})
          x = applygate(x, i, j);
        x >>= 1;
      }
      assert(n == 6);
      U y = 1ULL << x;
      rows[a] = y;
      w[a] = pc(a);
      allU[0] |= y;
      if (w[a] <= 4)
        allU[3] |= y;
      if (w[a] < 3)
        continue;
      for (int i = 0; i < 7; i++)
        if (!(a >> i & 1)) {
          one[i] |= y;
          allU[1] |= y;
          for (int j = 0; j < 7; j++)
            if (j != i && !(a >> j & 1)) {
              two[i][j] |= y;
              allU[2] |= y;
            }
        }
    }
    // Full input only contributes a sorted row, never fires any link.
  }
  void canon(Bag &s, int groups) {
    U c[6] = {};
    for (int k = 0; k < groups; k++)
      for (int i = 0; i < n; i++)
        c[i] = c[i] * 67 + pc(s.x[k] & mask[i]);
    for (int i = 1; i < n; i++)
      for (int j = i; j && c[j] < c[j - 1]; j--) {
        swap(c[j], c[j - 1]);
        int a = j - 1, b = j, d = 1 << a;
        for (int k = 0; k < groups; k++) {
          U x = s.x[k], u = x & mask[a] & ~mask[b], v = x & mask[b] & ~mask[a];
          s.x[k] = (x ^ u ^ v) | (u << d) | (v >> d);
        }
      }
  }
  bool solve(Bag s, int z, int left) {
    if (value(s.x[0], n) > left)
      return false;
    if (!z)
      return true;
    int g = 1 << z;
    canon(s, g);
    auto [it, ok] = cache3[z].try_emplace(s, left);
    if (!ok) {
      if (it->second >= left)
        return false;
      it->second = left;
    }
    nodes[z]++;
    U must = 0, joint = 0;
    for (int k = 0; k < g; k++) {
      joint |= s.x[k];
      if (k & 1)
        for (U f = s.x[k]; f; f &= f - 1) {
          int y = first(f);
          if (pc(y) >= pc(k))
            must |= 1ULL << y;
        }
    }
    for (int i = 0; i < n; i++)
      if (!(must & ~mask[i])) {
        Bag q;
        for (int k = 0; k < g; k += 2)
          q.x[k / 2] = s.x[k] | (s.x[k + 1] & ~mask[i]) |
                       ((s.x[k + 1] & mask[i]) >> (1 << i));
        if (solve(q, z - 1, left))
          return true;
      }
    if (!left)
      return false;
    for (int i = 0; i < n; i++)
      for (int j = i + 1; j < n; j++) {
        if (!(joint & mask[i] & ~mask[j]) || !(joint & mask[j] & ~mask[i]))
          continue;
        Bag q;
        for (int k = 0; k < g; k++)
          q.x[k] = child(s.x[k], i, j);
        if (solve(q, z, left - 1))
          return true;
      }
    return false;
  }
};
#ifndef SAT_NO_MAIN
int main(int argc, char **argv) {
  auto p = new DP;
  p->start(6);
  int K = atoi(argv[1]);
  int i = atoi(argv[2]), j = atoi(argv[3]);
  for (int a = 0; a < 3; a++)
    for (int b = 0; b < 3; b++)
      if (a != b) {
        Bag s;
        s.x[0] = p->allU[0];
        s.x[7] = p->allU[3];
        s.x[1 << a] = i < 0 ? p->allU[1] : p->one[i];
        s.x[(1 << a) | (1 << b)] = i < 0 ? p->allU[2] : p->two[i][j];
        bool ok = p->solve(s, 3, K - 6);
        cerr << K << " singleton " << i << " double " << j << " order " << a
             << b << " result " << ok << " nodes ";
        for (auto x : p->nodes)
          cerr << x << " ";
        cerr << endl;
        p->cache3[3].clear();
      }
  return 0;
}
#endif
