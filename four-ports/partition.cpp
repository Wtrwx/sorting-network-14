#include "solve.hpp"
struct Class {
  Game g;
  vector<int> lines;
  int mask;
};
// Run once to compute requirements for each P and relax over all matchings.
// Write a dictionary of states with their decomposition, followed by roots.
int main() {
  Pairings R;
  Solver a;
  string s;
  unordered_map<Codes, int, Hash> seen;
  unordered_map<Game, int, Hash> classes;
  vector<Class> C;
  int l = 0;
  map<int, int> hist, keys;
  while (getline(cin, s)) {
    ++l;
    Left P(a, parse(s));
    auto [it, add] = seen.try_emplace(raw(P), -1);
    if (!add) {
      if (it->second >= 0)
        C[it->second].lines.push_back(l);
      continue;
    }
    Game u = {}, g = {};
    int n = 0;
    for (auto &M : R.reach) {
      if (!P.game(M, g) || !a.monotone(g))
        continue;
      Game h = g;
      if (!a.fullports(h) || !a.monotone(h))
        continue;
      if (!n++)
        u = h;
      else
        u = a.relax(u, h);
    }
    if (!n)
      continue;
    a.strengthen(u);
    if (!a.fullports(u))
      continue;
    int mask = 15;
    for (int i : {1, 4, 16, 32})
      mask &= a.required(u[i]);
    auto [p, fresh] = classes.try_emplace(u, C.size());
    if (fresh)
      C.push_back({u, {}, mask});
    it->second = p->second;
    C[it->second].lines.push_back(l);
  }
  cout << a.node.size() << " " << C.size() << "\n";
  for (auto [x, y, z] : a.node)
    cout << x << " " << y << " " << z << "\n";
  int total = 0;
  for (auto &c : C) {
    cout << c.mask;
    for (auto i : c.g)
      cout << " " << i;
    cout << " " << c.lines.size();
    for (int i : c.lines)
      cout << " " << i;
    cout << "\n";
    hist[c.mask] += c.lines.size();
    keys[c.mask]++;
    total += c.lines.size();
  }
  cerr << "nodes " << a.node.size() << " left " << seen.size() << " games "
       << C.size() << " covered " << l - total << " remaining " << total
       << endl;
  for (auto [k, v] : hist)
    cerr << k << " groups " << keys[k] << " n " << v << endl;
}
