#define EVAL_NO_MAIN
#include "support/filter4.cpp"
int main() {
  Evaluate a;
  a.build();
  string s;
  int i = 0, old = 0, all = 0;
  while (getline(cin, s)) {
    i++;
    bool causal = a.test(parse(s));
    assert(causal);
    int c = 0;
    for (int j = 0; j < a.perm.size(); j++)
      c += a.eval(j);
    if (!c) {
      cout << i << "\n";
      old++;
    }
    if (c == 35)
      all++;
  }
  cerr << "programs " << i << " old excluded " << old << " all 35 " << all
       << endl;
}
