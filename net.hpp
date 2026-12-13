#pragma once
#include <array>
#include <vector>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <iostream>
#include <string>
#include <cstdint>
#include <cstdlib>
#include <numeric>
#include <chrono>
#include <cassert>
using namespace std;
using Gate = pair<int, int>;
using Net = vector<Gate>;
inline Net parse(const string &s) {
  Net r;
  for (const char *p = s.c_str(); *p; p++)
    if (*p == '(') {
      int i, j;
      if (sscanf(p, "( %d , %d", &i, &j) == 2)
        r.emplace_back(i, j);
    }
  return r;
}
inline Net readfile(const char *f) {
  ifstream in(f);
  ostringstream os;
  os << in.rdbuf();
  Net r = parse(os.str());
  if (!r.size()) {
    cerr << "no pairs in " << f << endl;
    exit(1);
  }
  return r;
}
inline string repr(const Net &net) {
  ostringstream out;
  out << "[";
  int k = 0;
  for (auto [a, b] : net) {
    if (k++)
      out << ",";
    out << "(" << a << "," << b << ")";
  }
  out << "]";
  return out.str();
}
inline Net dual(Net r, int n) {
  for (auto &[a, b] : r) {
    int c = n - 1 - b;
    b = n - 1 - a;
    a = c;
  }
  return r;
}
inline int applygate(int x, int a, int b) {
  return (x >> a & 1) && !(x >> b & 1) ? x ^ ((1 << a) | (1 << b)) : x;
}
inline int goal(int n, int x) { return (1 << n) - (1 << (n - __builtin_popcount(x))); }
inline int verify(const Net &v, int n) {
  int err = 0;
  for (auto [a, b] : v)
    assert(0 <= a && a < b && b < n);
  for (int x = 0; x < (1 << n); x++) {
    int y = x;
    for (auto [a, b] : v)
      y = applygate(y, a, b);
    err += y != goal(n, x);
  }
  return err;
}
using U = uint64_t;
struct Rng {
  U x;
  explicit Rng(U s = 21) : x(s) {}
  U operator()() {
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    return x * 2685821657736338717ULL;
  }
  int operator()(int m) { return ((operator()() >> 32) * (uint32_t)m) >> 32; }
  double real() { return (operator()() >> 11) * 0x1.0p-53; }
};
