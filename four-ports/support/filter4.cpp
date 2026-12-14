#define CONTROL_NO_MAIN
#include "control.cpp"
struct Evaluate:Oracle{
 vector<array<int,7>> perm;
 vector<array<U,64>> reach;
 vector<int> order;
 void build(){
    prepare();array<int,7> p;iota(p.begin(),p.end(),0);
    auto norm=[&](array<int,7> p){
       for(int j=0;j<=4;j+=2)if(p[j]>p[j+1])swap(p[j],p[j+1]);
       if(p[0]>p[2])swap(p[0],p[2]),swap(p[1],p[3]);return p;
    };
    vector<array<int,7>> aut;
    do{if(norm(p)==array<int,7>{0,1,2,3,4,5,6})aut.push_back(p);}while(next_permutation(p.begin(),p.end()));
    do{
        if(p!=norm(p))continue;
        bool skip=false;for(auto&r:aut){auto q=p;for(auto&x:q)x=r[x];if(norm(q)<p)skip=true;}
        if(skip)continue;
        perm.push_back(p);
        array<U,64> A={};
        for(int b=1;b<127;b++){
           int x=0;for(int j=0;j<7;j++)if(b>>j&1)x|=1<<p[j];
           A[y0[b]]|=group[x];
        }
        reach.push_back(A);
    }while(next_permutation(p.begin(),p.end()));
    for(U r=allU[0]^1;r;r&=r-1)order.push_back(first(r));
    sort(order.begin(),order.end(),[](int x,int y){return pc(x)<pc(y);});
 }
 // sigma on the four ordinary singleton groups of Q, in T order.
 bool laminar(int i,int j,int k,int l){
    int mask[4]={};
    for(int d=0;d<4;d++)mask[d]=(i>>d&1)|((j>>d&1)<<1)|((k>>d&1)<<2)|((l>>d&1)<<3);
    for(int d=0;d<4;d++)for(int h=0;h<d;h++)if((mask[d]&mask[h])&&(mask[h]&~mask[d]))return false;
    return true;
 }
 map<array<int,4>,bool> memo;
 bool realize(array<int,4> g){
    if(memo.count(g))return memo[g];
    for(int a=g[0];a;a&=a-1)for(int b=g[1];b;b&=b-1)for(int c=g[2];c;c&=c-1)for(int d=g[3];d;d&=d-1)if(laminar(first(U(a)),first(U(b)),first(U(c)),first(U(d))))return memo[g]=true;
    return memo[g]=false;
 }
 long long steps[6]={};
 bool eval(int j){
    auto p=perm[j];steps[0]++;
    array<int,4> q={maskone[p[0]]&maskone[p[1]],maskone[p[2]]&maskone[p[3]],maskone[p[4]]&maskone[p[5]],maskone[p[6]]};
    if(!q[0]||!q[1]||!q[2])return false;steps[1]++;
    if(!realize(q))return false;steps[2]++;
    auto&g=reach[j];for(int y:order)if(pc(y)>1&&!can(0,0,pc(y),g[y]))return false;
    steps[3]++;return true;
 }
};
#ifndef EVAL_NO_MAIN
int main(){
 auto u=new Evaluate;u->build();cerr<<"permutations "<<u->perm.size()<<endl;
 string s;long long n=0,accept=0;map<int,int>hist;
 while(getline(cin,s)){
   auto v=parse(s);n++;if(!u->test(v))continue;
   int ct=0;for(int i=0;i<u->perm.size();i++)if(u->eval(i))ct++;
   if(ct){cout<<s<<"\n";accept++;}
   hist[ct]++;
 }
 cerr<<"programs "<<n<<" accepted "<<accept<<" steps ";for(auto t:u->steps)cerr<<t<<" ";cerr<<endl;
 for(auto [k,c]:hist)cerr<<k<<" "<<c<<endl;
}
#endif
