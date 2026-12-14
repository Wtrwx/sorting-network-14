#include "solve.hpp"
#define main batchmain
#include "batch.cpp"
#undef main
int main() {
  Pairings R;
  Batch b;
  b.read(cin);
  ifstream F("build/r4/tail.txt"), p("build/r3/causal18");
  set<int> test;
  int t, i, k;
  while (F >> t >> i >> k)
    for (int j : b.db.at(i).lines)
      test.insert(j);
  assert(F.eof() && test.size() == 57 && p);
  Solver a;
  unordered_map<Game, int, Hash> index;
  vector<Entry> list;
  map<int, int> counts;
  string s;
  int ln = 0;
  while (getline(p, s)) {
    if (!test.count(++ln))
      continue;
    Left L(a, parse(s));
    int j = -1;
    for (auto &M : R.reach) {
      j++;
      Game g = {};
      if (!L.game(M, g) || !a.monotone(g) || !a.fullports(g) || !a.monotone(g))
        continue;
      a.strengthen(g);
      int C = 15;
      for (int i : {1, 4, 16, 32})
        C &= a.required(g[i]);
      auto [it, add] = index.try_emplace(g, list.size());
      if (add)
        list.push_back({g, C, {}}), counts[C]++;
      list[it->second].lines.push_back(ln * 120 + j);
    }
  }
  cerr << "rows " << test.size() << " root games " << list.size() << endl;
  for (auto &[k, v] : counts)
    cerr << "mask " << k << " unique " << v << endl;
  cout << a.node.size() << " " << list.size() << "\n";
  for (auto [x, y, z] : a.node)
    cout << x << " " << y << " " << z << "\n";
  for (auto &e : list) {
    cout << e.tag;
    for (ID k : e.g)
      cout << " " << k;
    cout << " " << e.lines.size();
    for (int i : e.lines)
      cout << " " << i;
    cout << "\n";
  }
}
