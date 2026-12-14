#define GREEDY_NO_MAIN
#include "greedy.cpp"
#include <set>
// Four contacts. A single 64-bit integer represents an arbitrary subset of the
// 37 states.
struct Oracle : Open {
  U group[128] = {}, target[8][16] = {}, offer[4][16] = {};
  int single[7], maskone[7];
  int y0[128];
  void prepare() {
    create(0);
    for (int b = 0; b < 128; b++)
      for (int a = 1; a < 127; a++)
        if (!(a & b))
          group[b] |= rows[a];
    for (int a = 0; a < 127; a++)
      y0[a] = first(rows[a]);
  }
  // For each opponent's input b it may choose to offer an erasure based
  // only on which previous exchanges have actually taken place.
  bool can(int t, int x, int b, U A) {
    if (!A)
      return true;
    if (t == 4)
      return !(A & ~target[b][x]);
    if (can(t + 1, x, b, A))
      return true;
    if (pc(x) >= b)
      return false;
    U w = offer[t][x] & A;
    return w && can(t + 1, x + (1 << t), b, w) && can(t + 1, x, b, A ^ w);
  }
  bool test(Net v) {
    for (int x = 0; x < 16; x++) {
      U s[6];
      for (int i = 0; i < 6; i++)
        s[i] = mask[i];
      U hit = allU[0];
      int t = 0;
      for (auto [a, b] : v)
        if (b >= 0) {
          U u = s[a];
          s[a] &= s[b];
          s[b] |= u;
        } else {
          offer[t][x & ((1 << t) - 1)] = s[a];
          if (x >> t & 1) {
            hit &= s[a];
            s[a] = 0;
          }
          t++;
        }
      assert(t == 4);
      for (int i = 1; i < 6; i++)
        hit &= ~(s[i - 1] & ~s[i]);
      for (int b = 1; b <= 6; b++) {
        int k = pc(x);
        target[b][x] = hit & (k > b ? 0 : k == b ? ~level[k] : ht[k]);
      }
    }
    for (int i = 0; i < 7; i++) {
      single[i] = 0;
      maskone[i] = 0;
      for (int t = 0; t < 4; t++)
        if (offer[t][0] & rows[1 << i])
          single[i] |= 1 << t;
      for (int m = 1; m < 16; m++) {
        U x = group[1 << i];
        bool ok = true;
        for (int t = 0; t < 4 && ok; t++)
          if (m >> t & 1) {
            U w = x & offer[t][0];
            ok = !(w & ~target[1][1 << t]);
            x ^= w;
          }
        if (ok && !x)
          maskone[i] |= 1 << m;
      }
      if (!maskone[i])
        return false;
    }
    for (int b = 1; b < 127; b++)
      if (pc(b) > 1 && !can(0, 0, pc(b), group[b]))
        return false;
    return true;
  }
};
#ifndef CONTROL_NO_MAIN
int main() {
  auto a = new Oracle;
  a->prepare();
  string s;
  int n = 0, pass = 0;
  map<array<int, 7>, int> offreply, requests;
  map<array<int, 7>, int> summary;
  set<array<int, 14>> census;
  while (getline(cin, s)) {
    auto v = parse(s);
    n++;
    if (!a->test(v))
      continue;
    pass++;
    array<int, 7> x, y, r;
    array<int, 14> z;
    for (int i = 0; i < 7; i++) {
      x[i] = z[i] = a->single[i];
      y[i] = z[i + 7] = a->maskone[i];
      r[i] = 8;
      for (int j = 1; j < 16; j++)
        if ((y[i] >> j) & 1)
          r[i] = min(r[i], pc(j));
    }
    summary[r]++;
    offreply[x]++;
    requests[y]++;
    census.insert(z);
    cout << s << "\n";
  }
  cerr << "programs " << n << " causal " << pass << " families "
       << census.size() << " offers " << offreply.size() << " answers "
       << requests.size() << endl;
  for (auto [k, f] : summary) {
    for (int e : k)
      cerr << e;
    cerr << " " << f << endl;
  }
}
#endif
