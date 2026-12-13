#define MINOR_NO_MAIN
#include "minors.cpp"
#include <set>
Net restrict_low(Net v, int n, int x) {
  Net w;
  int m = 0, id[N];
  for (int i = 0; i < n; i++)
    id[i] = x >> i & 1 ? m++ : -1;
  for (auto [a, b] : v) {
    int &l = id[a], &r = id[b];
    if (l < 0)
      swap(l, r);
    else if (r >= 0) {
      if (l > r)
        swap(l, r);
      w.push_back({l, r});
    }
  }
  return w;
}
int transversal(Net v, int n) {
  int busy = 0, live = (1 << n) - 1;
  for (auto [a, b] : v) {
    int m = (1 << a) | (1 << b);
    if (!(m & busy))
      live -= 1 << b;
    busy |= m;
  }
  return live;
}
int main(int argc, char **argv) {
  if (argc != 4) return 1;
  int n = atoi(argv[1]);
  auto o = new Obstruction;
  int width = atoi(argv[2]), d = atoi(argv[3]);
  int nr = 0;
  map<array<int, 4>, int> count, summary;
  map<Net, int> seen;
  map<int, int> label;
  map<Net, int> archive;
  string line;
  vector<int> order;
  for (int x = 1; x < 1 << n; x++)
    if (pc(x) == width)
      order.push_back(x);
  while (getline(cin, line)) {
    Net v = parse(line);
    assert(v.size() == 45);
    for (int step = 0; step < 2; step++, v = dual(v, n)) {
      int trans = transversal(v, n), x = 0;
      if (pc(trans) == width) {
        auto u = restrict_low(v, n, trans);
        o->init(u, width);
        int e = o->label(o->full);
        count[{step, pc(trans), int(u.size()), e}]++;
        if (e >= d)
          x = trans;
      } else
        count[{step, pc(trans), 0, 0}]++;
      if (!x) {
        o->init(v, n);
        for (int y : order)
          if (o->label(y) >= d) {
            x = y;
            break;
          }
      }
      if (!x) {
        cerr << "miss " << line << "\n";
        continue;
      }
      Net w = restrict_low(v, n, x);
      o->init(w, width);
      int e = o->label(o->full);
      assert(e >= d);
      summary[{step, x, int(w.size()), e}]++;
      archive[w]++;
      nr++;
    }
  }
  cerr << "witnesses " << nr << " exact words " << archive.size() << "\n";
  for (auto [z, f] : count)
    cerr << "trans " << z[0] << " " << z[1] << " " << z[2] << " " << z[3]
         << " count " << f << "\n";
  map<int, int> firstsize, mask;
  for (auto [z, f] : summary)
    firstsize[z[2]] += f, mask[z[1]] += f;
  for (auto [i, f] : firstsize)
    cerr << "minor cost " << i << " count " << f << "\n";
  for (auto [i, f] : mask)
    cerr << "chosen " << i << " count " << f << "\n";
  for (auto [w, m] : archive)
    cout << m << " " << repr(w) << "\n";
}
