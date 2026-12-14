// A second compilation of the interface. Simulate all bit columns for
// each of the 16 deletion histories. Recurse over *sets* of left rows.
// No stored game IDs, assignments of classes, or search logs are trusted.
#include "solve.hpp"
#include <bitset>
#define main batchmain
#include "batch.cpp"
#undef main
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
struct Check : Batch {
  Log log;
  U heavier[5] = {};
  vector<pair<int, U>> sources;
  vector<array<int, 64>> look;
  vector<ID> tests;
  unordered_map<U, bool> cache;
  unordered_map<ID, Bits> options[64];
  unordered_map<Game, bool, Hash> covered;

  long long details = 0;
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
          it->second[j] = implies(g[i], db[j].g[i]);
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
      it->second = direct_cover(g) || profiles(g, 0, r);
    }
    return it->second;
  }
  int check() {
    for (int i = 0; i < sources.size(); i++) {
      auto [b, x] = sources[i];
      tests[i] = compile(x, b);
    }
    vector<Game> valid;
    Game u = {};
    for (auto &w : look) {
      Game g = {};
      FORBITS(y, ordinary) g[y] = tests[w[y]];
      if (!monotone(g) || !fullports(g) || !monotone(g))
        continue;
      if (valid.empty())
        u = g;
      else
        u = relax(u, g);
      valid.push_back(g);
    }
    if (valid.empty())
      return 0;
    if (verify(u))
      return 1;
    for (auto &g : valid) {
      details++;
      if (!verify(g))
        return 3;
    }
    return 2;
  }
};
int main(int argc, char **argv) {
  Pairings R;
  Check s;
  ifstream file(argc >= 2 ? argv[1] : "four-ports/roots.txt");
  s.read(file);
  assert(file && s.db.size() == NROOT);
  for (auto &e : s.db)
    for (int i = 0; i < 64; i++)
      assert((ordinary & bit(i)) || !e.g[i]);
  s.init();
  unordered_map<Log, int, Hash> seen;
  string ln;
  int n = 0, c[4] = {};
  while (getline(cin, ln)) {
    n++;
    s.log = record(parse(ln));
    auto [it, fresh] = seen.try_emplace(s.log, -1);
    if (fresh)
      it->second = s.check();
    int v = it->second;
    c[v]++;
    if (v == 3)
      cout << "OPEN " << n << endl;
    if (n % 25000 == 0)
      cerr << "processed " << n << " distinct " << seen.size() << " residual "
           << c[3] << endl;
  }
  cout << "records " << n << " logs " << seen.size() << " roots " << NROOT
       << " rejected_before_search " << c[0] << " by_join " << c[1]
       << " by_matrix " << c[2] << " unresolved " << c[3] << endl;
  assert(n == 173225 && !c[3]);
  return 0;
}
