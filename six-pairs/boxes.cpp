#define CUTLIB
#include "cut.cpp"
struct Grid:Prune{
  struct Rect {
      U a=0,b=0;
      bool inside(const Rect &q)const{return !(a&~q.a)&&!(b&~q.b);}
      Rect both(const Rect&q)const{return {a&q.a,b&q.b};}
      bool operator==(const Rect&)const=default;
  };
  struct Item{ Rect portion;int arm=0,label=0,exclude=0; };
  vector<Item> all;
  vector<Rect> req;
  int localCap=0,node=0;
  long long states=0,large=0,meet=0,names=0,baseWin=0,cutWins=0,closed=0,force=0,loose=0;
  long long patterns[100]{};
  using Domain=array<U,40>;
  Domain pairable[2];
  int degree[40];
  // Test whether a pair of original line segments can overlap. All
  // middle precedence is kept, including other-arm paths.
  void align(int h){
     auto&a=*w[h];auto&b=*w[1-h];
     U done[40]{},fresh[40]{};
     int *s=ids[h],*t=ids[1-h];
     U mask=(U(1)<<b.choices)-1;
     for(int i=0;i<b.choices;i++){
        int e=b.direct[i];
        if(b.src[e]<b.n)done[t[b.src[e]]]|=U(1)<<i;
        fresh[t[b.p[e]]]|=U(1)<<i;
     }
     for(int i=0;i<count;i++){
        int k=sequence[i];
        for(U u=graph[k];u;u&=u-1)done[k]|=done[countr_zero(u)];
     }
     for(int i=count-1;i>=0;i--){
        int k=sequence[i];
        for(U u=graph[k];u;u&=u-1)fresh[countr_zero(u)]|=fresh[k];
     }
     for(int j=0;j<a.choices;j++){
        auto e=a.direct[j];
        pairable[h][j]=mask&~(done[s[a.p[e]]]|(a.src[e]==a.n?0:fresh[s[a.src[e]]]));
     }
  }
  bool nonempty(Rect r)const{
     if(!r.b)return false;
     for(U a=r.a;a;a&=a-1)if(pairable[0][countr_zero(a)]&r.b)return true;
     return false;
  }
  Rect tighten(Rect r)const{
     Rect z{};
     for(U a=r.a;a;a&=a-1)if(U y=pairable[0][countr_zero(a)]&r.b){
        z.a|=a&-a;z.b|=y;
     }
     return z;
  }
  // A solitary mark must travel along the exterior of its arm.
  // The other seven bits plus both middle bits follow the unperturbed
  // circuit until this mark is absorbed for the first time.
  void rectangles(int h,int y,const P&ok){
      const Arm&a=*w[h],&b=*w[1-h];
      int mask=ok[y];
      if(!h){
         mask=0;for(int j=0;j<6;j++)if(ok[j]>>y&1)mask|=1<<j;
      }
      auto rows=failset[h][y];if(!rows.any())return;
      U possible=0;
      for(int i=0;i<b.choices;i++)if(b.one[b.direct[i]]>>y&1)possible|=U(1)<<i;
      auto group=[&](Cube v,U limit){
         int start=all.size();

         for(int k=0;k<4;k++){
            U q;memcpy(&q,(char*)&v+8*k,8);
            while(q){
              int x=64*k+countr_zero(q);q&=q-1;
              if(!(mask&~x))continue;
              U u=a.domain[x];
              Rect f=h?Rect{limit,u}:Rect{u,limit};
              int j=start;
              for(;j<all.size();j++)if(all[j].portion==f){all[j].exclude&=x;break;}
              if(j==all.size())all.push_back({f,h,y,x&mask});
            }
         }
      };
      for(int k=0;k<b.n;k++)if(b.contact[k]>>y&1){
          int u=tap[1-h][k];
          auto gone=rows&a.values[u];
          if(gone.any()){
             rows&=~gone;
             U limit=0;
             for(U r=possible;r;r&=r-1){
                int i=countr_zero(r);
                if(b.after[b.direct[i]]>>k&1)limit|=r&-r;
             }
             group(gone,limit);
             if(rows.none())return;
          }
      }
      group(rows,possible);
  }
  void minimal(Rect r){
     int j=0;
     for(auto &x:req)if(x.inside(r))return;
     for(auto x:req)if(!r.inside(x))req[j++]=x;
     req.resize(j);req.push_back(r);
  }
  Rect bound[9];
  bool open=false;
  int rank(Rect r)const{
     int s=0;
     for(U a=r.a;a;a&=a-1)s+=popcount(pairable[0][countr_zero(a)]&r.b);
     return s;
  }
  bool assign(int pos,int used){
     ++states;
     if(localCap&&++node>localCap){open=true;return true;}
     for(;pos<req.size();pos++){
         auto c=req[pos];bool found=false;
         for(int j=0;j<used;j++)if(bound[j].inside(c)){found=true;break;}
         if(found)continue;
         for(int j=0;j<used;j++){
             auto save=bound[j];auto r=save.both(c);if(!nonempty(r))continue;
             bound[j]=r;
             if(assign(pos+1,used))return true;
             bound[j]=save;
         }
         if(used==target)return false;
         bound[used]=c;
         return assign(pos+1,used+1);
     }
     return true;
  }
  bool solve(){
     ++names;
     patterns[min(99,int(req.size()))]++;
     int n=0;
#ifdef SORTMIN
     stable_sort(req.begin(),req.end(),[&](Rect a,Rect b){
         return popcount(a.a)*popcount(a.b)<popcount(b.a)*popcount(b.b);
     });
#endif
     for(auto &x:req){
         if(!x.a){force++;return false;}
         int j=0;for(;j<n;j++)if(nonempty(bound[j].both(x)))break;
         if(j==n){
            if(n==target){loose++;return false;}
            bound[n++]=x;
         }
     }
     if(req.size()<=target)return true;
     if(n>0){
        for(int i=0;i<n;i++){
            auto t=find(req.begin()+i,req.end(),bound[i]);assert(t!=req.end());
            swap(*t,req[i]);
        }
     }
     if(!assign(n,n))return false;
     return true;
  }
  void inspect()override{
     if(!build())return;
     ++acyclic;
     if(!pre(1)||!pre(0))return;
     ++valid;
     P ok;Choose q;
     if(!match(ok,q))return;
     ++enabled;nmatch+=q.count();
     #ifdef PRICE
     auto x=partial(0,ok),y=partial(1,ok);
     int h=dist(x,y);wall[min(h,15)]++;
     if(h>target)return;
#else
     int h=0;
#endif
#ifdef PRICE
     if(!compatible(q)){dead++;return;}
#endif
     ++meet;
     all.clear();align(0);
     for(int j=0;j<2;j++)for(int k=0;k<6;k++)rectangles(j,k,ok);
     req.clear();node=0;open=false;
     for(auto&c:all){c.portion=tighten(c.portion);if(!c.exclude)minimal(c.portion);}
     if(!solve()){baseWin++;return;}
     vector<Rect> needed=req;
     while(q.any()){
         int id=0;while(!q[id])id++;
         Choose next=q;
         req=needed;
         for(auto &u:all)if(u.exclude){
             auto&p=u.arm?basis->pi[id]:basis->inv[id];
             if(u.exclude>>p[u.label]&1)next&=u.arm?basis->possible[u.label][u.exclude]:inverse(u.label,u.exclude);
             else minimal(u.portion);
         }
         if(solve()){
            if(open)large++;
            passed++;
            if(emit==1)cout<<repr(result())<<"\n";
            else if(emit==2)cout<<A<<" "<<B<<" "<<h<<" "<<all.size()<<" "<<needed.size()<<" "<<req.size()<<" "<<q.count()<<" "<<id<<" "<<node<<" "<<repr(result())<<"\n";
            return;
         }
         assert(next[id]);q&=~next;
     }
     ++closed;
  }
  Choose rev[6][64];
  Grid(){
     all.reserve(500);req.reserve(128);
     for(int t=0;t<720;t++)for(int a=0;a<6;a++)for(int k=0;k<64;k++)
         if(k>>basis->inv[t][a]&1)rev[a][k].set(t);
  }
  const Choose&inverse(int j,int m)const{return rev[j][m];}
  void print(){
     cerr<<"checks "<<names<<" force "<<force<<" greedy "<<loose<<" pack "<<states<<" tried "<<meet<<" without-matching "<<baseWin<<" with-matching "<<closed<<" open "<<large<<" remaining "<<passed<<" sizes";
     for(int i=0;i<100;i++)if(patterns[i])cerr<<" "<<i<<":"<<patterns[i];
     cerr<<endl;
  }
};
#ifndef GRIDLIB
int main(int argc,char**argv){
   ios::sync_with_stdio(false);cin.tie(nullptr);
   auto y=arms(argv[2]);auto z=make_unique<Grid>();z->emit=atoi(argv[5]);
   int start=atoi(argv[3]),end=atoi(argv[4]);
   if(string(argv[1])!=string(argv[2])){
      ifstream input(argv[1]);assert(input);string line;
      z->localCap=atoi(argv[6]);z->cache.resize(y.size());z->target=45-20-y[0].n;
      int i=0;
      while(getline(input,line)){
         auto g=parse(line);
         if(count(g.begin(),g.end(),Gate{6,7})!=1)continue;
         if(i++<start)continue;
         if(i>end)break;
         Arm a(g);
         z->live.a=nullptr;
         for(int j=0;j<y.size();j++){z->A=i-1;z->B=j;z->test(a,y[j]);}
         if(i%250==0)z->show();
      }
      z->show();z->print();return 0;
   }
   auto x=arms(argv[1]);
   z->localCap=atoi(argv[6]);z->cache.resize(y.size());z->target=45-x[0].n-y[0].n;
   z->run(x,y,string(argv[1])==string(argv[2]),atoi(argv[3]),atoi(argv[4]));
   z->print();
}
#endif
