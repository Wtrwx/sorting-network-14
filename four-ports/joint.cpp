#define CHECK_NO_MAIN
#include "check.cpp"
#define main batchmain
#include "batch.cpp"
#undef main
// Counterexample-guided splits of a family of still possible matchings.
// A single right program is sought for one shared matching for all rows.
struct Joint : Batch {
  const Pairings &R;
  explicit Joint(const Pairings &pairs) : R(pairs) {}
  Net p;
  vector<Game> roots;
  int ln, budget, success = 0, best = 99999, trials = 0;
  long long checked = 0;
  bool exhaustive = true;
  bool valid(int k, const Net &q) {
    auto n = expand(p, q, R.full[k]);
    auto f = ::direct(n);
    checked += 16384;
    if (f.count() < best) {
      best = f.count();
      ofstream w("build/r4/best" + to_string(ln) + ".txt");
      w << repr(n) << "\n";
    }
    return f.none();
  }
  void search(const List &l, int depth) {
    if (l.empty() || success)
      return;
    clear();
    Game u = roots[l.front()];
    for (int i = 1; i < l.size(); i++)
      u = relax(u, roots[l[i]]);
    calls++;
    bool ok = solve(u, 4, budget);
    work += states[0];
    if (!ok) {
      if (cutoff) {
        exhaustive = false;
        cerr << "cutoff " << ln << " depth " << depth << " n " << l.size()
             << endl;
      } else
        cout << "exclude " << ln << " " << states[0] << " " << l.size() << "\n";
      return;
    }
    Net q = witness();
    assert(accepts(*this, u, q));
    trials++;
    Dual Z;
    Z.prepare(p, q);
    vector<bool> pass(R.reach.size());
    for (int i = 0; i < R.reach.size(); i++) {
      bool can = true;
      FORBITS(y, ordinary)
      FORBITS(x, R.reach[i][y]) if (Z.bad[x][y]) can = false;
      pass[i] = can;
    }
    int hits = 0;
    for (int k = 0; k < R.full.size(); k++) {
      bool z = valid(k, q);
      assert(z == pass[R.index[k]]);
      hits += z;
    }
    cout << "tested " << ln << " depth " << depth << " matchings " << l.size()
         << " N " << q.size() + 31 << " best " << best << " valid " << hits
         << " right " << repr(q) << endl;
    if (hits) {
      success = 1;
      return;
    }
    // Make one failing compressed pair reachable throughout each child.
    // Such a child cannot accept this candidate even after relaxation.
    List v = l;
    vector<List> parts;
    while (v.size()) {
      int most = 0, a = -1, b = -1;
      FORBITS(y, ordinary) FORBITS(x, ordinary) if (Z.bad[x][y]) {
        int n = 0;
        for (int i : v)
          n += R.reach[i][y] >> x & 1;
        if (n > most)
          a = x, b = y, most = n;
      }
      assert(most > 0);
      List h, w;
      for (int i : v)
        (R.reach[i][b] >> a & 1 ? h : w).push_back(i);
      cout << "conflict " << ln << " x " << a << " y " << b
           << " eliminated_tables " << h.size() << "\n";
      parts.push_back(h);
      v.swap(w);
    }
    assert(parts.size() > 1);
    for (auto &h : parts)
      search(h, depth + 1);
  }
  void run(int n, const Net &v) {
    ln = n;
    p = v;
    Left L(*this, p);
    best = 99999;
    trials = success = calls = 0;
    exhaustive = true;
    checked = work = 0;
    roots.assign(R.reach.size(), Game{});
    List l;
    for (int i = 0; i < R.reach.size(); i++) {
      auto &g = roots[i];
      if (!L.game(R.reach[i], g) || !monotone(g) || !fullports(g) ||
          !monotone(g))
        continue;
      strengthen(g);
      l.push_back(i);
    }
    search(l, 0);
    cout << "SUMMARY " << ln << " "
         << (success      ? "SAT"
             : exhaustive ? "UNSAT"
                          : "UNKNOWN")
         << " candidates " << trials << " checks " << checked << " best "
         << (trials ? best : -1) << " calls " << calls << " states " << work
         << endl;
  }
};
int main(int argc, char **argv) {
  if (argc < 4) {
    cerr << "usage: joint budget node-limit record [record ...]\n";
    return 2;
  }
  for (int x = 0; x < 16384; x++)
    for (int i = 0; i < 14; i++)
      in[i][x] = x >> i & 1;
  Pairings pairs;
  set<int> indices;
  for (int i = 3; i < argc; i++)
    indices.insert(atoi(argv[i]));
  int n = 0;
  string s;
  while (getline(cin, s))
    if (indices.count(++n)) {
      // Keep the internal requirement numbering independent of earlier
      // records and share only the read-only reachability tables.
      Joint j(pairs);
      j.budget = atoi(argv[1]);
      j.limit = atoi(argv[2]);
      j.run(n, parse(s));
    }
}
