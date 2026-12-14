#ifdef NDEBUG
#error Keep assertions enabled when verifying this proof.
#endif
// Alternative left enumeration. No code shared with the original generator.
// A frontier carries an ordinary sorting set, a singleton witness, and
// four sets with upper limits on the number of remaining marks.
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <set>
#include <unordered_map>
#include <vector>
using namespace std;
using W = uint64_t;
using State = array<W, 6>;
using Wire = pair<int, int>;
W B(int i) { return W(1) << i; }
struct Hasher {
  size_t operator()(const State &a) const {
    W h = 1;
    for (W v : a)
      h = (h + v) * 0x94d049bb133111ebULL + rotl(v, 27);
    return h ^ (h >> 23);
  }
};
struct Check {
  static constexpr int limit[4] = {0, 1, 3, 5};
  State start{};
  W masks[6] = {}, atleast[12] = {};
  unordered_map<State, signed char, Hasher> memo[5];
  unordered_map<W, int> distance;
  vector<Wire> circuit;
  vector<pair<int, W>> opposite;
  long long leaves = 0, good = 0;
  W offer[16], bad[16];
  Check() {
    for (int i = 0; i < 64; i++) {
      for (int j = 0; j < 6; j++)
        if (i >> j & 1)
          masks[j] |= B(i);
      for (int j = 0; j <= popcount(unsigned(i)); j++)
        atleast[j] |= B(i);
    }
    W row[127] = {};
    for (unsigned i = 0; i < 127; i++) {
      int u = (i & 3) != 0, v = (i & 12) != 0, w = (i & 48) != 0;
      int x = u + 2 * ((i & 3) == 3 || (i & 12) == 12) + 4 * v +
              8 * ((i & 15) == 15 || (i & 112) == 112) + 16 * w +
              32 * ((i & 48) == 48 || i >= 64);
      row[i] = B(x);
      start[0] |= B(x);
      if (i) {
        if (!(i & 1))
          start[1] |= B(x);
        start[max(2, popcount(i) - 1)] |= B(x);
      }
    }
    assert(popcount(start[0]) == 38);
    set<pair<int, W>> tasks;
    for (unsigned i = 1; i < 127; i++) {
      W m = 0;
      for (int j = 1; j < 127; j++)
        if (!(i & j))
          m |= row[j];
      tasks.emplace(popcount(i), m);
    }
    opposite.assign(tasks.begin(), tasks.end());
  }
  W gate(W a, int i, int j) {
    W b = a & masks[i] & ~masks[j];
    return (a ^ b) | (b << ((1 << j) - (1 << i)));
  }
  int sortcost(W a) {
    if (auto it = distance.find(a); it != distance.end())
      return it->second;
    int z = 16;
    for (int i = 0; i < 6; i++)
      for (int j = i + 1; j < 6; j++)
        if ((a & masks[i] & ~masks[j]) && (a & masks[j] & ~masks[i]))
          z = min(z, 1 + sortcost(gate(a, i, j)));
    return distance[a] = (z == 16 ? 0 : z);
  }
  // Canonicalize by counts, with a different priority ordering from round 3.
  void rename(State &s) {
    W counts[6] = {};
    for (int h : {0, 2, 3, 4, 5, 1})
      for (int i = 0; i < 6; i++)
        counts[i] = counts[i] * 67 + popcount(s[h] & masks[i]);
    for (int i = 0; i < 5; i++) {
      int j = min_element(counts + i, counts + 6) - counts;
      if (i == j)
        continue;
      swap(counts[i], counts[j]);
      int delta = (1 << j) - (1 << i);
      for (W &v : s) {
        W x = v & masks[i] & ~masks[j], y = v & masks[j] & ~masks[i];
        v ^= x | y;
        v |= (x << delta) | (y >> delta);
      }
    }
  }
  State change(State s, int i, int j) {
    if (j >= 0) {
      for (auto &v : s)
        v = gate(v, i, j);
      return s;
    }
    if (j == -1) {
      W h = s[1] & masks[i];
      s[0] |= h >> (1 << i);
      s[1] ^= h;
    }
    for (int k = 2; k < 6; k++) {
      W h = s[k] & masks[i];
      s[k] = (s[k] ^ h) | (h >> (1 << i));
    }
    return s;
  }
  W required(const State &s, int z) {
    W need = z == 1 ? s[1] : 0;
    for (int k = 2; k < 6; k++)
      need |= s[k] & atleast[limit[k - 2] + z];
    return need;
  }
  bool viable(State s, int z, int d) {
    for (int k = 0; k < 4; k++)
      if (s[k + 2] & atleast[limit[k] + z + 1])
        return false;
    if (!z) {
      if (s[1])
        return false;
      for (int k = 0; k < 4; k++)
        s[0] |= s[k + 2] & atleast[limit[k]];
      return sortcost(s[0]) <= d;
    }
    if (sortcost(s[0]) > d)
      return false;
    rename(s);
    // A successful subprogram must never be used to reject a query.
    auto [it, newkey] = memo[z].try_emplace(s, d);
    if (!newkey) {
      if (it->second < 0)
        return true;
      if (it->second >= d)
        return false;
      it->second = d;
    }
    auto flag = &it->second;
    W need = required(s, z);
    for (int i = 0; i < 6; i++)
      if (!(need & ~masks[i])) {
        if (viable(change(s, i, -1), z - 1, d) ||
            ((s[1] & masks[i]) && viable(change(s, i, -2), z - 1, d))) {
          *flag = -1;
          return true;
        }
      }
    if (!d)
      return false;
    W all = 0;
    for (W x : s)
      all |= x;
    for (int j = 5; j >= 0; j--)
      for (int i = 0; i < j; i++)
        if ((all & masks[i] & ~masks[j]) && (all & masks[j] & ~masks[i]))
          if (viable(change(s, i, j), z, d - 1)) {
            *flag = -1;
            return true;
          }
    return false;
  }
  bool possible(W A, int b, int t = 0, int m = 0) {
    if (!A)
      return true;
    if (t == 4)
      return !(bad[m] & A) && (!b || !(A & atleast[popcount(unsigned(m)) + 1]));
    if (possible(A, b, t + 1, m))
      return true;
    W h = A & offer[m + (1 << t)];
    return b && h && possible(h, b - 1, t + 1, m + (1 << t)) &&
           possible(A ^ h, b, t + 1, m);
  }
  void evaluate(int at, int t, int h, State a) {
    for (; at < circuit.size(); at++) {
      auto [i, j] = circuit[at];
      if (j < 0) {
        offer[h + (1 << t)] = a[i];
        evaluate(at + 1, t + 1, h, a);
        a[i] = 0;
        evaluate(at + 1, t + 1, h + (1 << t), a);
        return;
      }
      W x = a[j];
      a[j] |= a[i];
      a[i] &= x;
    }
    assert(t == 4);
    bad[h] = 0;
    for (int i = 0; i < 5; i++)
      bad[h] |= a[i] & ~a[i + 1];
  }
  void emit() {
    leaves++;
    State a;
    copy(masks, masks + 6, a.begin());
    evaluate(0, 0, 0, a);
    if (start[0] & bad[0])
      return;
    for (auto [b, z] : opposite)
      if (!possible(z, b))
        return;
    good++;
    cout << "[";
    int n = 0;
    for (auto [i, j] : circuit)
      cout << (n++ ? "," : "") << "(" << i << "," << j << ")";
    cout << "]\n";
  }
  // Check the commutation condition against the actual word, rather
  // than using the ban-mask recurrence in the original search.
  bool lex(int i, int j) {
    for (auto it = circuit.rbegin(); it != circuit.rend(); it++) {
      auto [a, b] = *it;
      if (i == a || i == b || j == a || j == b)
        return true;
      if (j < 0 || (b >= 0 && Wire(a, b) > Wire(i, j)))
        return false;
    }
    return true;
  }
  void enumerate(State s, int z, int d) {
    if (!viable(s, z, d))
      return;
    if (!d && !z) {
      emit();
      return;
    }
    W need = required(s, z);
    if (z)
      for (int i = 0; i < 6; i++)
        if (!(need & ~masks[i]) && lex(i, -1)) {
          circuit.emplace_back(i, -1);
          enumerate(change(s, i, -1), z - 1, d);
          if (s[1] & masks[i])
            enumerate(change(s, i, -2), z - 1, d);
          circuit.pop_back();
        }
    if (d)
      for (int i = 0; i < 6; i++)
        for (int j = i + 1; j < 6; j++)
          if (lex(i, j)) {
            circuit.emplace_back(i, j);
            enumerate(change(s, i, j), z, d - 1);
            circuit.pop_back();
          }
  }
};
int main() {
  Check c;
  c.enumerate(c.start, 4, 12);
  assert(c.leaves == 4615136 && c.good == 173225);
  cerr << "leaves " << c.leaves << " causal " << c.good << "\n";
}
