#pragma once
#ifdef NDEBUG
#error Verification requires assertions
#endif
#include <memory>
#include "../net.hpp"
#include <bit>
#include <cstring>
#include <map>
#include <set>
#include <unordered_map>
#include <bitset>
namespace middle {
constexpr int C=8;
using Cube=bitset<256>;
using Link=uint64_t;
using Pattern=array<int,4>;
struct At{int left=0,live=0,ban=0,ordinal=0;};
struct Arm{
   Net g;
   int endpoints[8],src[48],p[48],pin[48],u[20],v[20],contact[20]={},mm=-1;
   Cube values[48],allowed[48];
   unsigned below[48]{},after[48]{};
   int loose[48]{},one[48]{};
   bool sealed[48]{};
   int choices=0,direct[40];
   U share=0,domain[256]{};
   vector<int> taps[4],slots[4];
   int periods[20]{};
   int rank[2]{},need[2]{};
   int before[20]{};
   Cube miss[7],noDirect;
   int n;
   Arm(const Net&w):g(w),n(g.size()){
      assert(n==19||n==20);
      int raw=0;
      for(int x=0;x<8;x++){
          p[x]=-1;pin[x]=x;endpoints[x]=x;
          for(int i=1;i<256;i++)if(i>>x&1)values[x].set(i);
          one[x]=(x<6?1<<x:0);
          sealed[x]=x<6;
          if(x<6)miss[x]=~values[x];
      }
      miss[6].set();
      int active[8]{},height[8]{};
      for(int j=0;j<8;j++)active[j]=1<<j;
      for(int k=0;k<n;k++){
         auto [i,j]=g[k];
         u[k]=endpoints[i];v[k]=endpoints[j];
         int a=8+2*k,b=a+1,l=u[k],r=v[k];
         p[a]=p[b]=k;pin[a]=i;pin[b]=j;
         src[l]=src[r]=k;endpoints[i]=a;endpoints[j]=b;
         values[a]=values[l]&values[r];values[b]=values[l]|values[r];
         below[a]=below[b]=below[l]|below[r]|(1u<<k);
         sealed[a]=sealed[l]||sealed[r];sealed[b]=false;
         if(j<6)one[b]=one[l]|one[r];
         else if(i==6){
             assert(mm<0);mm=k;
             slots[0].push_back(l);slots[1].push_back(r);
         }else{
             int c=(j-6)+(mm<0?0:2);
             periods[k]=c;
             slots[c].push_back(r);taps[c].push_back(k);
             contact[k]=one[l];one[a]=one[l];
             before[k]=(active[i]&63)!=0;
         }
         int both=active[i]|active[j];active[i]=both;active[j]=0;
         for(int t=0;t<8;t++)height[t]+=bool(both>>t&1);
      }
      assert(mm>=0);
      for(int i=0;i<8;i++){
         assert(height[i]<=(i<6?3:4));
         if(i>=6){rank[i-6]=height[i];assert(height[i]>=3);}
         auto a=endpoints[i];src[a]=n;
         allowed[a]=values[a];
         if(i)allowed[a]&=~values[endpoints[i-1]];
      }
      slots[2].push_back(endpoints[6]);slots[3].push_back(endpoints[7]);
      for(int i=0;i<4;i++)assert(slots[i].size()==taps[i].size()+1);
      for(int k=n-1;k>=0;k--){
          int a=8+2*k,b=a+1,i=u[k],j=v[k];
          after[i]=after[j]=after[a]|after[b]|(1u<<k);
          auto pred=[&](int x,int y){
             allowed[x]=values[x]&((allowed[a]&values[y])|(allowed[b]&~values[y]));
          };
          pred(i,j);pred(j,i);
      }
      noDirect.set();noDirect.reset(0);
      for(int i=8;i<8+2*n;i++)if(pin[i]<6&&!sealed[i]&&allowed[i].any()){
          direct[choices]=i;
          U bit=U(1)<<choices;
          if(one[i])share|=bit;
          for(int x=1;x<256;x++)if(allowed[i][x])domain[x]|=bit;
          noDirect&=~allowed[i];
          ++choices;
      }
      assert(choices<=40);
   }
   Pattern shape()const{
      Pattern p;for(int i=0;i<4;i++)p[i]=taps[i].size();return p;
   }
};
struct Merge{
   int n=0,group[16]{},idx[16]{},prefix[2]{};
   int size()const{return n;}
};
struct Loom{
   vector<Merge> m[10][10];
   void add(int i,int j,int a,int b,Merge t){
       if(a==i&&b==j){m[i][j].push_back(t);return;}
       if(a<i){
           auto v=t;
           if(!b)v.prefix[0]++;
           v.group[v.n]=0;v.idx[v.n++]=a;
           add(i,j,a+1,b,v);
       }
       if(b<j){
           auto v=t;
           if(!a)v.prefix[1]++;
           v.group[v.n]=1;v.idx[v.n++]=b;
           add(i,j,a,b+1,v);
       }
   }
   Loom(){for(int i=0;i<10;i++)for(int j=0;j<10;j++)if(i+j<=15)add(i,j,0,0,{});}
};
struct Stats {
   long long pairs=0,possible=0,gates=0,valid=0,acyclic=0,enabled=0,passed=0,dead=0,nmatch=0;
   long long wall[16]{};
   void show(){
     cerr<<"pairs "<<pairs<<" trials "<<possible<<" height "<<gates<<" hit "<<valid<<" ordered "<<acyclic<<" eligible "<<enabled<<" survive "<<passed<<" matches "<<nmatch<<" dead "<<dead<<" wall";
     for(int i=0;i<16;i++)if(wall[i])cerr<<" "<<i<<"="<<wall[i];
     cerr<<" cpu "<<double(clock())/CLOCKS_PER_SEC<<endl;
   }
};
struct Weave:Stats {
   Loom loom;
   const Arm *w[2];
   const Merge *lane[4];
   int emit=0;
   int tap[2][20];
   int pred[2][20];
   U graph[39],base[39];int sequence[39],ids[2][20];
   int count;
   Gate gatesAt[39];
   int A,B;
   bool early()const{return w[0]->taps[0].empty()&&w[0]->taps[1].empty()&&w[1]->taps[0].empty()&&w[1]->taps[1].empty();}
   bool height()const{
       for(int i=0;i<2;i++){
          int slack=1;
          for(int j=0;j<2;j++){
             int d=w[i]->rank[j^i]+lane[j]->prefix[1-i];
             if(d>4)return false;
             if(w[i]->taps[j^i].empty())slack=min(slack,4-d);
          }
          if((w[i]->taps[0].empty()||w[i]->taps[1].empty())&&lane[2+i]->prefix[1-i]>slack)return false;
       }
       return true;
   }
   void prepare(){
       count=0;
       for(int i=0;i<2;i++){
          auto &q=*w[i];
          for(int k=0;k<q.n;k++){
             auto [a,b]=q.g[k];
             int j;
             if(i==1&&k==q.mm)j=ids[0][w[0]->mm];
             else{
                 j=count++;gatesAt[j]=i?Gate{13-b,13-a}:Gate{a,b};
                 base[j]=0;
             }
             ids[i][k]=j;
             for(int edge:{q.u[k],q.v[k]})if(q.p[edge]>=0)base[j]|=U(1)<<ids[i][q.p[edge]];
          }
       }
   }
   bool build(){
       memcpy(graph,base,count*8);
       for(int j=0;j<4;j++){
          auto&v=*lane[j];int off[2]={};
          int last=-1;
          for(int l=0;l<v.n;l++){
             int i=v.group[l],other=1-i;
             int row=j^i,k=w[i]->taps[row][off[i]++];
             tap[i][k]=w[other]->slots[j^other][off[other]];
             int id=ids[i][k];
             if(last>=0)graph[id]|=U(1)<<last;
             last=id;
          }
       }
       U left=(U(1)<<count)-1;
       int n=0;
       while(left){
          U r=left;
          while(r&&bool(graph[countr_zero(r)]&left))r&=r-1;
          if(!r)return false;
          int k=countr_zero(r);
          sequence[n++]=k;left^=U(1)<<k;
       }
       return true;
   }
   Net result(){
       Net v;v.reserve(45);
       for(int i=0;i<6;i++)v.emplace_back(i,13-i);
       for(int j=0;j<count;j++)v.push_back(gatesAt[sequence[j]]);
       return v;
   }
   virtual void inspect(){
       if(build()){
           acyclic++;
           if(emit)cout<<repr(result())<<"\n";
       }
   }
   void test(const Arm&x,const Arm&y){
       w[0]=&x;w[1]=&y;
       if(early())return;
       ++pairs;prepare();
       vector<Merge>*q[4];
       for(int i=0;i<4;i++){
           int a=x.taps[i].size(),b=y.taps[i^1].size();
           assert(a<10&&b<10&&a+b<=15);
           q[i]=&loom.m[a][b];
       }
       for(auto &a:*q[0])for(auto &b:*q[1])for(auto &c:*q[2])for(auto &d:*q[3]){
           possible++;
           lane[0]=&a;lane[1]=&b;lane[2]=&c;lane[3]=&d;
           if(!height())continue;
           ++gates;inspect();
       }
   }
   void run(const vector<Arm>&x,const vector<Arm>&y,bool mirror,int start,int end){
      for(int i=start;i<min(end,int(x.size()));i++){
          for(int j=(mirror?i:0);j<y.size();j++){A=i;B=j;test(x[i],y[j]);}
          if((i+1)%250==0)show();
      }
      show();
   }
};
vector<Arm> arms(const string&file){
   ifstream in(file);assert(in);string line;vector<Arm> db;
   while(getline(in,line)){
       Net g=parse(line);
       if(count(g.begin(),g.end(),Gate{6,7})==1)db.emplace_back(g);
   }
   return db;
}
}
