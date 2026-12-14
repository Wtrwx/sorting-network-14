#pragma once
#include "single.hpp"
namespace suture{
struct Fiber:Single {
   using Single::Single;
   vector<int> members[TOP];
   bool known[TOP]={};
   Bundle loose;
   Circuit original;
   long long leaves=0,tests=0,consistent=0,inc=0,orders=0;
   long long trialCap=0;
   int t0;
   Req box[9],exact[9];
   vector<int> index[9];
   vector<int> selectedIds;
   vector<int>& domain(int q){
      if(!known[q]){
          known[q]=true;
          for(int i=0;i<labels.size();i++){
             bool ok=true,has=false;
             for(int h=0;h<hit[i].size();h++){
               if(hit[i][h]&~hit[q][h]){ok=false;break;}
               has|=bool(hit[i][h]);
             }
             if(ok&&has)members[q].push_back(i);
          }
      }
      return members[q];
   }
#ifdef ORDERED
#include "order.inc"
#else
   bool splice(int pos,const Circuit&c,Bundle live){
      int left=t0-pos;
      State &s=level[left];
      if(!left){
        orders++;values(c,s);
        auto ok=r.filter(live,s.wrong);
#ifdef VERIFY_EVERY_PAIRING
        auto z=s.physical();
        r.visit(live,[&](int j){
           bool correct=!verifyAll(r.put(z,j));
           assert(correct==ok[j]);return false;
        });
#endif
        if(ok.any()){
           bool yes=terminal(s,ok);if(!yes)abort();return true;
        }
        return false;
      }
      s.init(c);
      auto [a,b]=labels[selectedIds[pos]];
      for(int i=N;i<s.s;i++)if(s.e[i].slot==a)
         for(int j=N;j<s.s;j++)if(s.e[j].slot==b&&!s.early(i,j)&&!s.early(j,i)){
           auto child=placeM(c,s,i,j);
           if(splice(pos+1,child,live))return true;
         }
      return false;
   }
#endif
   Bundle reject(Bundle live,const Req &bad){
      for(int i=0;i<(nreq+63)/64;i++)
        for(U h=r.word(bad,i);h;h&=h-1){
           int x=need[64*i+countr_zero(h)].x;
           live&=~r.reach[x];
           if(live.none())return {};
        }
      return live;
   }
   struct Rep{int id;Bundle support;};
   vector<Rep> A[9];
   int ord[9]={};
   bool specialize(int j,Bundle live,Req have){
     if(trialCap&&inc>=trialCap){pause=true;return false;}
     inc++;
     if(j==t0){
         consistent++;
#ifdef ORDERED
         return chronicle(live);
#else
         return splice(0,original,live);
#endif
     }
     int k=ord[j];
     Req possible=have|box[j+1];
     for(auto &z:A[k]){
         auto b=z.support&live;if(b.none())continue;
         int u=z.id;
         if(find(selectedIds.begin(),selectedIds.end(),u)!=selectedIds.end())continue;
         Req h;memcpy(&h,hit[u].data(),8*hit[u].size());
         b=reject(b,exact[k]&~(possible|h));
         if(b.none())continue;
         selectedIds.push_back(u);
         if(specialize(j+1,b,have|h))return true;
         selectedIds.pop_back();
         if(pause)return false;
     }
     return false;
   }
   bool expand(int rem,Bundle live, const vector<int>&ids){
      leaves++;
      feasible|=live;
      if(rem){loose|=live;return false;}
      live&=~loose;if(live.none())return false;
      Req once,many;
      for(int i=0;i<t0;i++){
         int q=ids[i];exact[i].reset();
         memcpy(&exact[i],hit[q].data(),hit[q].size()*8);
         many|=once&exact[i];once|=exact[i];
      }
      for(int i=0;i<t0;i++){
         int q=ids[i];
         Req required=exact[i]&~many;
         A[i].clear();Bundle remains;
         for(int j:domain(q)){
             tests++;
             Req b;memcpy(&b,hit[j].data(),8*hit[j].size());
             Bundle retained=reject(live,required&~b);
             if(retained.any())A[i].push_back({j,retained}),remains|=retained;
         }
         live&=remains;if(live.none())return false;
         ord[i]=i;
      }
      sort(ord,ord+t0,[&](int i,int j){return A[i].size()<A[j].size();});
      box[t0].reset();for(int j=t0-1;j>=0;j--)box[j]=box[j+1]|exact[ord[j]];
      assert(selectedIds.empty());
      return specialize(0,live,{});
   }
#ifdef RESTRICT_EARLY
   void allowedSites(State&s){
      bool protectedEdge[SLOTS]={};
      for(int d=0;d<2;d++){
         bool active[SLOTS]={};
         for(int i=0;i<6;i++)active[d?13-i:i]=true;
         for(int k=0;k<s.m;k++){
            int a=d?s.Q[k]:s.P[k];
            if(active[s.x[k]]||active[s.y[k]])active[a]=true;
         }
         for(int i=N;i<s.s;i++)if(active[i]&&(d?s.e[i].pin>=8:s.e[i].pin<6))
              protectedEdge[i]=true;
      }
      for(auto [i,j]:labels)if(protectedEdge[i]||protectedEdge[j])id[i][j]=-1;
   }
#endif
   bool solve(Net g,int t,long long limit){
       t0=t;cap=trialCap=limit;
       assert(0<=t&&t<=8);
       for(int i=0;i<6;i++)assert((g[i]==Gate{i,13-i}));
       auto c=initial(g);State&s=level[t];s.init(c);layout(s);
       for(int h=0;h<s.m;h++){
           int u=s.e[s.P[h]].slot,v=s.e[s.Q[h]].slot;
           c[h].p=-(u+2);c[h].q=-(v+2);
       }
       original=c;
       values(c,s);Bundle b=r.all;
#ifdef RESTRICT_EARLY
       allowedSites(s);
#endif
       batch(s,b);if(b.none())return false;
       dominate();
       auto complete=[&](int k,Bundle v,Sites,const vector<int>&d){return expand(k,v,d);};
       if(cover(t,b,{},{},complete))return true;
       if(pause)return false;
       if(loose.any())return dfsM(c,t,{},loose);
       return false;
   }
};
}
