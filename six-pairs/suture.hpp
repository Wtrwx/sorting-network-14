#pragma once
#ifdef NDEBUG
#error Verification requires assertions
#endif
#include <memory>
#include "../net.hpp"
#include <bit>
#include <bitset>
#include <map>
#include <set>
#include <unordered_set>
#include <cstring>
namespace suture {
static constexpr int N=14,W=56,SLOTS=120,BN=256;
using Slice=bitset<16384>;
using Mark=bitset<SLOTS>;
using Mask=U;
struct Piece {
  int pin,source,dest,slot;
};
struct Event{int i,j,p=-1,q=-1;};
using Circuit=vector<Event>;
struct Frame {
  int m=0,s=0;
  Piece e[SLOTS]{};
  int x[W],y[W],lst[N],P[W],Q[W],identity[W];
  int outs[N];
  Mask pred[W]={},succ[W]={};
  #ifdef TEST_SUTURE
  Mask shadows[W]={};
  #endif
  int first=-1;
  // A node in the topological partial order is indexed by its
  // position. Longest path between the endpoints forbids a new gate.
  void init(const Circuit&v){
    m=v.size();s=N;
    assert(m<W);
    for(int j=0;j<N;j++)e[j]={j,-1,m,-1},lst[j]=j;
    for(int h=0;h<m;h++){
       auto [i,j,a,b]=v[h];assert(0<=i&&i<j&&j<N);
       x[h]=lst[i];y[h]=lst[j];
       e[x[h]].dest=e[y[h]].dest=h;
       identity[h]=a>=0;
       int u=identity[h]?e[x[h]].slot:-a-2,vv=identity[h]?e[y[h]].slot:-b-2;
       if(a>=0)assert(u==a&&vv==b);
       e[s]={i,h,m,u};P[h]=lst[i]=s++;
       e[s]={j,h,m,vv};Q[h]=lst[j]=s++;
       pred[h]=succ[h]=0;
       for(int k:{e[x[h]].source,e[y[h]].source})if(k>=0)pred[h]|=pred[k]|(Mask(1)<<k);
    }
    for(int h=m-1;h>=0;h--)for(int k:{e[P[h]].dest,e[Q[h]].dest})
       if(k<m)succ[h]|=succ[k]|(Mask(1)<<k);
    for(int j=0;j<N;j++)outs[j]=lst[j];
  }
  bool early(int a,int b)const{
     if(e[a].dest==m||e[b].source<0)return false;
     return (e[a].dest==e[b].source)||((succ[e[a].dest]>>e[b].source)&1);
  }
  Net physical()const{
     Net g;
     for(int i=0;i<m;i++)g.emplace_back(e[x[i]].pin,e[y[i]].pin);
     return g;
  }
};
struct Case {
   int L,H;
   vector<Gate> locations;
   // One bit per candidate in the root circuit.
   vector<uint16_t> index;
   int anchor=0;
   int site(int a,int b)const{return index[a*H+b];}
};
struct Data {
   Slice start[N],expected[N];
   int side[14];
   Data(){
     for(int i=0;i<14;i++)for(int k=0;k<16384;k++){
        start[i][k]=(k>>i)&1;
        if(popcount((unsigned)k)>=14-i)expected[i].set(k);
     }
   }
};
struct State:Frame{
   Slice value[SLOTS];
   Slice wrong,extra,over;
   int damaged=0;
   bool simulate(const Data&D,int rem){
      for(int i=0;i<N;i++)value[i]=D.start[i];
      for(int k=0;k<m;k++){
        value[P[k]]=value[x[k]]&value[y[k]];
        value[Q[k]]=value[x[k]]|value[y[k]];
      }
      wrong.reset();extra.reset();over.reset();
      for(int k=0;k<N;k++){
         auto h=value[outs[k]]&~D.expected[k];
         over|=extra&h;extra|=wrong&h;wrong|=h;
      }
      damaged=wrong.count();
      return !wrong.any()||rem>=3||(rem==1?extra.none():(rem==2&&over.none()));
   }
};
struct GatePos{int i,j,id;};
struct Search {
    Data data;
    static constexpr int TOP=2048;
    using Sites=bitset<TOP>;
    int id[SLOTS][SLOTS];
    int lo[SLOTS]={},hi[SLOTS]={};
    vector<pair<int,int>> labels;
    vector<State> level;
    Net witness;
    long long nodes=0,skips=0,exhaustive=0,pruned=0,pivots=0,cap=0;
    long long count[16]={},sum[16]={},nop[16]={},drop[16]={};
    bool pause=false;
    int minimum=16385;
    Search():level(12){}
    Circuit initial(Net g){
       labels.clear();Circuit c;
       for(auto [i,j]:g)c.push_back({i,j});
       return c;
    }
    int sides[SLOTS]={};
    int external[SLOTS][2];
    // Number wires after the six mandatory first pairs. The baseline
    // circuit contains all remaining gates except the direct contacts.
    void layout(State&s){
       memset(id,0xff,sizeof(id));labels.clear();
       int next=0;
       for(int k=0;k<s.m;k++){
          for(int i:{s.P[k],s.Q[k]}){
             int p=s.e[i].pin;
             if(p>=6&&p<8)continue;
             s.e[i].slot=i;
             sides[i]=p<6?0:1;
             external[k][i==s.Q[k]]=i;
          }
       }
       for(int i=N;i<s.s;i++)if(s.e[i].slot>=0&&!sides[i])
           for(int j=N;j<s.s;j++)if(s.e[j].slot>=0&&sides[j]&&!s.early(i,j)&&!s.early(j,i)){
              id[i][j]=labels.size();labels.emplace_back(i,j);
           }
       assert(labels.size()<TOP);
    }
};
}
