#include "net.hpp"
#include <unordered_map>
#include <cstring>
// State: all distinct binary rows at a cut. Arbitrary output permutations are free.
// Column permutations and duality preserve the minimum remaining size.
using Rows = vector<uint16_t>;
constexpr int N = 14;
inline int countbits(int x) { return __builtin_popcount(x); }
inline int first(int x) { return __builtin_ctz(x); }
inline int clog2(U x) { return x <= 1 ? 0 : 64 - __builtin_clzll(x - 1); }
struct HashRows {
  size_t operator()(const Rows &s) const {
    U h = s.size();
    for (auto x : s)
      h = (h ^ x) * 0x9e3779b97f4a7c15ULL;
    return h ^ (h >> 27);
  }
};
struct Entry {
  int level = -1, bound = 0;
  bool emitted = false;
};
struct Engine {
  unordered_map<Rows, Entry, HashRows> cache;
  long long calls = 0, forks = 0, blocked = 0;
  size_t limit = 2300000;
  long long forced = 0;
  Rows normalize(Rows v, int n) {
    int full = (1 << n) - 1;
    sort(v.begin(), v.end());
    v.erase(unique(v.begin(), v.end()), v.end());
    int sums[N] = {}, nr = 0, bal = 0;
    U sig[N] = {};
    for (int x : v) {
      int w = countbits(x);
      bal += (w < n - w) - (w > n - w);
      nr += 2 * w - n;
    }
    if (bal < 0 || (bal == 0 && nr > 0))
      for (auto &x : v)
        x ^= full;
    for (int x : v) {
      int w = countbits(x);
      U h = 0x9e3779b97f4a7c15ULL * (w + 1);
      h ^= h >> 31;
      h *= 0x94d049bb133111ebULL;
      for (int m = x; m; m &= m - 1) {
        int i = first(m);
        sums[i]++;
        sig[i] += h;
      }
    }
    int p[N], orig[N];
    iota(orig, orig + n, 0);
    sort(orig, orig + n, [&](int a, int b) {
      return sums[a] < sums[b] ||
             (sums[a] == sums[b] && (sig[a] < sig[b] || (sig[a] == sig[b] && a < b)));
    });
    for (int i = 0; i < n; i++)
      p[orig[i]] = 1 << i;
    for (auto &x : v) {
      int y = 0;
      for (int m = x; m; m &= m - 1)
        y |= p[first(m)];
      x = y;
    }
    sort(v.begin(), v.end());
    return v;
  }
  Rows project(const Rows &v, int n, int i, int val) {
    Rows w;
    w.reserve(v.size());
    int bit = 1 << i, m = bit - 1;
    for (int x : v)
      if (!!(x & bit) == val)
        w.push_back((x & m) | ((x >> 1) & ~m));
    w.push_back(0);
    w.push_back((1 << (n - 1)) - 1);
    return w;
  }
  ofstream proof;
  long long claims = 0;
  int bound(Rows rows, int n, int depth, bool explain = false) {
    if (n < 2)
      return 0;
    calls++;
    if (!explain && cache.size() >= limit) {
      cerr << "state limit reached" << endl;
      exit(2);
    }
    auto v = normalize(std::move(rows), n);
    auto it = cache.find(v);
    int old = 0;
    if (it != cache.end()) {
      if ((!explain && it->second.level >= depth) || (explain && it->second.emitted))
        return it->second.bound;
      old = it->second.bound;
    }
    if (explain)
      assert(it != cache.end());
    auto save = [&](int b) {
      if (explain) {
        assert(b >= old);
        it->second.emitted = true;
        claims++;
        proof << old;
        for (int x : v)
          proof << " " << x;
        proof << "\n";
        return old;
      }
      if (cache.size() < limit || old)
        cache[std::move(v)] = {depth, b};
      return b;
    };
    int full = (1 << n) - 1, div = full >> 1, inv[N] = {};
    int rep[N + 1], basis[N] = {};
    fill(rep, rep + n + 1, -1);
    int r = 0;
    for (int x : v) {
      int w = countbits(x);
      if (rep[w] < 0)
        rep[w] = x;
      for (int a = x ^ rep[w]; a;) {
        int i = first(a);
        if (!basis[i]) {
          basis[i] = a;
          r++;
          break;
        }
        a ^= basis[i];
      }
      if (x && x != full) {
        int top = 31 - __builtin_clz(full ^ x);
        div &= ~(((1 << top) - 1) & -(x & -x));
        for (int m = x; m; m &= m - 1)
          inv[first(m)] |= full ^ x;
      }
    }
    if (div) {
      // Boundary i is never crossed by a 1 on its left and a 0 on its right.
      int left = first(div) + 1;
      int mask = (1 << left) - 1;
      Rows lo, hi;
      for (int x : v) {
        lo.push_back(x & mask);
        hi.push_back(x >> left);
      }
      int a = bound(std::move(lo), left, depth, explain),
          b = bound(std::move(hi), n - left, depth, explain);
      return save(a + b);
    }
    if (explain && (r >= old || old <= 1))
      return save(old);
    int low = max({1, explain ? 0 : old, r});
    U weights[2][N] = {}, total[2] = {};
    for (int dir = 0; dir < 2; dir++) {
      for (int i = 0; i < n; i++) {
        int singleton = (dir ? 0 : full) ^ (1 << i);
        if (!binary_search(v.begin(), v.end(), singleton))
          continue;
        int b = bound(project(v, n, i, dir), n - 1, depth, explain);
        assert(b < 63);
        total[dir] += (weights[dir][i] = 1ULL << b);
      }
      low = max(low, clog2(total[dir]));
    }
    if (explain) {
      if (low >= old)
        return save(low);
      low = old - 1;
    } else if (depth == 0)
      return save(low);
    if (!old && !explain)
      low = max(low, bound(v, n, depth - 1));
    auto excluded = [&](int i, int j) {
      for (int t = 0; t < 2; t++) {
        U a = weights[t][i], b = weights[t][j];
        if (total[t] + max(a, b) - min(a, b) > (1ULL << low))
          return true;
      }
      return false;
    };
    // At budget low, the two extreme paths touched by the first gate
    // coalesce, with remaining depth at most the smaller of their two caps minus one.
    forks++;
    // Find a set of pairs such that every feasible path tree must
    // compare at least one of them as the first gate on BOTH its wires.
    // Such a gate can be commuted in front of the entire suffix.
    int allowed[N];
    fill(allowed, allowed + n, full);
    int best = 100;
    for (int dir = 0; dir < 2; dir++) {
      int pos[N], h[N], cnt = 0, ban[N] = {};
      for (int j = 0; j < n; j++)
        if (weights[dir][j]) {
          pos[cnt] = j;
          h[cnt++] = __builtin_ctzll(weights[dir][j]);
        }
      if (cnt < 2 || cnt > 7)
        continue;
      int top = (1 << cnt) - 1;
      for (int j = 0; j < cnt; j++)
        ban[j] = top;
      if (explain)
        for (int i = 0; i < cnt; i++)
          for (int j = i + 1; j < cnt; j++) {
            int a = pos[i], b = pos[j];
            if (excluded(a, b))
              continue;
            Rows w = v;
            for (auto &x : w)
              x = applygate(x, a, b);
            auto e = cache.find(normalize(std::move(w), n));
            if (e == cache.end() || e->second.bound < low)
              ban[i] ^= 1 << j, ban[j] ^= 1 << i;
          }
      auto impossible = [&]() {
        int dp[128] = {};
        for (int s = 1; s <= top; s++) {
          int i = first(s), t = s & (s - 1);
          if (!t) {
            dp[s] = h[i];
            continue;
          }
          if (!(t & (t - 1))) {
            int j = first(t);
            dp[s] = 1 + max(h[i], h[j]) + ((ban[i] >> j & 1) && h[i] == h[j]);
            continue;
          }
          int val = 100;
          for (int r = t; r; r = (r - 1) & t)
            val = min(val, 1 + max(dp[r], dp[s ^ r]));
          dp[s] = val;
        }
        return dp[top] > low;
      };
      if (!impossible())
        continue;
      if (cnt <= 5)
        for (int i = 0; i < cnt; i++)
          for (int j = i + 1; j < cnt; j++) {
            if (!(ban[i] >> j & 1))
              continue;
            ban[i] ^= 1 << j;
            ban[j] ^= 1 << i;
            if (!impossible()) {
              ban[i] ^= 1 << j;
              ban[j] ^= 1 << i;
            }
          }
      int cost = 0;
      for (int i = 0; i < cnt; i++)
        cost += countbits(ban[i]) - 1;
      if (cost < best) {
        best = cost;
        fill(allowed, allowed + n, 0);
        for (int i = 0; i < cnt; i++)
          for (int j = i + 1; j < cnt; j++)
            if (ban[i] >> j & 1)
              allowed[pos[i]] |= 1 << pos[j];
      }
    }
    if (best < 100)
      forced++;
    struct Choice {
      int a, b, score;
    };
    Choice choices[91];
    int m = 0;
    for (int i = 0; i < n; i++)
      for (int j = i + 1; j < n; j++)
        if ((inv[i] >> j & 1) && (inv[j] >> i & 1)) {
          if (!(allowed[i] >> j & 1))
            continue;
          if (excluded(i, j)) {
            blocked++;
            continue;
          }
          int score = 0;
          for (int x : v)
            if ((x >> i & 1) && !(x >> j & 1))
              score++;
          choices[m++] = {i, j, score};
        }
    sort(choices, choices + m, [](auto a, auto b) { return a.score > b.score; });
    for (int g = 0; g < m; g++) {
      auto [a, b, score] = choices[g];
      Rows w = v;
      for (auto &x : w)
        x = applygate(x, a, b);
      if (explain) {
        int got = bound(std::move(w), n, depth, true);
        assert(got >= low);
      } else if (bound(std::move(w), n, depth - 1) < low)
        return save(low);
    }
    return save(low + 1);
  }
};
int main(int argc, char **argv) {
  if (argc < 5)
    return 1;
  Net v = readfile(argv[1]);
  int n = atoi(argv[2]), q = atoi(argv[3]), depth = atoi(argv[4]);
  assert(n >= 2 && n <= N && q <= v.size() && depth >= 0);
  v.resize(q);
  Rows X;
  vector<int> seen(1 << n);
  for (int x = 0; x < (1 << n); x++) {
    int y = x;
    for (auto [i, j] : v)
      y = applygate(y, i, j);
    if (!seen[y]++)
      X.push_back(y);
  }
  Engine s;
  if (getenv("MAX_KEYS"))
    s.limit = atoll(getenv("MAX_KEYS"));
  for (int d = 0; d <= depth; d++) {
    int b = s.bound(X, n, d);
    cout << "prefix " << q << " rows " << X.size() << " level " << d << " suffix >= " << b
         << " total >= " << q + b << " keys " << s.cache.size() << " calls " << s.calls
         << " branches " << s.forks << " blocked " << s.blocked << " forced " << s.forced << endl;
    if (n == 14 && q + b >= 51 && !getenv("ALL_LEVELS"))
      break;
  }
  if (argc >= 6) {
    s.proof.open(argv[5]);
    assert(s.proof);
    int b = s.bound(X, n, depth, true);
    cerr << "certificate " << s.claims << " claims, bound " << b << endl;
  }
  return 0;
}
