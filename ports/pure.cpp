#include "generator.hpp"
int main(int argc, char **argv) {
  int m = atoi(argv[1]), p = atoi(argv[2]);
  auto s = new Gen;
  Job j = s->make();
  j.d[m] = s->pos[0];
  j.e[p] = s->two[0][1];
  assert(!s->check(j, 3, 13));
  s->all(j, 3, 14, 0, 63);
  s->report();
  return 0;
}
