#pragma once
#include "../net.hpp"
#include <cstring>
#include <unordered_map>
#ifdef NDEBUG
#error "Run the enumeration with assertions enabled."
#endif
using V = unsigned __int128;
inline int first(V x) {
  return U(x) ? __builtin_ctzll(x) : 64 + __builtin_ctzll(x >> 64);
}
inline int first(U x) { return __builtin_ctzll(x); }
inline int pc(U x) { return __builtin_popcountll(x); }
inline int count(V x) { return pc(U(x)) + pc(U(x >> 64)); }
// Small powerset operations. One bit per binary state.
struct Rec {
  V mask[7] = {}, sorted[8] = {};
  int full[8];
  long long nodes[32] = {}, sol = 0, calls[8] = {}, empty = 0;
  struct HV {
    size_t operator()(V x) const {
      return U(x) + U(x >> 64) * 0x9e3779b97f4a7c15ULL;
    }
  };
  unordered_map<V, unsigned char, HV> cache[8];
  Net v;
  Rec() {
    for (int x = 0; x < 128; x++)
      for (int i = 0; i < 7; i++)
        if (x >> i & 1)
          mask[i] |= V(1) << x;
    for (int n = 1; n <= 7; n++) {
      full[n] = (1 << n) - 1;
      for (int i = 0; i <= n; i++)
        sorted[n] |= V(1) << (full[n] + 1 - (1 << i));
    }
  }
  V child(V s, int a, int b) {
    V t = s & mask[a] & ~mask[b];
    return (s ^ t) | (t << ((1 << b) - (1 << a)));
  }
  V normalize(V s, int n) {
    int cnt[8];
    for (int i = 0; i < n; i++) {
      cnt[i] = count(s & mask[i]);
    }
    for (int i = 1; i < n; i++)
      for (int j = i; j > 0 && cnt[j] < cnt[j - 1]; --j) {
        int x = j - 1, y = j, k = 1 << x;
        V a = s & mask[x] & ~mask[y], b = s & mask[y] & ~mask[x];
        s = (s ^ a ^ b) | (a << k) | (b >> k);
        swap(cnt[x], cnt[y]);
      }
    return s;
  }
  int value(V s, int n) {
    if (n < 2)
      return 0;
    s = normalize(s, n);
    if (!(s & ~sorted[n]))
      return 0;
    auto it = cache[n].find(s);
    if (it != cache[n].end())
      return it->second;
    calls[n]++;
    int d = 1;
    struct Choice {
      int size;
      V z;
    };
    Choice a[21];
    int k = 0;
    for (int i = 0; i < n; i++)
      for (int j = i + 1; j < n; j++)
        if ((s & mask[i] & ~mask[j]) && (s & mask[j] & ~mask[i])) {
          V z = child(s, i, j);
          a[k++] = {count(z), z};
        }
    sort(a, a + k, [](auto &x, auto &y) { return x.size < y.size; });
    int m = 50;
    for (int i = 0; i < k && m > d; i++)
      m = min(m, 1 + value(a[i].z, n));
    assert(m >= d && m != 50);
    cache[n][s] = m;
    return m;
  }
};
struct DP : Rec {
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
};
