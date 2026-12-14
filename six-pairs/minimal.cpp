#include "../small-sorters/cost.hpp"
struct Eight : Rec {
  long long tries = 0, pass = 0;
  void walk(V s, int left, int ban) {
    if (value(s, 6) > left)
      return;
    tries++;
    if (!left) {
      assert(s == sorted[6]);
      cout << repr(v) << "\n";
      pass++;
      return;
    }
    int id = 0;
    for (int i = 0; i < 6; i++)
      for (int j = i + 1; j < 6; j++, id++) {
        if (ban >> id & 1)
          continue;
        V z = child(s, i, j);
        if (value(z, 6) > left - 1)
          continue;
        int h = 0, k = ban;
        for (int a = 0; a < 6; a++)
          for (int b = a + 1; b < 6; b++, h++)
            if (a == i || a == j || b == i || b == j)
              k &= ~(1 << h);
        v.emplace_back(i + 1, j + 1);
        walk(z, left - 1, k);
        v.pop_back();
        ban |= 1 << id;
      }
  }
  void generate(int alt) {
    v = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {4, 6}, {0, 4}};
    if (alt)
      v.insert(v.end(), {{1, 5}, {3, 7}, {5, 7}});
    else
      v.insert(v.end(), {{1, 3}, {5, 7}, {3, 7}});
    V s = 0;
    for (int i = 0; i < 256; i++) {
      int y = i;
      for (auto [a, b] : v)
        y = applygate(y, a, b);
      s |= V(1) << ((y >> 1) & 63);
    }
    tries = pass = 0;
    walk(s, 9, 0);
    cerr << "matching " << alt << " suffix " << value(s, 6) << " visits "
         << tries << " words " << pass << endl;
  }
};
int main() {
  auto u = new Eight;
  u->generate(0);
  u->generate(1);
}
