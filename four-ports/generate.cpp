// Retain every left program which can meet each fixed set B of opponent
// marks. At this stage the opponent may choose an arbitrary causal policy
// for each B, with no dependence on A except via actual cancellations.
#define STREAM_NO_MAIN
#include "support/enumerate.cpp"
struct Generate : Stream {
  U offer[16], bad[16];
  vector<pair<int, U>> group;
  bool ok(int t, int h, U a, int b) const {
    if (!a)
      return true;
    if (t == 4 || !b)
      return !(a & bad[h]) && (!b || !(a & ~level[pc(h) + 1]));
    U active = a & offer[(1 << t) + h];
    if (active && ok(t + 1, h + (1 << t), active, b - 1) &&
        ok(t + 1, h, a ^ active, b))
      return true;
    return ok(t + 1, h, a, b);
  }
  void simulate(int t, int h, int at, array<U, 6> s) {
    while (at < path.size()) {
      auto [i, j] = path[at++];
      if (j < 0) {
        offer[(1 << t) + h] = s[i];
        simulate(t + 1, h, at, s);
        s[i] = 0;
        simulate(t + 1, h + (1 << t), at, s);
        return;
      }
      U x = s[i];
      s[i] &= s[j];
      s[j] |= x;
    }
    assert(t == 4);
    bad[h] = 0;
    for (int i = 1; i < 6; i++)
      bad[h] |= s[i - 1] & ~s[i];
  }
  bool profile() override {
    array<U, 6> s;
    for (int i = 0; i < 6; i++)
      s[i] = mask[i];
    simulate(0, 0, 0, s);
    if (bad[0] & allU[0])
      return false;
    for (auto [b, rows] : group)
      if (!ok(0, 0, rows, b))
        return false;
    return true;
  }
  void run() {
    width = 4;
    auto initial = create(0);
    setup();
    for (int b = 1; b < 127; b++) {
      U a = 0;
      for (int x = 0; x < 127; x++)
        if (!(x & b))
          a |= rows[x];
      group.emplace_back(pc(b), a);
    }
    sort(group.begin(), group.end());
    group.erase(unique(group.begin(), group.end()), group.end());
    // Allow every one of the 12 gates to act as a constant permutation.
    gen(initial, 4, 12, 0, 63, 12);
    cerr << "leaves " << leaves << " causal " << full << " tasks "
         << group.size() << endl;
  }
};
int main() {
  Generate g;
  g.run();
}
