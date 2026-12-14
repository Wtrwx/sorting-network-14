#pragma once
#include "../net.hpp"
#include <bit>
#include <cstring>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>
#include <unordered_map>
#include <unordered_set>
using namespace std;
using Perm = array<int, 7>;  // pi: left label to right label
using Matrix = array<U, 64>; // for each right row, a mask of possible left rows
using ID = unsigned;
using Game = array<ID, 64>;
using Node = array<ID, 3>;
const Net tree = {{0, 1}, {2, 3}, {4, 5}, {0, 2}, {4, 6}, {0, 4}};
int row[128];
U ordinary = 0;
int pc(U x) { return __builtin_popcountll(x); }
int lo(U x) { return __builtin_ctzll(x); }
U bit(int i) { return U(1) << i; }
#define FORBITS(var, mask)                                                     \
  for (U var##m_ = (mask), var = 0; var##m_ && ((var = lo(var##m_)), true);    \
       var##m_ &= var##m_ - 1)
struct Hash {
  template <class T> size_t operator()(const T &s) const {
    U h = 643;
    for (auto x : s)
      h = (h ^ x) * 0x9e3779b97f4a7c15ULL;
    return h ^ (h >> 27);
  }
};
int permute(int x, const Perm &p) {
  int r = 0;
  FORBITS(i, x) r |= 1 << p[i];
  return r;
}
struct Pairings {
  vector<Matrix> reach;
  vector<Perm> perm;
  vector<int> freq, index;
  vector<Perm> full;
  Pairings() {
    for (int a = 0; a < 127; a++) {
      int x = a;
      for (auto [i, j] : tree)
        x = applygate(x, i, j);
      row[a] = x >> 1;
      ordinary |= bit(row[a]);
    }
    Perm p = {0, 1, 2, 3, 4, 5, 6};
    U groups[128] = {};
    for (int a = 0; a < 127; a++)
      for (int b = 0; b < 127; b++)
        if (!(a & b))
          groups[b] |= bit(row[a]);
    unordered_map<Matrix, int, Hash> table;
    do {
      Matrix M = {};
      for (int b = 0; b < 127; b++)
        M[row[permute(b, p)]] |= groups[b];
      auto [it, fresh] = table.try_emplace(M, reach.size());
      if (fresh) {
        reach.push_back(M);
        perm.push_back(p);
        freq.push_back(0);
      }
      freq[it->second]++;
      index.push_back(it->second);
      full.push_back(p);
    } while (next_permutation(p.begin(), p.end()));
    cerr << "perms " << index.size() << " rows " << pc(ordinary) << endl;
    assert(index.size() == 5040 && pc(ordinary) == 38 && reach.size() == 120);
  }
};
// Each right row requires a continuation. ID 0: no row, 1: impossible,
// 2: sort with all remaining ports passing through, i.e. no cancellations.
// A node stores children for (no mark, mark retained, mark cancelled).
struct Algebra {
  vector<Node> node = {Node{0, 0, 0}, Node{1, 1, 1}, Node{2, 2, 0}};
  unordered_map<Node, ID, Hash> code;
  unordered_map<U, ID> merged;
  Algebra() {
    for (int i = 0; i < 3; i++)
      code[node[i]] = i;
  }
  ID make(ID x, ID y, ID z) {
    if (y == 1 || z == 1)
      y = z = 1;
    if (x == 1 && y == 1)
      return 1;
    Node a = {x, y, z};
    auto [it, fresh] = code.try_emplace(a, node.size());
    if (fresh)
      node.push_back(a);
    return it->second;
  }
  ID meet(ID a, ID b) {
    if (!a || a == b)
      return b;
    if (!b)
      return a;
    if (a == 1 || b == 1)
      return 1;
    if (a > b)
      swap(a, b);
    U key = U(a) << 32 | b;
    auto it = merged.find(key);
    if (it != merged.end())
      return it->second;
    auto A = node[a], B = node[b];
    ID x = meet(A[0], B[0]), y = meet(A[1], B[1]), z = meet(A[2], B[2]);
    ID ans = make(x, y, z);
    merged.emplace(key, ans);
    return ans;
  }
};
struct Left {
  Algebra &al;
  ID need[7][64] = {};

  int next[5][64] = {}, port[4] = {};
  Node children(int k, int x, int b) {
    int u = port[k], a = next[k][x], w = (a >> u) & 1;
    ID z = rec(k + 1, a, b);
    if (!w)
      return {z, z, 0};
    return {z, 0, rec(k + 1, a ^ (1 << u), b - 1)};
  }
  ID memo[5][64][7] = {};
  ID rec(int k, int x, int b) {
    ID &a = memo[k][x][b];
    if (a)
      return a;
    if (k == 4) {
      int y = next[k][x];
      return a = ((y && b) || y != goal(6, y)) ? 1 : 2;
    }
    if (!b) {
      int y = x;
      for (int i = k; i <= 4; i++)
        y = next[i][y];
      return a = y == goal(6, y) ? 2 : 1;
    }
    Node n = children(k, x, b);
    return a = al.make(n[0], n[1], n[2]);
  }
  Left(Algebra &al, const Net &P) : al(al) {
    for (int k = 0; k <= 4; k++)
      iota(next[k], next[k] + 64, 0);
    int k = 0;
    for (auto [i, j] : P) {
      if (j < 0) {
        assert(k < 4);
        port[k++] = i;
      } else
        for (int &x : next[k])
          x = applygate(x, i, j);
    }
    assert(k == 4);
    FORBITS(x, ordinary)
    for (int b = 0; b <= min(6, 7 - pc(x)); b++) need[b][x] = rec(0, x, b);
  }
  bool game(const Matrix &M, Game &g) {
    FORBITS(y, ordinary) {
      ID a = 0;
      FORBITS(x, M[y]) {
        a = al.meet(a, need[pc(y)][x]);
        if (a == 1)
          return false;
      }
      g[y] = a;
    }
    return true;
  }
};
using Codes = array<ID, 7 * 64>;
Codes raw(Left &p) {
  Codes res = {};
  for (int i = 0; i < 7; i++)
    copy(p.need[i], p.need[i] + 64, res.data() + i * 64);
  return res;
}
