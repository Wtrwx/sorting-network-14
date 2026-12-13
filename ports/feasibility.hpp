#pragma once
#include "state.hpp"
// D[mask] must lose one token at its first offered nonempty port.
// E[mask] loses exactly |mask|. h is forced removal on all pulses
// from rows of weight <=4, including the critical triple and quadruple.
struct Job {
  U f = 0, h = 0, e[8] = {}, d[8] = {};
  bool operator==(const Job &x) const {
    return memcmp(this, &x, sizeof(x)) == 0;
  }
};
struct HJ {
  size_t operator()(const Job &s) const {
    U h = s.f * 0xd6e8feb86659fd93ULL + s.h;
    for (int i = 1; i < 8; i++)
      h = (h * 0x9e3779b97f4a7c15ULL + s.e[i]) * 0xbf58476d1ce4e5b9ULL + s.d[i];
    return h ^ (h >> 21);
  }
};
struct Possible : DP {
  unordered_map<Job, signed char, HJ> mm[4];
  U pos[7] = {};
  V mk(int i) { return mask[i]; }
  int focus = 0;
  void startup() {
    start(6);
    for (int i = 0; i < 7; i++)
      for (int a = 1; a < 127; a++)
        if (!(a >> i & 1))
          pos[i] |= rows[a];
  }
  U turn(U y, int a, int b) {
    U u = y & mask[a] & ~mask[b], v = y & mask[b] & ~mask[a];
    int d = (1 << b) - (1 << a);
    return (y ^ u ^ v) | (u << d) | (v >> d);
  }
  void normal(Job &s, int g, int *per) {
    U c[6];
    for (int i = 0; i < n; i++)
      c[i] = pc(s.f & mask[i]) * 100 + pc(s.h & mask[i]);
    for (int k = 1; k < g; k++)
      if (s.e[k] | s.d[k])
        for (int i = 0; i < n; i++)
          c[i] = (c[i] * 67 + pc(s.e[k] & mask[i])) * 67 + pc(s.d[k] & mask[i]);
    for (int i = 1; i < n; i++)
      for (int j = i; j && c[j] < c[j - 1]; j--) {
        swap(per[j - 1], per[j]);
        swap(c[j - 1], c[j]);
        s.f = turn(s.f, j - 1, j);
        s.h = turn(s.h, j - 1, j);
        for (int k = 1; k < g; k++) {
          if (s.e[k])
            s.e[k] = turn(s.e[k], j - 1, j);
          if (s.d[k])
            s.d[k] = turn(s.d[k], j - 1, j);
        }
      }
  }
  U layer[7] = {};
  long long final = 0;
  Net solution;
  bool check(Job s, int z, int left) {
    if (value(s.f, 6) > left)
      return false;
    if (!z)
      return true;
    int g = 1 << z;
    int per[6] = {0, 1, 2, 3, 4, 5};
    normal(s, g, per);
    auto [it, fresh] = mm[z].try_emplace(s, left);
    if (!fresh) {
      if (it->second < 0 && left >= -1 - it->second)
        return true;
      if (it->second >= left)
        return false;
      it->second = left;
    }
    signed char *flag = &it->second;
    nodes[z]++;
    U must = s.h & layer[z], joint = s.f | s.h;
    for (int k = 1; k < g; k++) {
      joint |= s.e[k] | s.d[k];
      if (k & 1)
        must |= s.e[k];
    }
    must |= s.d[1];
    for (int i = 0; i < 6; i++)
      if (!(must & ~mask[i])) {
        Job q;
        q.f = s.f;
        auto drop = [&](U f) {
          return (f & ~mask[i]) | ((f & mask[i]) >> (1 << i));
        };
        q.h = drop(s.h);
        if (z == 1)
          q.f |= q.h, q.h = 0;
        for (int k = 1; k < g; k++) {
          if (s.e[k]) {
            auto y = k & 1 ? drop(s.e[k]) : s.e[k];
            if (k == 1)
              q.f |= y;
            else
              q.e[k >> 1] |= y;
          }
          if (s.d[k]) {
            if (k & 1) {
              q.f |= (s.d[k] & mask[i]) >> (1 << i);
              if (k != 1)
                q.d[k >> 1] |= s.d[k] & ~mask[i];
            } else
              q.d[k >> 1] |= s.d[k];
          }
        }
        if (check(q, z - 1, left)) {
          *flag = -left - 1;
          return true;
        }
      }
    if (!left)
      return false;
    for (int i = 0; i < 6; i++)
      for (int j = i + 1; j < 6; j++) {
        if (!(joint & mask[i] & ~mask[j]) || !(joint & mask[j] & ~mask[i]))
          continue;
        Job q;
        q.f = child(s.f, i, j);
        q.h = child(s.h, i, j);
        for (int k = 1; k < g; k++) {
          if (s.d[k])
            q.d[k] = child(s.d[k], i, j);
          if (s.e[k])
            q.e[k] = child(s.e[k], i, j);
        }
        if (check(q, z, left - 1)) {
          *flag = -left - 1;
          return true;
        }
      }
    return false;
  }
  Possible() {
    startup();
    for (int i = 0; i < 7; i++)
      for (int j = 0; j < 64; j++)
        if (pc(j) >= i)
          layer[i] |= 1ULL << j;
  }
  Job make() {
    Job j;
    j.f = allU[0];
    j.h = allU[3];
    return j;
  }
  void show() {
    for (int i = 1; i < 4; i++)
      cerr << nodes[i] << " ";
    cerr << endl;
  }
};
