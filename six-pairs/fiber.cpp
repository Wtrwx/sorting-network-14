#include "fiber.hpp"
using namespace suture;
int main(int argc,char**argv){
  auto a=make_unique<Product>();string line;
  int target=atoi(argv[1]),id=0;
  long long limit=atoll(argv[2]);
  while(getline(cin,line)){
     auto g=parse(line);int t=target-g.size();if(t<0||t>8)continue;
     auto s=make_unique<Fiber>(*a);
     bool ok=s->solve(g,t,limit);
     cout<<id++<<" t "<<t<<" result "<<(ok?1:s->pause?-1:0)
        <<" cover "<<s->used<<" leaves "<<s->leaves<<" pi "<<s->feasible.count()<<" loose "<<s->loose.count()
        <<" trials "<<s->tests<<" pass "<<s->inc<<" bundles "<<s->consistent<<" dag "<<s->orders<<" fallback "<<s->nodes<<" checks "<<s->exhaustive;
     if(ok)cout<<" "<<repr(s->witness);
     cout<<endl;
  }
}
