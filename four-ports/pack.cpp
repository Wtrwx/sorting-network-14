// Choose a small collection of weaker problems. This optimizer is not
// trusted by the final checks. Only the resulting set of roots matters.
#include "solve.hpp"
#define main batchmain
#include "batch.cpp"
#undef main
struct Pack : Batch {
  unordered_map<U, bool> cache;
  bool le(ID h, ID g) {
    if (h == g || !g || h == 1)
      return true;
    if (!h || g == 1)
      return false;
    U key = U(h) << 32 | g;
    if (auto it = cache.find(key); it != cache.end())
      return it->second;
    auto x = node[h], y = node[g];
    for (int i = 0; i < 3; i++)
      if (!le(x[i], y[i]))
        return cache[key] = false;
    return cache[key] = true;
  }
  bool le(const Game &h, const Game &g) {
    FORBITS(y, ordinary) if (!le(h[y], g[y])) return false;
    return true;
  }
  vector<Game> tests, roots;
  vector<int> weights;
  set<int> special;
  void loadset(int mode, string name, const vector<string> &files) {
    Batch src;
    ifstream f(name);
    assert(f);
    src.read(f);
    vector<ID> conv = {0, 1, 2};
    auto convert = [&](Game g) {
      while (conv.size() < src.node.size()) {
        auto [i, j, k] = src.node[conv.size()];
        conv.push_back(make(conv[i], conv[j], conv[k]));
      }
      for (ID &x : g)
        x = conv.at(x);
      return g;
    };
    if (mode)
      for (auto &e : src.db) {
        bool keep = mode == 2;
        if (mode == 1)
          for (int i : e.lines)
            keep |= !special.count(i);
        if (keep)
          tests.push_back(convert(e.g));
      }
    for (auto &file : files) {
      int source = file.ends_with("twelve")     ? 2
                   : file.ends_with("s-traces") ? 1
                                                : 0;
      if (source != mode)
        continue;
      ifstream in(file);
      assert(in);
      string line;
      while (getline(in, line)) {
        istringstream w(line);
        string status;
        int states, count, x;
        w >> status >> states >> count;
        if (status != "closed")
          continue;
        List l;
        while (w >> x) {
          if (x < 0 || x >= int(src.db.size())) {
            cerr << "Invalid grouping index " << x << " in " << file << endl;
            exit(1);
          }
          l.push_back(x);
        }
        assert(!l.empty());
        roots.push_back(convert(src.combine(l)));
        weights.push_back(states);
      }
    }
  }
  void output() {
    int n = roots.size(), m = tests.size();
    vector<List> cover(n);
    vector<int> used(m);
    for (int i = 0; i < n; i++)
      for (int j = 0; j < m; j++)
        if (le(tests[j], roots[i]))
          cover[i].push_back(j);
    int need = m;
    List keep;
    while (need) {
      int pick = -1;
      double best = 0;
      for (int i = 0; i < n; i++) {
        int v = 0;
        for (int j : cover[i])
          v += !used[j];
        if (v && v / sqrt(1. + weights[i]) > best)
          pick = i, best = v / sqrt(1. + weights[i]);
      }
      if (pick < 0) {
        cerr << "uncovered " << need << " of " << m << endl;
        exit(1);
      }
      keep.push_back(pick);
      for (int i : cover[pick])
        need -= !used[i]++;
    }
    sort(keep.begin(), keep.end(),
         [&](int i, int j) { return weights[i] > weights[j]; });
    List final;
    U work = 0;
    for (int i : keep) {
      bool omit = true;
      for (int j : cover[i])
        if (used[j] == 1)
          omit = false;
      if (omit) {
        for (int j : cover[i])
          used[j]--;
      } else {
        final.push_back(i);
        work += weights[i];
      }
    }
    Algebra out;
    unordered_map<ID, ID> ids = {{0, 0}, {1, 1}, {2, 2}};
    auto shrink = [&](auto &&self, ID k) -> ID {
      if (auto it = ids.find(k); it != ids.end())
        return it->second;
      auto [x, y, z] = node[k];
      ID i = self(self, x), j = self(self, y), l = self(self, z);
      return ids[k] = out.make(i, j, l);
    };
    for (int k : final)
      for (ID &i : roots[k])
        i = shrink(shrink, i);
    cerr << "tests " << m << " original " << n << " final " << final.size()
         << " estimated " << work << " nodes " << out.node.size() << endl;
    cout << out.node.size() << " " << final.size() << "\n";
    for (auto [x, y, z] : out.node)
      cout << x << " " << y << " " << z << "\n";
    for (int k : final) {
      cout << weights[k];
      for (ID i : roots[k])
        cout << " " << i;
      cout << " 0\n";
    }
  }
};
int main(int argc, char **argv) {
  Pairings R;
  Pack p;
  ifstream f("build/r4/tail.txt");
  int x, i, n;
  while (f >> x >> i >> n)
    p.special.insert(i);
  assert(f.eof() && p.special.size() == 8);
  vector<string> files(argv + 1, argv + argc);
  p.loadset(0, "build/r4/database", files);
  p.loadset(1, "build/r4/sub", files);
  p.loadset(2, "build/r4/exsub", files);
  p.output();
}
