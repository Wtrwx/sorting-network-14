#define FAST4
#include "single.hpp"
using namespace suture;
using Count=array<int,5>;
struct Crit:Single{
    Crit(Product&b):Single(b){}
    static void mark(State&s,bool *blocked){
        for(int r=0;r<2;r++){
           // Only paths that start in a fresh pair are known to
           // have exhausted the height budget on the exterior.
           int h[SLOTS]={};for(int j=0;j<6;j++)h[r?13-j:j]=1;
           for(int i=0;i<s.m;i++){
               int a=s.x[i],b=s.y[i];
               if(h[a]||h[b]){
                  int c=r?s.Q[i]:s.P[i];
                  h[c]=max(h[a],h[b])+1;
                  if(h[c]>5)abort();
               }
           }
           for(int i=N;i<s.s;i++)if(h[i]&&(r?s.e[i].pin>=8:s.e[i].pin<6))
              blocked[i]=true;
        }
    }
    Bundle start(Net g,int t,int flags,Count&c0){
        auto c=initial(g);State&s=level[t];s.init(c);layout(s);
        for(int h=0;h<s.m;h++){
           int u=s.e[s.P[h]].slot,v=s.e[s.Q[h]].slot;
           c[h].p=-(u+2);c[h].q=-(v+2);
        }
        values(c,s);Bundle b=r.all;
        bool blocked[SLOTS]={};mark(s,blocked);
        if(flags&1)for(int i=0;i<labels.size();i++){
           auto [j,k]=labels[i];if(blocked[j]||blocked[k])id[j][k]=-1;
        }
        batch(s,b);
        if(!b.any())return b;
        dominate();
        c0={int(need.size()),int(b.count()),kept,0,0};
        return b;
    }
};
