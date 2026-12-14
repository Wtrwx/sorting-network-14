#define SAT_NO_MAIN
#include "saturation.cpp"
// f ordinary / irrevocably sorted, w demands one cancellation when
// opposite carries a singleton, g[k] fires regardless of opposite.
struct Task {
  U f, w, g[4];
  bool operator==(const Task &b) const { return !memcmp(this, &b, sizeof(b)); }
};
struct HG {
  size_t operator()(const Task &q) const {
    U h = q.f * 2587525391U + q.w;
    for (U t : q.g)
      h = h * 0x9e3779b97f4a7c15ULL + t;
    return h ^ (h >> 23);
  }
};
struct Open : DP {
  U level[8] = {}, ht[8] = {}, active[8] = {};
  unordered_map<Task, signed char, HG> mm[8];
  long long states[8] = {};
  Net path;
  int bound[4] = {0, 1, 3, 5};
  Task create(int omit) {
    start(6);
    for (int t = 0; t < 8; t++)
      for (int j = 0; j < 64; j++)
        if (pc(j) < t)
          level[t] |= 1ULL << j;
        else if (pc(j) == t)
          ht[t] |= 1ULL << j;
    Task s = {};
    s.f = allU[0];
    for (int x = 1; x < 127; x++) {
      if (!(x >> omit & 1))
        s.w |= rows[x];
      s.g[max(pc(x) - 3, 0)] |= rows[x];
    }
    return s;
  }
  void canon(Task &s) {
    Bag b;
    b.x[0] = s.f;
    b.x[1] = s.w;
    for (int i = 0; i < 4; i++)
      b.x[i + 2] = s.g[i];
    DP::canon(b, 6);
    s.f = b.x[0];
    s.w = b.x[1];
    for (int i = 0; i < 4; i++)
      s.g[i] = b.x[i + 2];
  }
  void endstep(Task &s) {
    for (int i = 1; i < 4; i++)
      s.f |= s.g[i] & ht[bound[i]];
  }
  Task next(Task s, int i, bool offered) {
    U m = mask[i];
    if (offered) {
      U hit = s.w & m;
      s.w ^= hit;
      s.f |= hit >> (1 << i);
    }
    for (auto &h : s.g)
      h = (h & ~m) | ((h & m) >> (1 << i));
    return s;
  }
  Task horizontal(Task s, int i, int j) {
    s.f = child(s.f, i, j);
    s.w = child(s.w, i, j);
    for (auto &h : s.g)
      h = child(h, i, j);
    return s;
  }
  bool check(Task s, int z, int L) {
    U must = 0;
    for (int i = 0; i < 4; i++)
      if (bound[i] + z < 6) {
        if (s.g[i] & ~level[bound[i] + z + 1])
          return false;
        must |= s.g[i] & ht[bound[i] + z];
      }
    if (!z) {
      if (s.w)
        return false;
      endstep(s);
      return value(s.f, 6) <= L;
    }
    if (value(s.f, 6) > L)
      return false;
    if (z == 1)
      must |= s.w;
    canon(s);
    auto [it, b] = mm[z].try_emplace(s, L);
    if (!b) {
      int h = it->second;
      if (h < 0 && L >= -1 - h)
        return true;
      if (h >= L)
        return false;
      it->second = L;
    }
    auto flag = &it->second;
    states[z]++;
    must = z == 1 ? s.w : 0;
    for (int i = 0; i < 4; i++)
      if (bound[i] + z <= 6)
        must |= s.g[i] & ht[bound[i] + z];
    for (int i = 0; i < 6; i++)
      if (!(must & ~mask[i])) {
        for (int d = 1; d >= 0; d--) {
          if (!d && (!(s.w & mask[i]) || z == 1))
            continue;
          if (check(next(s, i, d), z - 1, L)) {
            *flag = -1 - L;
            return true;
          }
        }
      }
    if (!L)
      return false;
    U joint = s.f | s.w;
    for (U t : s.g)
      joint |= t;
    for (int i = 0; i < 6; i++)
      for (int j = i + 1; j < 6; j++)
        if ((joint & mask[i] & ~mask[j]) && (joint & mask[j] & ~mask[i])) {
          if (check(horizontal(s, i, j), z, L - 1)) {
            *flag = -1 - L;
            return true;
          }
        }
    return false;
  }
  void dump() {
    for (int k = 0; k < 7; k++)
      cerr << states[k] << " ";
    cerr << endl;
  }
};
#ifndef GREEDY_NO_MAIN
int main(int argc, char **argv) {
  auto o = new Open;
  int k = atoi(argv[1]), z = atoi(argv[2]);
  auto s = o->create(0);
  if (argc > 3)
    s.w = 0;
  bool ok = o->check(s, z, k - 6);
  cerr << "size " << k << " slots " << z << " feasible " << ok << " ";
  o->dump();
}
#endif
