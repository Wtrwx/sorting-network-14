#pragma once
#include "suture.hpp"
namespace suture {
using Bundle=bitset<720>;
using PM=array<int,6>;
struct Product{
 Bundle reach[16384],all;
 Slice relevant;
 vector<PM> mappings;
 int degree[16384]={};
 Product(){
   PM p{0,1,2,3,4,5};
   do{
      for(int k=0;k<16384;k++){
        bool ok=true;
        for(int i=0;i<6;i++)if((k>>i&1)&&!(k>>(13-p[i])&1)){ok=false;break;}
        if(ok)reach[k].set(mappings.size()),relevant.set(k),degree[k]++;
      }
      all.set(mappings.size());mappings.push_back(p);
   }while(next_permutation(p.begin(),p.end()));
 }
 Net put(Net n,int j)const{
    for(int i=0;i<6;i++)n[i]={i,13-mappings[j][i]};
    return n;
 }
 template<size_t N>static U word(const bitset<N>&b,int k){
    U v;memcpy(&v,(const char*)&b+k*8,8);return v;
 }
 Bundle filter(Bundle b,const Slice&bad)const{
    for(int i=0;i<256;i++)
      for(U s=word(bad,i);s;s&=s-1){
         b&=~reach[64*i+countr_zero(s)];
         if(b.none())return {};
      }
    return b;
 }
 template<class Fun>static bool visit(const Bundle&b,Fun f){
    for(int i=0;i<12;i++)for(U s=word(b,i);s;s&=s-1)if(f(64*i+countr_zero(s)))return true;
    return false;
 }
};
struct Multi:Search{
 Product&r;
 Multi(Product&tab):r(tab){}
 long long passes=0,untouched=0,complete=0,contenders=0,est=0;
 PM hit{};
 bool narrow=false;
 void values(const Circuit&base, State&s){
    s.init(base);
    for(int i=0;i<N;i++)s.value[i]=data.start[i];
    s.wrong.reset();s.extra.reset();s.over.reset();
    for(int k=0;k<s.m;k++){
       if(s.e[s.P[k]].slot>=0&&s.e[s.P[k]].slot<26&&base[k].p<0){
          // Six virtual sources hold independent inputs at their outputs.
          s.value[s.P[k]]=data.start[s.e[s.P[k]].pin];
          s.value[s.Q[k]]=data.start[s.e[s.Q[k]].pin];
       }else{
          s.value[s.P[k]]=s.value[s.x[k]]&s.value[s.y[k]];
          s.value[s.Q[k]]=s.value[s.x[k]]|s.value[s.y[k]];
       }
    }
    for(int i=0;i<N;i++){
       auto h=s.value[s.outs[i]]&~data.expected[i]&r.relevant;
       s.over|=s.extra&h;s.extra|=s.wrong&h;s.wrong|=h;
    }
 }
 Circuit placeM(const Circuit&base,const State&s,int i,int j){
    int a=s.e[i].source,b=s.e[j].source;
    Mask h=s.pred[a]|s.pred[b]|(Mask(1)<<a)|(Mask(1)<<b)|63;
    Circuit child;child.reserve(base.size()+1);
    for(int k=0;k<s.m;k++)if(h>>k&1)child.push_back(base[k]);
    child.push_back({s.e[i].pin,s.e[j].pin,s.e[i].slot,s.e[j].slot});
    for(int k=0;k<s.m;k++)if(!(h>>k&1))child.push_back(base[k]);
    return child;
 }
 int verifyAll(const Net&v){
    Slice x[N];
    for(int i=0;i<N;i++)x[i]=data.start[i];
    for(auto [i,j]:v){
       Slice h=x[i];x[i]&=x[j];x[j]|=h;
    }
    Slice z;
    for(int i=1;i<N;i++)z|=x[i-1]&~x[i];
    exhaustive++;minimum=min(minimum,int(z.count()));return z.count();
 }
 bool terminal(State&s,Bundle b){
    return r.visit(b,[&](int j){
       auto n=r.put(s.physical(),j);
       if(!verifyAll(n)){witness=n;hit=r.mappings[j];return true;}return false;
    });
 }
 bool final(const Circuit&base,const State&s,const vector<int>&A,const vector<int>&B,const Sites&F, Bundle live){
    Bundle la[SLOTS];Bundle any;
    int iA[56],nA=0;
    for(int i:A){
       auto p=r.filter(live,s.wrong&~s.value[i]);
       if(p.any())la[i]=p,any|=p,iA[nA++]=i;
    }
    if(!nA)return false;
    for(int j:B){
       auto p=r.filter(any,s.wrong&s.value[j]);if(p.none())continue;
       for(int k=0;k<nA;k++){
          int i=iA[k],q=id[s.e[i].slot][s.e[j].slot];
          if(q<0||F[q]||s.early(i,j)||s.early(j,i))continue;
          auto h=p&la[i];if(h.none())continue;
          auto child=placeM(base,s,i,j);State&u=level[0];values(child,u);sum[1]++;
          if(terminal(u,h))return true;
       }
    }
    return false;
 }
 struct Location{int i,j,k;};
 struct Choice{int x,score;};
 bool dfsM(const Circuit&base,int t,Sites F,Bundle live){
    if(cap&&nodes>=cap){pause=true;return false;}
    State&s=level[t];nodes++;count[t]++;
    values(base,s);
    if(t==0)return terminal(s,live);
    if(t==1&&s.extra.any())live=r.filter(live,s.extra);
    if(t==2&&s.over.any())live=r.filter(live,s.over);
    if(live.none())return false;
    // Early completion is handled independently of the branching order.
    auto pass=r.filter(live,s.wrong);
    if(pass.any()){assert(terminal(s,pass));return true;}
    vector<int>A,B;A.reserve(48);B.reserve(48);
    for(int i=N;i<s.s;i++)if(s.e[i].pin<6)A.push_back(i);else if(s.e[i].pin>=8)B.push_back(i);
    if(t==1)return final(base,s,A,B,F,live);
    vector<Location> loc;loc.reserve(1200);
    for(int i:A)for(int j:B){
        int k=id[s.e[i].slot][s.e[j].slot];
        if(k>=0&&!F[k]&&!s.early(i,j)&&!s.early(j,i))loc.push_back({i,j,k});
    }
    vector<int> rows;rows.reserve(160);
    auto add=[&](const Slice&v){
       for(int j=0;j<256;j++){
          U x=r.word(v,j);int n=0;
          for(;x&&n<2;x&=x-1){
             int i=64*j+countr_zero(x);
             if((live&r.reach[i]).any())rows.push_back(i),n++;
          }
       }
    };
    if(s.extra.any())add(s.extra);add(s.wrong);
    vector<Choice> costs;costs.reserve(rows.size());
    for(int x:rows){
       int a=0,b=0;
       for(int i:A)a+=s.value[i][x];for(int i:B)b+=!s.value[i][x];
       int score=1024*a*b/(max(1,int((r.reach[x]&live).count())));
       costs.push_back({x,score});
    }
    sort(costs.begin(),costs.end(),[&](Choice a,Choice b){return a.score<b.score;});
    auto eligible=[&](int x){return (live&r.reach[x]).any();};
    while(live.any()){
       int pivot=-1;
       for(auto [x,y]:costs)if(eligible(x)){pivot=x;break;}
       if(pivot<0){
          for(int e=0;e<256&&pivot<0;e++)
             for(U x=r.word(s.wrong,e);x;x&=x-1)if(eligible(64*e+countr_zero(x))){pivot=64*e+countr_zero(x);break;}
       }
       assert(pivot>=0);
       pivots++;
       vector<Location> moves;
       for(auto [i,j,k]:loc)if(!F[k]&&s.value[i][pivot]&&!s.value[j][pivot])moves.push_back({i,j,k});
       sort(moves.begin(),moves.end(),[](auto&a,auto&b){return a.k<b.k;});
       int prev=-1;sum[t]+=moves.size();
       for(auto [i,j,k]:moves){
          if(prev>=0&&prev!=k)F.set(prev);
          prev=k;
          Sites blocked=F;blocked.set(k);
          auto child=placeM(base,s,i,j);
          if(dfsM(child,t-1,blocked,live))return true;
          if(pause)return false;
       }
       if(prev>=0)F.set(prev);
       live&=~r.reach[pivot];
    }
    return false;
 }
};
}
