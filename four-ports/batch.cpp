#include "solve.hpp"
#include <cmath>
struct Entry {
  Game g;
  int tag;
  vector<int> lines;
};
using List = vector<int>;
struct Batch : Solver {
  vector<Entry> db;
  map<int, List> groups;
  int count = 0, calls = 0, open = 0;
  long long work = 0;
  void read(istream &f) {
    int n, b;
    f >> n >> b;
    for (int i = 0; i < n; i++) {
      ID x, y, z;
      f >> x >> y >> z;
      ID k = make(x, y, z);
      assert(k == i);
    }
    db.resize(b);
    for (int j = 0; j < b; j++) {
      auto &e = db[j];
      f >> e.tag;
      for (ID &x : e.g)
        f >> x;
      int n;
      f >> n;
      e.lines.resize(n);
      for (int &x : e.lines)
        f >> x;
      groups[e.tag].push_back(j);
    }
  }
  Game combine(const List &l) {
    auto g = db[l[0]].g;
    for (int i = 1; i < l.size(); i++)
      g = relax(g, db[l[i]].g);
    return g;
  }
  int dist(ID a, ID b, int t) {
    if (a == b)
      return 0;
    if (!t || a == 1 || b == 1)
      return 100;
    if (!a || !b)
      return 25;
    auto [x, y, z] = node[a];
    auto [i, j, k] = node[b];
    return dist(x, i, t - 1) + dist(y, j, t - 1) + dist(z, k, t - 1);
  }
  int distance(int x, int y) {
    int d = 0;
    FORBITS(i, ordinary) d += dist(db[x].g[i], db[y].g[i], 4);
    return d;
  }
  // Partition by farthest pair of trees.
  pair<List, List> split(List l) {
    auto far = [&](int x) {
      int a = x, d = -1;
      for (int y : l)
        if (int dd = distance(x, y); dd > d)
          d = dd, a = y;
      return a;
    };
    int a = far(l[0]), b = far(a);
    List L, R;
    for (int i : l) {
      int d = distance(a, i) - distance(b, i);
      (d < 0 || (!d && L.size() < R.size()) ? L : R).push_back(i);
    }
    assert(!L.empty() && !R.empty());
    return {L, R};
  }
  void clear() {
    memo.clear();
    cutoff = false;
    fill(states, states + 5, 0);
    visits = 0;
    ans.clear();
  }
  int limitmain = 400000;
  void run(List l, int depth = 0) {
    Game g = combine(l);
    clear();
    limit = limitmain;
    int n = 0;
    for (int i : l)
      n += db[i].lines.size();
    calls++;
    auto tic = chrono::steady_clock::now();
    bool ok = solve(g, 4, 15);
    work += states[0];
    if (!ok && !cutoff)
      count += n;
    string result = ok ? "relaxed" : cutoff ? "timeout" : "closed";
    cerr << db[l[0]].tag << " D" << depth << " class " << l.size() << " n=" << n
         << " " << result << " nodes " << states[0] << " sec "
         << chrono::duration<double>(chrono::steady_clock::now() - tic).count()
         << " total " << count << " open " << open << " calls " << calls
         << endl;
    if ((ok || cutoff) && l.size() > 1) {
      auto [L, R] = split(l);
      run(L, depth + 1);
      run(R, depth + 1);
      return;
    }
    if (ok || cutoff)
      open += n;
    cout << result << " " << states[0] << " " << n;
    for (int i : l)
      cout << " " << i;
    cout << endl;
  }
};
int main(int argc, char **argv) {
  Pairings p;
  Batch b;
  b.read(cin);
  if (argc >= 3)
    b.limitmain = atoi(argv[2]);
  if (argc > 3) {
    List q;
    for (int i = 3; i < argc; i++)
      q.push_back(atoi(argv[i]));
    b.run(q);
  } else
    for (auto &[k, l] : b.groups)
      if (atoi(argv[1]) >> k & 1)
        b.run(l);
  cerr << "done count " << b.count << " open " << b.open << " work " << b.work
       << " calls " << b.calls << endl;
  return 0;
}
