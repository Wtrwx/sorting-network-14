#define GREEDY_NO_MAIN
#include "greedy.cpp"
struct Stream : Open {
  int width, allowIdle, stopAt;
  int cancel[15] = {};
  long long count[10] = {}, leaves = 0, actual = 0, full = 0;
  U rowG[7] = {};
  void setup() {
    int l = 0;
    for (int i = 0; i < 6; i++)
      for (int j = i + 1; j < 6; j++, l++) {
        int w = 0;
        for (int x = 0; x < 6; x++)
          for (int y = x + 1; y < 6; y++, w++)
            if (x == i || x == j || y == i || y == j)
              cancel[l] |= 1 << w;
      }
    for (int a = 1; a < 127; a++)
      for (int i = 0; i < 7; i++)
        if (!(a >> i & 1))
          rowG[i] |= rows[a];
  }
  // Every b-disjoint opposite input requires some valid b-erasure schedule.
  // For a singleton the same offer pattern must work across its full subcube.
  virtual bool profile() {
    U legal[8] = {};
    int possible = 0;
    for (int m = 1; m < (1 << width); m++) {
      U col[6] = {}, hit[8] = {};
      for (int i = 0; i < 6; i++)
        col[i] = mask[i];
      hit[0] = allU[0];
      int a = 0;
      for (auto [i, j] : path) {
        if (j >= 0) {
          U x = col[i];
          col[i] &= col[j];
          col[j] |= x;
        } else if (m >> a++ & 1) {
          for (int k = a; k > 0; k--)
            hit[k] = (hit[k] & ~col[i]) | (hit[k - 1] & col[i]);
          hit[0] &= ~col[i];
          col[i] = 0;
        }
      }
      U g = ~0ULL;
      for (int i = 1; i < 6; i++)
        g &= ~(col[i - 1] & ~col[i]);
      for (int i = 1; i <= 3; i++)
        legal[i] |= g & hit[i];
      for (int i = 0; i < 6; i++)
        col[i] = mask[i];
      U fired = 0;
      a = 0;
      for (auto [i, j] : path) {
        if (j >= 0) {
          U x = col[i];
          col[i] &= col[j];
          col[j] |= x;
        } else if (m >> a++ & 1) {
          U fresh = col[i] & ~fired;
          col[i] ^= fresh;
          fired |= fresh;
        }
      }
      for (int i = 1; i < 6; i++)
        fired &= ~(col[i - 1] & ~col[i]);
      for (int i = 0; i < 7; i++)
        if (!(rowG[i] & ~fired))
          possible |= 1 << i;
    }
    if (possible != 127)
      return false;
    actual++;
    for (int i = 1; i <= 3; i++)
      if (allU[0] & ~level[i] & level[8 - i] & ~legal[i])
        return false;
    return true;
  }
  void gen(Task s, int z, int L, int ban, int movable, int idle) {
    if (!check(s, z, L))
      return;
    count[z]++;
    if (!z) {
      endstep(s);
      if (!L) {
        leaves++;
        if (profile()) {
          full++;
          if (!getenv("STATS"))
            cout << repr(path) << "\n";
        }
        return;
      }
    }
    U must = (z == 1 ? s.w : 0);
    for (int t = 0; t < 4; t++)
      if (bound[t] + z <= 6)
        must |= s.g[t] & ht[bound[t] + z];
    if (z)
      for (int i = 0; i < 6; i++)
        if ((movable >> i & 1) && !(must & ~mask[i])) {
          int h = 0, sub = ban;
          for (int a = 0; a < 6; a++)
            for (int b = a + 1; b < 6; b++, h++)
              if (a == i || b == i)
                sub &= ~(1 << h);
          path.emplace_back(i, -1);
          for (int d = 1; d >= 0; d--) {
            if (!d && (!(s.w & mask[i]) || z == 1))
              continue;
            gen(next(s, i, d), z - 1, L, sub, 63, idle);
          }
          path.pop_back();
        }
    if (!L)
      return;
    U joint = s.f | s.w;
    for (U t : s.g)
      joint |= t;
    int l = 0;
    for (int i = 0; i < 6; i++)
      for (int j = i + 1; j < 6; j++, l++) {
        if (ban >> l & 1)
          continue;
        int pass =
            (!(joint & mask[i] & ~mask[j]) || !(joint & mask[j] & ~mask[i]));
        if (pass > idle)
          continue;
        path.emplace_back(i, j);
        gen(horizontal(s, i, j), z, L - 1, ban & ~cancel[l],
            (1 << i) | (1 << j), idle - pass);
        path.pop_back();
        ban |= 1 << l;
      }
  }
  void stats() {
    cerr << "visits ";
    for (int i = 0; i <= width; i++)
      cerr << count[i] << " ";
    cerr << "leaves " << leaves << " one " << actual << " multiple " << full
         << endl;
    dump();
  }
};
#ifndef STREAM_NO_MAIN
int main(int argc, char **argv) {
  auto a = new Stream;
  int p = atoi(argv[1]);
  a->width = atoi(argv[2]);
  auto s = a->create(0);
  a->setup();
  a->gen(s, a->width, p - 6, 0, 63, p - (a->width == 4 ? 17 : 16));
  a->stats();
}
#endif
