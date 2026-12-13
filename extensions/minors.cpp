#include "../net.hpp"
#include <map>
#ifdef NDEBUG
#error "Run with assertions enabled."
#endif
using Mask = __uint128_t;
int minor_first(Mask s) {
  return U(s) ? __builtin_ctzll(U(s)) : 64 + __builtin_ctzll(U(s >> 64));
}
int pc(Mask s) {
  return __builtin_popcountll(U(s)) + __builtin_popcountll(U(s >> 64));
}
constexpr int N = 14, M = 128, R = 1 << N;
struct Obstruction {
  Net v;
  int n, m, full;
  int a[60], b[60], last[N];
  Mask act[R], bad[R], unsafe[R], ALL;
  Mask above[R][N + 1];
  int val[R], hist[N + 1][N + 1];
  void init(Net w, int width) {
    n = width;
    v = w;
    m = n + 2 * v.size();
    full = (1 << n) - 1;
    assert(m < M && n <= N && v.size() <= 60);
    iota(last, last + n, 0);
    ALL = (Mask(1) << m) - 1;
    for (int j = 0; j < v.size(); j++) {
      auto [x, y] = v[j];
      a[j] = last[x];
      b[j] = last[y];
      last[x] = n + 2 * j;
      last[y] = n + 2 * j + 1;
    }
    for (int x = 0; x <= full; x++)
      val[x] = -1;
    for (auto &h : hist)
      fill(h, h + N + 1, 0);
    val[0] = 0;
    act[0] = bad[0] = unsafe[0] = 0;
    above[0][0] = ALL;
  }
  void flow(int x) {
    int t = pc(x);
    Mask s = x, one = 1;
    for (int j = 0; j < v.size(); j++) {
      int l = s >> a[j] & 1, r = s >> b[j] & 1;
      s |= Mask((l | r) + 2 * (l & r)) << (n + 2 * j);
    }
    Mask f = one << last[t - 1];
    for (int i = 0; i < n; i++)
      assert(((s >> last[i]) & 1) == (i < t));
    for (int j = (int)v.size() - 1; j >= 0; j--) {
      int p = n + 2 * j;
      if (f >> (p + (s >> b[j] & 1)) & 1)
        f |= one << a[j];
      if (f >> (p + (s >> a[j] & 1)) & 1)
        f |= one << b[j];
    }
    act[x] = s;
    bad[x] = s & ~f;
  }
  int label(int x) {
    if (val[x] >= 0)
      return val[x];
    flow(x);
    int h = 0;
    Mask hi[N + 1] = {};
    unsafe[x] = bad[x];
    for (int w = x; w; w &= w - 1) {
      int y = x ^ (w & -w);
      int l = label(y);
      h = max(h, l);
      unsafe[x] |= unsafe[y];
      for (int t = 1; t <= l; t++)
        hi[t] |= above[y][t];
    }
    // The lower bound increases by at most one: taking a raw input
    // as first contact leaves a smaller Boolean cube.
    // A safe edge attaining h must hit every proper subcube with value h.
    Mask eligible = act[x] & ~(h ? hi[h] : ALL);
    int r = h + !(eligible & ~unsafe[x]);
    val[x] = r;
    hist[pc(x)][r]++;
    for (int t = 1; t <= r; t++)
      above[x][t] = hi[t] | (ALL ^ act[x]);
    return r;
  }
  int witness(int d, bool verbose = false) {
    for (int size = d; size <= n; size++) {
      for (int x = (1 << size) - 1; x <= full;) {
        int res = label(x);
        if (res >= d) {
          if (verbose)
            cout << x << " " << size << " " << res << "\n";
          return x;
        }
        int c = x & -x, z = x + c;
        x = z + (((x ^ z) / c) >> 2);
      }
    }
    return 0;
  }
  void show() {
    cout << "bound " << label(full) << "\n";
    for (int i = 1; i <= n; i++) {
      cout << i;
      for (int j = 1; j <= i; j++)
        if (hist[i][j])
          cout << " " << j << "=" << hist[i][j];
      cout << "\n";
    }
  }
};
#ifndef MINOR_NO_MAIN
int main(int argc, char **argv) {
  if (argc < 3) return 1;
  auto o = new Obstruction;
  int n = atoi(argv[1]), d = atoi(argv[2]);
  assert(1 <= n && n <= N && 0 <= d && d <= n);
  map<array<int, 3>, int> count;
  auto test = [&](Net v, bool verbose) {
    for (int s = 0; s < 2; s++, v = dual(v, n)) {
      o->init(v, n);
      if (!d) {
        o->show();
        continue;
      }
      int x = o->witness(d, verbose);
      count[{int(v.size()), s, pc(x)}]++;
      if (!x)
        cout << "pass " << s << " " << o->label(o->full) << " " << repr(v)
             << "\n";
    }
  };
  if (argc > 3)
    for (int i = 3; i < argc; i++)
      test(readfile(argv[i]), true);
  else {
    string line;
    while (getline(cin, line))
      test(parse(line), false);
  }
  for (auto [k, c] : count)
    cerr << "size " << k[0] << " dual " << k[1] << " witness " << k[2]
         << " count " << c << "\n";
}
#endif
