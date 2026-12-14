#define CRITLIB
#include "critical.cpp"
using namespace suture;
using Vec=__uint128_t;
int lb(Vec m){return U(m)?countr_zero(U(m)):64+countr_zero(U(m>>64));}
struct Solver:Crit{
    Solver(Product&r):Crit(r){}
    struct Path{
       Vec can;
       Bundle active;
       int id=0;
    };
    static int nbits(Vec m){return popcount(U(m))+popcount(U(m>>64));}
    vector<Path> constraints;
    int rev[TOP]={};
    int nn=0;
    void make(Bundle d){
       constraints.clear();nn=0;
       map<Vec,int> masks;
       for(int i:order)for(int k:need[i].choices)rev[k]=-1;
       for(int i:order){
           auto &a=need[i];
           auto z=d&r.reach[a.x];if(!z.any())continue;
           Vec m=0;
           for(int j:a.choices){
               if(rev[j]<0)rev[j]=nn++;
               if(nn>128)return;
               m|=Vec(1)<<rev[j];
           }
           auto [it,ok]=masks.try_emplace(m,masks.size());
           if(ok)constraints.push_back({m,z});
           else constraints[it->second].active|=z;
       }
       sort(constraints.begin(),constraints.end(),[](auto&a,auto&b){
          int i=nbits(a.can),j=nbits(b.can);return i!=j?i<j:a.active.count()>b.active.count();
       });
       int k=0;
       for(auto &z:constraints){
          Bundle v=z.active;
          for(int h=0;h<k;h++){
             auto &b=constraints[h];if(!(b.can&~z.can))v&=~b.active;
             if(!v.any())break;
          }
          if(v.any())constraints[k++]={z.can,v};
       }
       constraints.resize(k);
    }
    long long calls=0;
    int distinct=0;
    vector<Vec> req;
    bool search(int t,Vec chosen,Vec banned){
        calls++;
        int lower=0,best=129;
        Vec total=0,word=0;
        for(auto a:req)if(!(chosen&a)){
           Vec w=a&~banned;
           if(!w||!t)return false;
           if(!(total&w)){
              total|=w;if(++lower>t)return false;
           }
           int l=nbits(w);
           if(l<best)best=l,word=w;
        }
        if(!lower)return true;
        while(word){
           Vec c=word&-word;word^=c;
           if(search(t-1,chosen|c,banned))return true;
           banned|=c;
        }
        return false;
    }
    bool decide(Bundle d,int t){
       distinct=0;calls=0;
       if(nn>128)return true;
       while(d.any()){
          auto next=d;
          int idx=0;while(!d[idx])++idx;
          req.clear();
          for(auto &x:constraints){
             if(x.active[idx])req.push_back(x.can),next&=x.active;
          }
          distinct++;
          if(search(t,0,0))return true;
          d&=~next;
       }
       return false;
    }
};
int main(int argc,char**argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    auto p=make_unique<Product>();auto s=make_unique<Solver>(*p);
    int n=0,pass=0;long long calls=0,widest=0;
    string row;
    while(getline(cin,row)){
        n++;Count c;
        auto g=parse(row);int t=50-int(g.size());
        assert(t>=0&&t<=8);
        auto b=s->start(g,t,1,c);if(!b.any())continue;
        s->make(b);bool a=s->decide(b,t);
        calls+=s->calls;widest=max(widest,s->calls);
        if(a||argc>1)cout<<n<<" "<<b.count()<<" "<<a<<" "<<s->calls<<" "<<s->nn<<" "<<s->constraints.size()<<" "<<s->distinct<<" "<<s->req.size()<<endl;
        pass+=a;
        if(n%1000==0)cerr<<"tested "<<n<<" left "<<pass<<" nodes "<<calls<<" max "<<widest<<" cpu "<<double(clock())/CLOCKS_PER_SEC<<endl;
    }
    cerr<<"tested "<<n<<" left "<<pass<<" nodes "<<calls<<" max "<<widest<<" cpu "<<double(clock())/CLOCKS_PER_SEC<<endl;
}
