#include "solve.hpp"
#define main batchmain
#include "batch.cpp"
#undef main
// At the four singleton states, two histories that meet cannot separate.
struct Profiles : Batch {
  int Y[4] = {1, 4, 16, 32};
  int word[4];
  ID exact(ID id, int mask, int t) {
    if (t == 4 || id == 1)
      return id;
    auto [x, y, z] = node[id];
    if (mask >> t & 1)
      return make(1, exact(y, mask, t + 1), z);
    return make(exact(x, mask, t + 1), 1, 1);
  }
  unordered_map<Game, int, Hash> gid;
  vector<Entry> sub;
  vector<pair<int, int>> pos;
  void visit(int i, Game &g, int j) {
    if (j < 4) {
      for (int r = 1; r <= 15; r++) {
        ID id = g[Y[j]];
        for (int k = 0; k < 4; k++)
          id = node[id][(r >> k) & 1];
        if (id == 1)
          continue;
        bool ok = true;
        for (int k = 0; k < j; k++) {
          int h = word[k] & r;
          if (h && ((word[k] ^ r) & -(h & -h)))
            ok = false;
        }
        if (!ok)
          continue;
        word[j] = r;
        visit(i, g, j + 1);
      }
      return;
    }
    Game z = g;
    int common = 15;
    for (int k = 0; k < 4; k++) {
      common &= word[k];
      z[Y[k]] = exact(z[Y[k]], word[k], 0);
    }
    if (!fullports(z) || !monotone(z))
      return;
    auto [it, add] = gid.try_emplace(z, sub.size());
    if (add)
      sub.push_back({z, common, {}});
    sub[it->second].lines.push_back(i);
  }
  void project() {
    for (int i = 0; i < db.size(); i++)
      visit(i, db[i].g, 0);
    cout << node.size() << " " << sub.size() << "\n";
    for (auto [x, y, z] : node)
      cout << x << " " << y << " " << z << "\n";
    map<int, int> counts;
    map<int, map<int, int>> entries;
    for (auto &e : sub) {
      counts[e.tag]++;
      cout << e.tag;
      for (auto q : e.g)
        cout << " " << q;
      cout << " " << e.lines.size();
      for (int x : e.lines)
        cout << " " << x, entries[db[x].tag][e.tag]++;
      cout << "\n";
    }
    for (auto [k, n] : counts)
      cerr << "tag " << k << " unique " << n << endl;
    for (auto &[k, t] : entries) {
      cerr << "old " << k;
      for (auto [j, n] : t)
        cerr << " " << j << ":" << n;
      cerr << endl;
    }
  }
};
int main() {
  Pairings pairs;
  Profiles p;
  p.read(cin);
  p.project();
}
