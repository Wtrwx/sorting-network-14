#include "solve.hpp"
#define main batchmain
#include "batch.cpp"
#undef main
// Check every root, optionally in disjoint arithmetic progressions.
// The old state count in the file is for scheduling only.
int main(int argc, char **argv) {
  int start = argc > 1 ? atoi(argv[1]) : 0, step = argc > 2 ? atoi(argv[2]) : 1;
  assert(start >= 0 && start < step);
  Pairings R;
  Batch roots;
  roots.read(cin);
  assert(cin && roots.db.size() == 275);
  for (int k = start; k < roots.db.size(); k += step) {
    // Interned requirement IDs affect column order and cache placement.
    // Start every problem with exactly the published IDs, regardless of
    // which other roots this worker has already visited.
    Solver b;
    for (auto [x, y, z] : roots.node)
      b.make(x, y, z);
    assert(b.node == roots.node);
    auto &r = roots.db[k];
    assert(r.lines.empty());
    bool ok = b.solve(r.g, 4, 15);
    if (ok || b.cutoff) {
      cerr << "unproved root " << k << endl;
      return 1;
    }
    cout << k << " UNSAT " << b.states[0] << " " << b.visits;
    for (int j = 1; j <= 4; j++)
      cout << " " << b.states[j];
    cout << endl;
  }
}
