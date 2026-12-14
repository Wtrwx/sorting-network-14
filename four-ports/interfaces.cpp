#ifdef NDEBUG
#error Keep assertions enabled when verifying this proof.
#endif
// Verify the implications directly, one reachability matrix at a time.
// This file does not need the solver, how the roots were found, or even
// the operation used to relax a disjunction of different matchings.
#include <algorithm>
#include <array>
#include <bit>
#include <bitset>
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
using namespace std;
using U = uint64_t;
using ID = unsigned;
using Game = array<ID, 64>;
using Node = array<ID, 3>;
using Matrix = array<U, 64>;
using Perm = array<int, 7>;
using Net = vector<pair<int, int>>;
U ordinary = 0;
int row[127];
U bit(int j) { return U(1) << j; }
int pc(U x) { return popcount(x); }
int lo(U x) { return countr_zero(x); }
#define FORBITS(i, X)                                                          \
  for (U i##_bits = (X), i = 0; i##_bits && ((i = lo(i##_bits)), true);        \
       i##_bits &= i##_bits - 1)
struct Hash {
  template <class T> size_t operator()(const T &a) const {
    U h = 23;
    for (U i : a)
      h = (h + i) * 0x9e3779b97f4a7c15ULL;
    return h ^ (h >> 35);
  }
};
Net parse(string s) {
  Net p;
  istringstream f(s);
  auto next = [&]() {
    char c = 0;
    f >> c;
    assert(f);
    return c;
  };
  char c = next();
  assert(c == '[');
  while (true) {
    int i, j;
    c = next();
    assert(c == '(');
    f >> i;
    c = next();
    assert(c == ',');
    f >> j;
    c = next();
    assert(c == ')');
    p.emplace_back(i, j);
    c = next();
    if (c == ']')
      break;
    assert(c == ',');
  }
  f >> ws;
  assert(f.eof());
  return p;
}
struct Interface {
  vector<Node> node;
  unordered_map<Node, ID, Hash> ids;
  vector<unsigned> required;
  vector<Game> db;
  ID make(ID a, ID b, ID c) {
    if (b == 1 || c == 1)
      b = c = 1;
    if (b == 1 && a == 1)
      return 1;
    Node k{a, b, c};
    auto [it, fresh] = ids.try_emplace(k, node.size());
    if (fresh) {
      node.push_back(k);
      unsigned mask = (a == 1) + 2 * (required.at(a) & required.at(b));
      required.push_back(mask & 15);
    }
    return it->second;
  }
  void read(istream &f) {
    int n, q;
    f >> n >> q;
    assert(f && q == 275 && n == 3049);
    for (int i = 0; i < n; i++) {
      ID a, b, c;
      f >> a >> b >> c;
      assert(f);
      if (i < 3) {
        assert(a == i && b == i && c == (i == 2 ? 0 : i));
        node.push_back({a, b, c});
        ids[node.back()] = i;
        required.push_back(i == 1 ? 15 : 0);
      } else {
        assert(a < i && b < i && c < i);
        ID j = make(a, b, c);
        assert(j == i);
      }
    }
    vector<int> depth(n);
    for (int i = 3; i < n; i++)
      for (ID j : node[i])
        depth[i] = max(depth[i], 1 + depth[j]);
    db.resize(q);
    for (Game &g : db) {
      int ignored, end;
      f >> ignored;
      for (ID &x : g) {
        f >> x;
        assert(f && x < n && depth[x] <= 4);
      }
      f >> end;
      assert(f && end == 0);
    }
    f >> ws;
    assert(f.eof());
  }
  ID impose(ID k, unsigned bits) {
    if (!bits || k == 1)
      return k;
    auto [a, b, c] = node[k];
    ID i = (bits & 1) ? 1 : impose(a, bits / 2), j = impose(b, bits / 2);
    return make(i, j, c);
  }
  bool fullports(Game &g) {
    FORBITS(x, ordinary) {
      int h = 0;
      for (int u : {1, 4, 16, 32})
        if (x & u)
          h |= required[g[u]];
      g[x] = impose(g[x], h);
      if (g[x] == 1)
        return false;
    }
    return true;
  }
  bool monotone(const Game &g) {
    FORBITS(x, ordinary) if (node[g[x]][0] == 1) {
      if (!x)
        return false;
      FORBITS(y, ordinary) if ((x & y) == x && node[g[y]][1] == 1) return false;
    }
    return true;
  }
  // Add the necessary task in which every live port is cleared.
  // When strictly below the target count the new task disappears.
  unordered_map<U, ID> cached;
  ID greedy(ID h, int t, int w, int goal) {
    if (w < goal || h == 1)
      return h;
    if (w > goal + t)
      return 1;
    if (!w || !t)
      return h ? h : 2;
    U key = (U(h) << 12) + t * 64 + w * 8 + goal;
    if (auto it = cached.find(key); it != cached.end())
      return it->second;
    auto [a, b, c] = node[h];
    ID x = greedy(a, t - 1, w, goal), z = greedy(c, t - 1, w - 1, goal);
    return cached[key] = make(x, b, z);
  }
  void strengthen(Game &g) {
    FORBITS(x, ordinary) {
      int w = pc(x);
      g[x] = greedy(g[x], 4, w, max(0, 2 * w - 7));
    }
  }
};
constexpr int NROOT = 275;
using Bits = bitset<NROOT>;
using Log = array<U, 31>;
Log record(const Net &v) {
  Log events = {};
  assert(v.size() == 16);
  for (int h = 0; h < 16; h++) {
    U a[6] = {};
    for (int i = 0; i < 6; i++)
      for (int j = 0; j < 64; j++)
        if (j >> i & 1)
          a[i] |= bit(j);
    int t = 0;
    for (auto [i, j] : v) {
      assert(i >= 0 && i < 6);
      if (j >= 0) {
        assert(i < j && j < 6);
        U x = a[i];
        a[i] &= a[j];
        a[j] |= x;
      } else {
        assert(j == -1 && t < 4);
        int w = 1 << t;
        events[w - 1 + (h & (w - 1))] = a[i] & ordinary;
        if (h & w)
          a[i] = 0;
        ++t;
      }
    }
    assert(t == 4);
    U bad = 0;
    for (int i = 1; i < 6; i++)
      bad |= a[i - 1] & ~a[i];
    events[15 + h] = bad & ordinary;
  }
  assert(events[15] == 0);
  return events;
}
struct Check : Interface {
  Log log;
  U heavier[5] = {};
  vector<pair<int, U>> sources;
  vector<array<int, 64>> look;
  vector<ID> tests;
  unordered_map<U, bool> cache;
  unordered_map<ID, Bits> options[64];
  unordered_map<Game, bool, Hash> covered;
  long long profiled = 0;

  void init() {
    for (int i = 0; i <= 4; i++)
      FORBITS(x, ordinary) if (pc(x) > i) heavier[i] |= bit(x);
    // Re-enumerate inputs from seven ternary outcomes and use the inverse
    // permutation (right to left) instead of permuting subsets to the right.
    vector<pair<int, int>> input;
    for (int n = 0; n < 2187; n++) {
      int x = 0, y = 0, r = n;
      for (int i = 0; i < 7; i++, r /= 3) {
        if (r % 3 == 1)
          x |= 1 << i;
        if (r % 3 == 2)
          y |= 1 << i;
      }
      if (x != 127 && y != 127)
        input.emplace_back(x, y);
    }
    Perm p = {0, 1, 2, 3, 4, 5, 6};
    set<Matrix> all;
    do {
      Matrix M = {};
      int l[128] = {};
      for (int i = 1; i < 128; i++)
        l[i] = l[i & (i - 1)] | (1 << p[lo(i)]);
      for (auto [x, y] : input)
        M[row[y]] |= bit(row[l[x]]);
      all.insert(M);
    } while (next_permutation(p.begin(), p.end()));
    assert(all.size() == 120);
    map<pair<int, U>, int> index;
    for (auto &M : all) {
      array<int, 64> w = {};
      FORBITS(y, ordinary) {
        auto key = make_pair(pc(y), M[y]);
        auto [it, add] = index.try_emplace(key, index.size());
        if (add)
          sources.push_back(key);
        w[y] = it->second;
      }
      look.push_back(w);
    }
    tests.resize(sources.size());
    cerr << "matrices " << all.size() << " distinct queries " << sources.size()
         << endl;
  }
  ID compile(U group, int b, int t = 0, int h = 0) {
    if (!group)
      return 0;
    if (!b || t == 4) {
      U bad = log[15 + h];
      if (b)
        bad |= heavier[pc(h)];
      return group & bad ? 1 : 2;
    }
    int w = 1 << t;
    U active = log[w - 1 + h] & group;
    ID x = compile(group, b, t + 1, h);
    ID y = active ? compile(group ^ active, b, t + 1, h) : x;
    ID z = compile(active, b - 1, t + 1, h + w);
    return make(x, y, z);
  }
  bool implies(ID h, ID g) {
    if (h == g || !g || h == 1)
      return true;
    if (!h || g == 1)
      return false;
    U key = U(h) << 32 | g;
    if (auto it = cache.find(key); it != cache.end())
      return it->second;
    auto x = node[h], y = node[g];
    for (int i = 0; i < 3; i++)
      if (!implies(x[i], y[i]))
        return cache[key] = false;
    return cache[key] = true;
  }
  bool direct_cover(const Game &g) {
    Bits x;
    x.set();
    FORBITS(i, ordinary) {
      auto [it, add] = options[i].try_emplace(g[i]);
      if (add)
        for (int j = 0; j < NROOT; j++)
          it->second[j] = implies(g[i], db[j][i]);
      x &= it->second;
      if (x.none())
        return false;
    }
    return true;
  }
  // Split on all ordinary trajectories of the four singletons.
  // Mask zero is also tried. Compatibility is checked via equal suffixes.
  ID lock(ID a, int r, int left) {
    if (!left || a == 1)
      return a;
    auto [x, y, z] = node[a];
    if (r & 1)
      return make(1, lock(y, r / 2, left - 1), z);
    return make(lock(x, r / 2, left - 1), 1, 1);
  }
  bool profiles(Game &g, int assigned, array<int, 4> &r) {
    static constexpr int Y[4] = {1, 4, 16, 32};
    if (assigned == 4) {
      Game q = g;
      if (!fullports(q) || !monotone(q))
        return true;
      return direct_cover(q);
    }
    int i = Y[assigned];
    ID v = g[i];
    for (int m = 0; m < 16; m++) {
      bool ok = true;
      for (int j = 0; j < assigned; j++)
        for (int k = 0; k < 4; k++)
          if ((r[j] & m) >> k & 1)
            ok &= (r[j] >> k) == (m >> k);
      if (!ok)
        continue;
      g[i] = lock(v, m, 4);
      r[assigned] = m;
      if (g[i] != 1 && !profiles(g, assigned + 1, r)) {
        g[i] = v;
        return false;
      }
    }
    g[i] = v;
    return true;
  }
  bool verify(Game g) {
    strengthen(g);
    if (!fullports(g) || !monotone(g))
      return true;
    auto [it, fresh] = covered.try_emplace(g, false);
    if (fresh) {
      array<int, 4> r = {};
      it->second = direct_cover(g);
      if (!it->second) {
        ++profiled;
        it->second = profiles(g, 0, r);
      }
    }
    return it->second;
  }
  int check() {
    for (int i = 0; i < sources.size(); i++) {
      auto [b, x] = sources[i];
      tests[i] = compile(x, b);
    }
    int n = 0;
    for (auto &w : look) {
      Game g = {};
      FORBITS(y, ordinary) g[y] = tests[w[y]];
      if (!monotone(g) || !fullports(g) || !monotone(g))
        continue;
      ++n;
      if (!verify(g))
        return -1;
    }
    return n;
  }
};
int main(int argc, char **argv) {
  for (int i = 0; i < 127; i++) {
    int x = i;
    for (auto [a, b] : Net{{0, 1}, {2, 3}, {4, 5}, {0, 2}, {4, 6}, {0, 4}})
      if (x >> a & 1 && !(x >> b & 1))
        x ^= (1 << a) | (1 << b);
    row[i] = x >> 1;
    ordinary |= bit(row[i]);
  }
  assert(pc(ordinary) == 38);
  Check s;
  ifstream file(argc >= 2 ? argv[1] : "roots.txt");
  s.read(file);
  for (auto &g : s.db)
    for (int i = 0; i < 64; i++)
      assert((ordinary & bit(i)) || !g[i]);
  s.init();
  unordered_map<Log, int, Hash> seen;
  string ln;
  int n = 0, reject = 0;
  long long total = 0;
  while (getline(cin, ln)) {
    n++;
    s.log = record(parse(ln));
    auto [it, fresh] = seen.try_emplace(s.log, -1);
    if (fresh)
      it->second = s.check();
    if (it->second < 0) {
      cerr << "OPEN " << n << endl;
      return 1;
    }
    total += it->second;
    if (it->second == 0) {
      reject++;
      if (argc >= 3)
        cout << "early " << n << "\n";
    }
    if (n % 25000 == 0)
      cerr << n << " records, " << s.covered.size() << " games" << endl;
  }
  cout << "records " << n << " logs " << seen.size() << " roots " << NROOT
       << " early " << reject << " valid_pairs " << total << " games "
       << s.covered.size() << " refined " << s.profiled << " unresolved 0"
       << endl;
  assert(n == 173225);
  return 0;
}
