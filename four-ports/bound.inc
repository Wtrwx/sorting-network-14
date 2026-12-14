// On ordinary runs with no erasures, the ports in "required" must be live.
// Compute forced bits on this path. A missing branch denotes no constraint.
vector<int> reqCache = {0, 15, 0};
int required(ID h) {
  if (h < reqCache.size() && reqCache[h] >= 0)
    return reqCache[h];
  if (h >= reqCache.size())
    reqCache.resize(h + 1, -1);
  auto [x, y, z] = node[h];
  int r = (x == 1) + 2 * (required(x) & required(y));
  return reqCache[h] = r & 15;
}
ID enforce(ID id, int bits) {
  if (!bits || id == 1)
    return id;
  auto [x, y, z] = node[id];
  ID a = bits & 1 ? 1 : enforce(x, bits >> 1);
  ID b = enforce(y, bits >> 1);
  return make(a, b, z);
}
bool fullports(Game &g) {
  int mask = 15;
  for (int i : {1, 4, 16, 32})
    mask &= required(g[i]);
  FORBITS(x, ordinary) if (x) {
    int f = 0;
    FORBITS(y, x) if (ordinary & bit(1 << y)) f |= required(g[1 << y]);
    g[x] = enforce(g[x], f);
    if (g[x] == 1)
      return false;
  }
  return true;
}
// Need at least k comparisons with the common maximum wire. Trajectories
// ending empty are allowed to omit the last refill.
using Table = array<signed char, 16 * 7>;
vector<Table> charges;
int charge(ID id, int mask, int w) {
  if (!id)
    return -9;
  if (id == 1)
    return 9;
  if (id == 2)
    return w ? 0 : -1;
  if (charges.size() <= id) {
    Table r;
    r.fill(100);
    charges.resize(id + 1, r);
  }
  int index = 16 * w + mask;
  int z = charges[id][index];
  if (z != 100)
    return z;
  auto [a, b, c] = node[id];
  z = charge(a, mask >> 1, w);
  if (w) {
    int q = charge(b, mask >> 1, w), d = charge(c, mask >> 1, w - 1);
    z = min(z, max(q, d + (mask & 1)));
  }
  charges[id][index] = z;
  return z;
}

#include "path.inc"
