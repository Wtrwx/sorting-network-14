// Follow the 1 of a reference singleton on its no-cancellation trajectory.
// Losing that bit requires an actual cancellation. Recovering it requires
// a gate which is redundant on every ordinary row containing the reference.
using Fees = array<signed char, 14 * 31>;
vector<Fees> fees;
int fee(ID a, int word, int w, int present) {
  if (!a)
    return -9;
  if (a == 1 || (!w && present))
    return 9;
  if (word == 1)
    return w > 0 && !present;
  if (fees.size() <= a) {
    Fees e;
    e.fill(100);
    fees.resize(a + 1, e);
  }
  int k = (word - 1) * 14 + 2 * w + present;
  int val = fees[a][k];
  if (val != 100)
    return val;
  auto [x, y, z] = node[a];
  int next = word >> 1;
  val = 9;
  for (int j = present; j <= min(w, 1); j++) {
    if (w - j > 5)
      continue;
    int r = 9;
    if ((word & 1) ? !j : w - j < 5)
      r = fee(x, next, w, j);
    if ((word & 1) ? j : w > j) {
      int u = fee(y, next, w, j);
      int v = fee(z, next, w - 1, j - (word & 1));
      r = min(r, max(u, v));
    }
    val = min(val, j - present + r);
  }
  fees[a][k] = val;
  return val;
}
vector<array<int, 5>> choice;
int possible(ID id, int t) {
  if (choice.size() <= id) {
    array<int, 5> x;
    x.fill(-1);
    choice.resize(id + 1, x);
  }
  int &u = choice[id][t];
  if (u >= 0)
    return u;
  u = 0;
  for (int r = 0; r < (1 << t); r++) {
    ID a = id;
    for (int j = 0; j < t; j++)
      a = node[a][(r >> j) & 1];
    if (a != 1)
      u |= 1 << r;
  }
  return u;
}
static constexpr U singletons = 0x100010116ULL;
bool path_condition(const Game &g, U rows, int W, int bitmask, int room, int t,
                    bool common) {
  if (!W)
    return false;
  if (room > t)
    return true;
  FORBITS(r, W) {
    int word = r | (1 << t);
    bool ok = true;
    FORBITS(x, rows) {
      int p = !!(x & bitmask);
      int f = fee(g[x], word, pc(x), p);
      if (!common && !p)
        f = min(f, fee(g[x], word, pc(x), 1));
      if (f > room) {
        ok = false;
        break;
      }
    }
    if (ok)
      return true;
  }
  return false;
}
bool affordable(const Game &g, U rows, U fixed, int left, int t) {
  int margin = left - rankcost(fixed);
  if (margin < 0)
    return false;
  U one = fixed & singletons;
  if (!one)
    return true;
  U low = fixed & ~1ULL;
  int C = 15, bits = 0;
  FORBITS(x, one) C &= required(g[x]), bits |= x;
  U more = low & down[63 ^ bits];
  if (pc(one) == 1 || (C & 1)) {
    int W = 65535;
    FORBITS(x, one) W &= possible(g[x], t);
    int room = more ? left - rankcost(low ^ more) : margin;
    if (!path_condition(g, rows, W, bits, room, t, pc(one) == 1))
      return false;
    if (!more)
      return true;
  }
  if (margin > 4)
    return true;
  if (more)
    FORBITS(y, more) C &= required(g[y]);
  if (margin < pc(C))
    FORBITS(x, rows) if (charge(g[x], C, pc(x)) > margin) return false;
  return true;
}
