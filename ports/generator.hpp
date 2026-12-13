#pragma once
#include "feasibility.hpp"
struct Gen : Possible {
  long long visits[4] = {}, leaves = 0, solved = 0;
  int cancel[15];
  Net path, pre;
  Gen() {
    int k = 0;
    for (int a = 0; a < 6; a++)
      for (int b = a + 1; b < 6; b++) {
        int h = 0;
        cancel[k] = 0;
        for (int i = 0; i < 6; i++)
          for (int j = i + 1; j < 6; j++, h++)
            if (i == a || j == a || i == b || j == b)
              cancel[k] |= 1 << h;
        k++;
      }
  }
  void all(Job s, int z, int left, int ban, int can) {
    if (!check(s, z, left))
      return;
    visits[z]++;
    if (!z && can == 63)
      leaves++;
    if (!z && value(s.f, 6) == 0) {
      assert(left == 0);
      solved++;
      if (pre.empty())
        cout << repr(path) << "\n";
      else {
        Net w = pre;
        for (auto [a, b] : path)
          w.emplace_back(a + 1, b < 0 ? -1 : b + 1);
        cout << repr(w) << "\n";
      }
      return;
    }
    int g = 1 << z;
    U must = s.h & layer[z], joint = s.f | s.h;
    for (int k = 1; k < g; k++) {
      joint |= s.e[k] | s.d[k];
      if (k & 1)
        must |= s.e[k];
    }
    must |= s.d[1];
    if (z)
      for (int i = 0; i < 6; i++)
        if ((can >> i & 1) && !(must & ~mask[i])) {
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
          int sub = ban, k = 0;
          for (int a = 0; a < 6; a++)
            for (int b = a + 1; b < 6; b++, k++)
              if (a == i || b == i)
                sub &= ~(1 << k);
          path.emplace_back(i, -1);
          all(q, z - 1, left, sub, 63);
          path.pop_back();
        }
    if (!left)
      return;
    int l = 0;
    for (int i = 0; i < 6; i++)
      for (int j = i + 1; j < 6; j++, l++) {
        if (ban >> l & 1)
          continue;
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
        path.emplace_back(i, j);
        all(q, z, left - 1, ban & ~cancel[l], (1 << i) | (1 << j));
        path.pop_back();
        ban |= 1 << l;
      }
  }
  void report() {
    cerr << "visits ";
    for (auto x : visits)
      cerr << x << " ";
    cerr << "final port " << leaves << " solved " << solved << endl;
  }
};
