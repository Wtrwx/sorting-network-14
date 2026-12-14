#pragma once
// Store complete canonical keys, with a local renumbering of non-zero
// obligations and one presence mask. No fingerprint is used as evidence.
struct Memo {
  struct Item {
    unsigned offset, tag;
  };
  vector<unsigned short> remap;
  unsigned distinct = 0;
  vector<Item> slots;
  vector<vector<U>> arena;
  unsigned used = 0;
  static constexpr unsigned lg = 18, unit = 1 << lg;
  void clear() {
    slots.clear();
    distinct = 0;
    remap.clear();
    used = 0;
  }
  bool revisit(const Game &g, U rows, int t, int budget, U cap) {
    if (slots.empty()) {
      size_t sz = 1 << 17;
      while (sz < 2 * min<U>(cap ? cap : 3000000, 5000000))
        sz *= 2;
      slots.resize(sz);
    }
    U data[17] = {rows};
    int n = 0;
    U hash = rows + U(t) * 0x47b5c39aa13b9bedULL;
    FORBITS(i, rows) {
      ID x = g[i];
      if (x >= remap.size())
        remap.resize(x + 128);
      if (!remap[x]) {
        assert(distinct < 65535);
        remap[x] = ++distinct;
      }
      data[1 + n / 4] |= U(remap[x]) << (16 * (n % 4));
      n++;
    }
    int len = 1 + (n + 3) / 4;
    for (int i = 1; i < len; i++) {
      hash ^= data[i];
      hash *= 0x9e3779b97f4a7c15ULL;
      hash ^= hash >> 28;
    }
    hash ^= hash >> 33;
    hash *= 0xd6e8feb86659fd93ULL;
    hash ^= hash >> 32;
    unsigned key = (hash >> 32 & 0xffffff00) | (t << 5);
    size_t k = hash & (slots.size() - 1);
    for (int trial = 0; trial < 32; trial++, k = (k + 1) & (slots.size() - 1)) {
      Item &e = slots[k];
      if (!e.tag) {
        if ((used & (unit - 1)) + len > unit)
          used = ((used >> lg) + 1) * unit;
        if ((used >> lg) >= arena.size())
          arena.emplace_back(unit);
        memcpy(arena[used >> lg].data() + (used & (unit - 1)), data, 8 * len);
        e = {used, key + unsigned(budget)};
        used += len;
        return false;
      }
      if ((e.tag & ~31u) != key)
        continue;
      U *p = arena[e.offset >> lg].data() + (e.offset & (unit - 1));
      if (p[0] != rows || memcmp(p + 1, data + 1, 8 * (len - 1)))
        continue;
      if ((e.tag & 31u) >= budget)
        return true;
      e.tag = key + budget;
      return false;
    }
    return false;
  }
};
