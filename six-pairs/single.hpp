#pragma once
#include "many.hpp"
namespace suture{
struct Single:Multi {
   Single(Product &a):Multi(a){}
   struct Requirement{
       int x;
       vector<int> choices;
   };
   vector<Requirement> need;
   struct Reach {
      int end[SLOTS];U path[SLOTS];
      bool ok(int a,int b)const{
         return end[a]&&end[b]&&!(path[a]&path[b]);
      }
      void run(const State&s, const Data&data,int x){
         for(int i=0;i<N;i++){
            int j=s.outs[i];end[j]=s.value[j][x]!=data.expected[i][x];path[j]=0;
         }
         for(int j=s.m-1;j>=6;--j){
           int a=s.x[j],b=s.y[j];
           for(int p=0;p<2;p++){
              int e=s.value[b][x]?s.P[j]:s.Q[j];
              end[a]=end[e];path[a]=path[e]|(U(1)<<j);swap(a,b);
           }
         }
      }
   };
   Bundle plan(const State&s,Bundle live){
      need.clear();
      for(int x=0;x<16384;x++)if(s.wrong[x]){
         int a=popcount(unsigned(x&63)),b=popcount(63u^unsigned(x>>8));
         if(min(a,b)!=1)continue;
         if(s.extra[x]){live&=~r.reach[x];continue;}
         Reach h;h.run(s,data,x);
         auto &u=need.emplace_back(Requirement{x});
         for(int i=N;i<s.s;i++)if(s.e[i].pin<6&&s.value[i][x]&&h.end[i])
            for(int j=N;j<s.s;j++)if(s.e[j].pin>=8&&!s.value[j][x]&&h.ok(i,j)){
              int k=id[i][j];if(k>=0)u.choices.push_back(k);
            }
         if(u.choices.empty())live&=~r.reach[x];
      }
      return live;
   }
   long long used=0;
   int stop=0;
   vector<U> hit[SLOTS*SLOTS/4];
   struct Leaf {
      int i;
      double priority;
   };
   vector<int> order;
   int nreq=0,kept=0;
   Bundle feasible;
   void dominate(){
       vector<pair<int,int>> sizes;
       for(int i=0;i<labels.size();i++){
           int d=0;for(U w:hit[i])d+=popcount(w);
           if(d)sizes.emplace_back(-d,i);
       }
       sort(sizes.begin(),sizes.end());
       vector<int> frontier;
       Sites top;
       for(auto [_,i]:sizes){
          bool keep=true;
          for(int j:frontier){
              int k=0;
              for(;k<hit[i].size();k++)if(hit[i][k]&~hit[j][k]) break;
              if(k==hit[i].size()){keep=false;break;}
          }
          if(keep)top.set(i),frontier.push_back(i);
       }
       kept=frontier.size();
       for(auto &t:need){
          auto &a=t.choices;
          a.erase(remove_if(a.begin(),a.end(),[&](int i){return !top[i];}),a.end());
       }
       stable_sort(order.begin(),order.end(),[&](int i,int j){
           return (need[i].choices.size()+0.25)*r.degree[need[j].x]<(need[j].choices.size()+0.25)*r.degree[need[i].x];
       });
   }
   void batch(const State&s,Bundle &b){
       b=plan(s,b);
       vector<Leaf> rank;
       int n=need.size();int d=(n+63)/64;
       nreq=n;assert(n<=4096);
       for(int k=0;k<labels.size();k++)hit[k].assign(d,0);
       for(int i=0;i<n;i++){
          auto &u=need[i];
          auto c=(b&r.reach[u.x]).count();if(!c)continue;
          rank.push_back({i,(u.choices.size()+0.25)/double(c)});
          for(int j:u.choices)hit[j][i/64]|=1ull<<(i%64);
       }
       sort(rank.begin(),rank.end(),[](auto&a,auto&b){return a.priority<b.priority;});
       order.clear();for(auto v:rank)order.push_back(v.i);
   }
   using Req=bitset<4096>;
   long long goal[9]={},reached[9]={};
   bool selected[2048]={};vector<int> trail;
   template<class F> bool cover(int t,Bundle live,Sites forbid,Req skip,F &f){
      used++;
      if(cap&&used>cap){pause=true;return false;}
      if(t==0){
        for(int i:order)if(!skip[i]){
           live&=~r.reach[need[i].x];
           if(!live.any())return false;
        }
        goal[t]++;reached[t]+=live.count();
        return f(t,live,forbid,trail);
      }
      for(int i:order)if(!skip[i]){
         int x=need[i].x;if((r.reach[x]&live).none())continue;
         for(int q:need[i].choices)if(!forbid[q]){
            forbid.set(q);
            Req b=skip;
            for(int w=0;w<hit[q].size();w++) {
               U z=hit[q][w]|r.word(b,w);memcpy((char*)&b+8*w,&z,8);
            }
            trail.push_back(q);
            if(cover(t-1,live,forbid,b,f))return true;
            trail.pop_back();
            if(pause)return false;
         }
         live&=~r.reach[x];
         if(live.none())return false;
      }
      goal[t]++;reached[t]+=live.count();
      return f(t,live,forbid,trail);
   }
};
}
