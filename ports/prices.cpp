#include "../net.hpp"
#include <map>
// Each lane is a set A of unit tokens. The offer mask is read on the run
// with no reset. For each possible mask of the other side's singleton,
// execute its first common reset and check the entire remaining row.
using V = __uint128_t;
const Net top = {{0, 1}, {2, 3}, {4, 5}, {0, 2}, {4, 6}, {0, 4}};
struct Valuation {
  V input[7] = {}, nonempty = ~(V(1) | (V(1) << 127));
  Valuation() {
    for (int i = 0; i < 7; i++)
      for (int x = 0; x < 128; x++)
        if ((x >> i) & 1)
          input[i] |= V(1) << x;
  }
  int gap(const Net &v, const int *cost) {
    int price[7], offer[7] = {};
    fill(price, price + 7, 1000000);
    for (int m = 0; m < 8; m++) {
      V y[7];
      copy(input, input + 7, y);
      int time = 0;
      V done = 0;
      for (auto [i, j] : v) {
        if (j < 0) {
          if (!m)
            for (int k = 0; k < 7; k++)
              if (y[i] >> (1 << k) & 1)
                offer[k] |= 1 << time;
          if ((m >> time) & 1) {
            V trigger = y[i] & ~done;
            y[i] ^= trigger;
            done |= trigger;
          }
          time++;
        } else {
          V a = y[i];
          y[i] &= y[j];
          y[j] |= a;
        }
      }
      assert(time == 3);
      V sorted = ~V(0);
      for (int k = 1; k < 7; k++)
        sorted &= ~(y[k - 1] & ~y[k]);
      if (!m) {
        assert(!~sorted);
        continue;
      }
      V failures = nonempty & ~(done & sorted);
      for (int i = 0; i < 7; i++)
        if (!(failures & ~input[i]))
          price[i] = min(price[i], cost[m]);
    }
    int gap = 0;
    for (int i = 0; i < 7; i++) {
      if (price[i] == 1000000)
        return 1000000;
      gap += price[i] - cost[offer[i]];
    }
    return gap;
  }
};
int main(int argc, char **argv) {
  string l;
  Valuation t;
  int cost[8] = {};
  int w[3] = {120, 101, 100};
  if (argc == 4)
    for (int i = 0; i < 3; i++)
      w[i] = atoi(argv[i + 1]);
  for (int m = 1; m < 8; m++)
    for (int i = 0; i < 3; i++)
      if (m >> i & 1)
        cost[m] += w[i];
  int n = 0, bad = 0;
  map<int, int> hist;
  while (getline(cin, l)) {
    Net v = parse(l);
    if (v.size() == 17) {
      Net t = top;
      for (auto [a, b] : v)
        t.emplace_back(a + 1, b == -1 ? -1 : b + 1);
      v = t;
    }
    assert(v.size() == 23);
    n++;
    int gap = t.gap(v, cost);
    if (gap == 1000000) {
      bad++;
      continue;
    }
    hist[gap]++;
    if (gap <= 0)
      cout << repr(v) << "\n";
  }
  cerr << "traces " << n << " impossible " << bad << " finite " << n - bad
       << " weights ";
  for (int x : w)
    cerr << x << " ";
  if (!hist.empty())
    cerr << "min gap " << hist.begin()->first;
  cerr << endl;
  for (auto [g, f] : hist)
    cerr << g << " " << f << "\n";
  if (argc == 1)
    assert(n == 427229 && hist.begin()->first > 0);
}
