#include "splice.hpp"
using namespace middle;
using P=array<int,6>;
using Choose=bitset<720>;
struct Cost{
   int plain=0,alone=0;
   bool operator==(const Cost&)const=default;
};
struct HashCube{size_t operator()(Cube const&x)const{return hash<Cube>{}(x);}};
struct Basis {
   Cube active[64];
   Choose possible[6][64];
   P pi[720],inv[720];
   int number[6][6]={};
   Basis(){
      P p{0,1,2,3,4,5};int t=0;
      do{
          pi[t]=p;for(int j=0;j<6;j++)inv[t][p[j]]=j;
          for(int j=0;j<6;j++)for(int k=0;k<64;k++)if(k>>p[j]&1)possible[j][k].set(t);
          t++;
      }while(next_permutation(p.begin(),p.end()));
      for(int i=1;i<256;i++)for(int a=0;a<64;a++)if(!(a&i))active[a].set(i);
   }
   int guards(Cube block)const{
       if(block.none())return 63;
       int u=0;for(int i=0;i<6;i++)if((block&active[1<<i]).none())u|=1<<i;
       return u;
   }
};
static auto basis=make_unique<Basis>();
struct Case {
   const Arm *a=nullptr;
   Cube safe[64],U[256];
   Cube forced[6];
   int choose[256];
   int nc=0;
   struct Record {
       Cube hit;
       Cost v;
   };
   array<Record,512> memo{};
   void init(const Arm&b){
      a=&b;
      vector<pair<int,int>> pr;
      for(int i=1;i<256;i++){
         if(!b.domain[i])continue;
         int rank=popcount(b.domain[i]);
         if(b.share&b.domain[i])rank+=128;
         pr.push_back({rank,i});
      }
      sort(pr.begin(),pr.end());nc=pr.size();
      for(int j=0;j<nc;j++){
         int i=choose[j]=pr[j].second;
         U[j].reset();
         for(auto val=b.domain[i];val;val&=val-1)
            U[j]|=b.allowed[b.direct[countr_zero(val)]];
      }
      for(auto&v:memo)v={};
   }
   Cost get(Cube h){
      if(h.none())return {};
      auto&z=memo[HashCube{}(h)&511];
      if(z.hit==h)return z.v;
      if((a->noDirect&h).any())return {99,99};
      Cube v=h;
      Cost r;
      for(int k=0;k<nc;k++)if(v[choose[k]]){
          v&=~U[k];
          r.plain++;r.alone+=!(a->domain[choose[k]]&a->share);
          if(v.none())break;
      }
      z={h,r};return r;
   }
};
struct Prune:Weave {
   int target=7;
   int guards[2][6];
   Cube failset[2][6];
   vector<Case> cache;
   Case live;
   Case& seek(int i){
      auto &z=i?cache[B]:live;
      if(z.a!=w[i])z.init(*w[i]);
      return z;
   }
   bool pre(int side){
       auto&a=*w[side];auto&b=*w[1-side];
       auto &left=failset[side];
       for(int k=0;k<6;k++){
           left[k].set();left[k].reset(0);guards[side][k]=63;
       }
       for(int k=b.n-1;k>=0;k--)if(b.contact[k]){
           int q=tap[1-side][k];
           auto bad=a.values[q]&~a.allowed[q];
           int mask=b.before[k]?basis->guards(bad):63;
           if(!mask)return false;
           for(int names=b.contact[k];names;names&=names-1){
              int y=countr_zero(unsigned(names));
              left[y]=(left[y]|a.values[q])&~a.allowed[q];
              // Before the outer wire leaves the protected extreme
              // path, no optional direct contact can use it.
              if(b.before[k])guards[side][y]=mask;
           }
       }
       for(int k=0;k<6;k++){
           guards[side][k]&=basis->guards(a.noDirect&left[k]);
           if(!guards[side][k])return false;
       }
       return true;
   }
   bool match(P&ok,Choose&q){
       for(int i=0;i<6;i++){
           int f=0;for(int j=0;j<6;j++)if((guards[0][j]>>i&1)&&(guards[1][i]>>j&1))f|=1<<j;
           ok[i]=f;
           if(!f)return false;
       }
       for(int h=0;h<6;h++){
           bool done=true;
           for(int i=0;i<6;i++)if(popcount((unsigned)ok[i])==1){
               for(int j=0;j<6;j++)if(i!=j&&(ok[j]&ok[i])){
                   ok[j]^=ok[i];done=false;
                   if(!ok[j])return false;
               }
           }
           if(done)break;
       }
       q.set();
       for(int i=0;i<6;i++)if(ok[i]!=63)q&=basis->possible[i][ok[i]];
       return q.any();
   }
   Cost partial(int h, P g){
       Cube need;
       for(int k=0;k<6;k++){
          int v=g[k];
          if(!h){v=0;for(int j=0;j<6;j++)if(g[j]>>k&1)v|=1<<j;}
          need|=basis->active[v]&failset[h][k];
       }
       return seek(h).get(need);
   }
   int dist(Cost x,Cost y)const{return max(x.plain+y.alone,y.plain+x.alone);}
   bool compatible(Choose q){
      for(int k=0;k<12;k++){
         U a;memcpy(&a,(char*)&q+8*k,8);
         while(a){
            int n=countr_zero(a)+k*64;a&=a-1;
            Cost z[2];
            for(int j=0;j<2;j++){
                Cube v;
                auto &p=j?basis->pi[n]:basis->inv[n];
                for(int i=0;i<6;i++)v|=basis->active[1<<p[i]]&failset[j][i];
                z[j]=seek(j).get(v);
            }
            if(dist(z[0],z[1])<=target)return true;
         }
      }
      return false;
   }
   void inspect()override{
       if(!build())return;
       acyclic++;
       if(!pre(1)||!pre(0))return;
       ++valid;
       P ok;Choose q;
       if(!match(ok,q))return;
       ++enabled;nmatch+=q.count();
       auto x=partial(0,ok),y=partial(1,ok);
       int h=dist(x,y);
       wall[min(h,15)]++;
       if(h>target)return;
       if(!compatible(q)){dead++;return;}
       passed++;
       if(emit)cout<<repr(result())<<"\n";
   }
};
