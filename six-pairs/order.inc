// For one external singleton, only the earliest active direct tap can
// matter. Attribute every relevant row to its first active tap and
// reject an order whenever that tap would leave the row unsorted.
struct Trace {
   Req active,unsafe;
   bool made=false;
};
vector<Trace> traces;
struct SmallRow{ int idx; Reach r; };
vector<SmallRow> unary;
vector<Bundle> allowed;
int nodesIn[8],dependent[8],loPin[8],hiPin[8],usedOrder[8];
U cones[8];
long long collided=0,discarded=0,firsts=0,actual=0;
int nchunk=0;
void startTraces(){
   if(!traces.empty())return;
   auto &s=level[t0];traces.resize(labels.size());
   for(int x=0;x<16384;x++){
       if(!r.relevant[x])continue;
       int a=popcount(unsigned(x&63)),b=popcount(63u^unsigned(x>>8));
       if(min(a,b)!=1)continue;
       auto &f=unary.emplace_back();f.idx=x;f.r.run(s,data,x);
   }
   assert(unary.size()<=4096);nchunk=(unary.size()+63)/64;
}
void createTrace(int k){
    auto &tr=traces[k];
    if(tr.made)return;
    auto [a,b]=labels[k];auto &s=level[t0];
    for(int i=0;i<unary.size();i++){
       auto &v=unary[i];int x=v.idx;
       if(s.value[a][x]&&!s.value[b][x]){
          tr.active.set(i);
          bool ok=s.wrong[x]?(!s.extra[x]&&v.r.ok(a,b)):bool(v.r.path[a]&v.r.path[b]);
          if(!ok)tr.unsafe.set(i);
       }
    }
    tr.made=true;
}
Bundle refine(Bundle live,const Req &bad){
    for(int j=0;j<nchunk;j++){
       for(U x=r.word(bad,j);x;x&=x-1){
           live&=~r.reach[unary[j*64+countr_zero(x)].idx];
           if(live.none())return {};
       }
    }
    return live;
}
bool checkOrder(Bundle live){
    orders++;actual+=live.count();
    auto &s=level[t0];
    Net w;w.reserve(s.m+t0);
    U done=0;
    auto run=[&](U h){
       for(U x=h&~done;x;x&=x-1){
          auto &g=original[countr_zero(x)];
          w.emplace_back(g.i,g.j);
       }
       done|=h;
    };
    run(63);
    for(int i=0;i<t0;i++){
       int j=usedOrder[i];run(cones[j]);
       w.emplace_back(loPin[j],hiPin[j]);
    }
    run((U(1)<<s.m)-1);
    assert(w.size()==s.m+t0);
    Slice y[N];
    for(int j=0;j<N;j++)y[j]=data.start[j];
    for(int k=6;k<w.size();k++){
        auto [a,b]=w[k];auto x=y[a];y[a]&=y[b];y[b]|=x;
    }
    Slice bad;
    for(int j=1;j<N;j++)bad|=y[j-1]&~y[j];
    auto valid=r.filter(live,bad);
#ifdef VERIFY_EVERY_PAIRING
    r.visit(live,[&](int j){
        bool ok=!verifyAll(r.put(w,j));
        assert(valid[j]==ok);
        return false;
    });
#endif
    if(!valid.any())return false;
    return r.visit(valid,[&](int j){
        witness=r.put(w,j);
        if(verifyAll(witness))abort();return true;
    });
}
bool linear(int pos,int rem,int sleep,Bundle live,const Req&covered){
   if(!rem)return checkOrder(live);
   for(unsigned x=rem&~sleep;x;x&=x-1){
      int i=countr_zero(x);
      if(nodesIn[i]&rem)continue;
      auto &z=traces[selectedIds[i]];
      firsts++;
      auto b=refine(live,z.unsafe&~covered);
      if(b.any()){
          usedOrder[pos]=i;
          if(linear(pos+1,rem^(1<<i),sleep&~dependent[i],b,covered|z.active))return true;
      }else discarded++;
      sleep|=1<<i;
   }
   return false;
}
bool chronicle(Bundle live){
    startTraces();
    auto &s=level[t0];
    int t=selectedIds.size();assert(t==t0);
    for(int i=0;i<t;i++){
        nodesIn[i]=dependent[i]=0;
        auto [a,b]=labels[selectedIds[i]];
        loPin[i]=s.e[a].pin;hiPin[i]=s.e[b].pin;
        int l=s.e[a].source,h=s.e[b].source;
        cones[i]=(U(1)<<l)|(U(1)<<h)|s.pred[l]|s.pred[h];
        for(int j=0;j<t;j++)if(j!=i){
            auto [c,d]=labels[selectedIds[j]];
            if(c==a||d==b)dependent[i]|=1<<j;
            if(s.early(c,a)||s.early(c,b)||s.early(d,a)||s.early(d,b))nodesIn[i]|=1<<j;
        }
    }
    for(int i=0;i<t;i++)for(int j=0;j<t;j++)if(nodesIn[j]>>i&1)nodesIn[j]|=nodesIn[i];
    for(int i=0;i<t;i++)if(nodesIn[i]>>i&1){collided++;return false;}
    for(int k:selectedIds)createTrace(k);
    // A harmful event must have an earlier safe event.  Events at
    // forced successors cannot do this.
    for(int i=0;i<t;i++){
        Req missing=traces[selectedIds[i]].unsafe;
        for(int j=0;j<t;j++)if(j!=i&&!(nodesIn[j]>>i&1)){
            auto &v=traces[selectedIds[j]];missing&=~(v.active&~v.unsafe);
        }
        if(missing.any())live=refine(live,missing);
        if(!live.any()){discarded++;return false;}
    }
    return linear(0,(1<<t)-1,0,live,{});
}
