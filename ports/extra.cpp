#include "generator.hpp"
struct Extra : Gen {
  using Wide = array<V, 4>;
  int E[4] = {1, 2, 3, 5};
  Net head = {{0, 1}, {2, 3}, {4, 5}, {0, 2}};
  long long cases[2] = {};
  Wide create() {
    Wide q = {};
    for (int x = 0; x < 127; x++) {
      int y = x;
      for (auto [a, b] : head)
        y = applygate(y, a, b);
      V v = V(1) << y;
      q[0] |= v;
      if (pc(x) <= 4)
        q[1] |= v;
      if (x && !(x & 1))
        q[2] |= v;
      if (pc(x) >= 3 && !(x & 3))
        q[3] |= v;
    }
    return q;
  }
  void close(Wide a, int m, int p, int e, int z, int left) {
    Net w = head;
    int l = 6, h = e;
    if (l > h)
      swap(l, h);
    w.emplace_back(l, h);
    w.emplace_back(min(l, 4), max(l, 4));
    w.emplace_back(0, min(l, 4));
    for (int j = 0; j < 4; j++) {
      V v = a[j];
      for (int i = head.size(); i < w.size(); i++)
        v = child(v, w[i].first, w[i].second);
      assert(!(v & mask[0]));
      a[j] = 0;
      while (v) {
        a[j] |= V(1) << (first(v) >> 1);
        v &= v - 1;
      }
    }
    Job r;
    r.f = a[0];
    r.h = a[1];
    r.d[m] = a[2];
    r.e[p] = a[3];
    cases[3 - z]++;
    pre = w;
    if (left > 0)
      assert(!check(r, z, left - 1));
    all(r, z, left, 0, 63);
  }
  void visit(Wide a, int m, int p, int z, int left, int can, int sleep) {
    V joint = a[0] | a[1] | a[2] | a[3];
    for (int t = 0; t < 4; t++)
      if (can >> t & 1) {
        int i = E[t];
        if (!(joint & mask[6] & ~mask[i]) || !(joint & mask[i] & ~mask[6]))
          continue;
        close(a, m, p, i, z, left);
      }
    if (z == 3)
      for (int t = 0; t < 4; t++) {
        int i = E[t];
        V must = (p & 1 ? a[3] : 0);
        for (V v = a[1]; v; v &= v - 1)
          if (pc(first(v)) >= 3)
            must |= V(1) << first(v);
        if (m == 1)
          must |= a[2];
        if (must & ~mask[i])
          continue;
        auto drop = [&](V x) {
          return (x & ~mask[i]) | ((x & mask[i]) >> (1 << i));
        };
        Wide q = {a[0], drop(a[1]), a[2], p & 1 ? drop(a[3]) : a[3]};
        if (m & 1) {
          q[0] |= (a[2] & mask[i]) >> (1 << i);
          q[2] &= ~mask[i];
        }
        int ban = sleep;
        for (int b = 0; b < 4; b++)
          ban &= ~(1 << (4 * min(b, t) + max(b, t)));
        head.emplace_back(i, -1);
        visit(q, m >> 1, p >> 1, 2, left, 1 << t, ban);
        head.pop_back();
      }
    if (!left)
      return;
    for (int u = 0; u < 4; u++)
      for (int v = u + 1; v < 4; v++) {
        int i = E[u], j = E[v], id = 4 * u + v;
        if (sleep >> id & 1)
          continue;
        if (!(joint & mask[i] & ~mask[j]) || !(joint & mask[j] & ~mask[i]))
          continue;
        Wide q;
        for (int l = 0; l < 4; l++)
          q[l] = child(a[l], i, j);
        int ban = sleep;
        for (int t : {u, v})
          for (int b = 0; b < 4; b++)
            ban &= ~(1 << (4 * min(b, t) + max(b, t)));
        head.emplace_back(i, j);
        visit(q, m, p, z, left - 1, (1 << u) | (1 << v), ban);
        head.pop_back();
        sleep |= 1 << id;
      }
  }
};
int main(int argc, char **argv) {
  auto u = new Extra;
  int m = atoi(argv[1]), p = atoi(argv[2]);
  u->visit(u->create(), m, p, 3, 13, 15, 0);
  cerr << "cases " << u->cases[0] << " " << u->cases[1] << endl;
  u->report();
}
