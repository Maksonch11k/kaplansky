#pragma once
#include <algorithm>
#include <array>
#include <vector>
#include <cstdint>
// Include after kap::Word, OUTSIDE namespace kap.
// Call only in the all-stars canonical search. Rank is score(0), as in
// Turbo3 state.cjs. A negative argument recomputes it from edges[0..n).
namespace kap {
// Exact letter comparison remains mandatory. The hash is a group action
// by invertible affine maps modulo 2^32, so H(UV) = a(U) H(V) + b(U)
// with H(W)=b(W). Compute a,b once per row and b once per column.
// The inverse table accounts for every cancellation at a word boundary.
namespace affine {
struct Entry{uint32_t a,b;};
constexpr uint32_t mix(uint32_t x){
  x+=0x9e3779b9u;
  x=(x^(x>>16))*0x7feb352du;
  x=(x^(x>>15))*0x846ca68bu;
  return x^(x>>16);
}
constexpr auto build(){
  std::array<Entry,2048> transforms{};
  for(int i=1;i<1024;i++){
    uint32_t a=mix(i)|1u,b=mix(i+1024);
    uint32_t inv=1;
    for(int k=0;k<5;k++)inv*=2u-a*inv;
    transforms[i]={a,b};
    transforms[2048-i]={inv,-inv*b};
  }
  transforms[0]=transforms[1024]={1u,0u};
  return transforms;
}
inline constexpr auto maps=build();
template<bool Row> inline Entry image(Word w){
  Entry v{1,0};
  for(int t=w.n;t;){
    const auto& g=maps[uint32_t(w[--t])&2047u];
    if(Row)v.a*=g.a;
    v.b=g.a*v.b+g.b;
  }
  return v;
}
inline int split(Word a,Word b){
  int k=0;
  while(k<a.n&&k<b.n&&a[a.n-1-k]==-b[k])++k;
  return k;
}
}
class Aliases {
 static constexpr int Rows=128, Cols=512, Cells=16384, Hash=32768;
 struct Node {
   int leader,next,mate;
   int row,col;
   bool seen;
 };
 Node a[Cells];
 // Only non-singletons mutate. Save each endpoint exactly once when
 // it leaves its singleton. Cached coordinates survive inherited().
 int initialized=0,rowCount=0,dirtyCount=0;
 uint16_t dirty[Cells];
 int size[Cells],labels[Cols],order[Cols],bucket[Hash];
 uint32_t keys[Cells];
 bool extra[Cols];
 int f[Rows],incoming[Rows],links[Cols],mates[Rows];
 int n,m,threshold,need,budget;
 bool square;
 // Omit relators: equality of freely reduced products is sufficient.
 static bool equal(Word A,Word B,int k,Word X,Word Y,int t) {
    int len=A.n+B.n-2*k;
    if(len!=X.n+Y.n-2*t)return false;
    for(int s=0;s<len;s++){
      int p=s<A.n-k?A[s]:B[s-A.n+2*k];
      int q=s<X.n-t?X[s]:Y[s-X.n+2*t];
      if(p!=q)return false;
    }
    return true;
 }
 bool join(int x,int y) {
    int i=a[x].leader,j=a[y].leader;
    if(i==j)return false;
    if(a[x].next==x)dirty[dirtyCount++]=x;
    if(a[y].next==y)dirty[dirtyCount++]=y;
    if(size[i]<size[j])std::swap(i,j);
    if((size[i]+=size[j])>(n&~1))return true;
    int u=i;
    do{
      extra[a[u].col]=true;
      int v=j;
      do{
        if(a[v].row==a[u].row||a[v].col==a[u].col)return true;
        v=a[v].next;
      }while(v!=j);
      u=a[u].next;
    }while(u!=i);
    int v=j;
    do{
      extra[a[v].col]=true;
      a[v].leader=i;
      v=a[v].next;
    }while(v!=j);
    std::swap(a[i].next,a[j].next);
    return false;
 }
 // Partial eligibility is forced unless it can still extend to the
 // disjoint union of transpositions, with one optional leaf for odd n.
 bool eligible(int dup) {
    if((n&1)&&need<=2)return true;
    if(dup>(n&1))return true;
    for(int leaf=(n&1)?0:-1;leaf<((n&1)?n:0);leaf++){
       std::fill_n(mates,n,-1);
       bool ok=true;
       for(int p=0;p<n;p++){
         const int q=f[p];
         if(q<0||p==leaf)continue;
         if(q==leaf||(mates[p]>=0&&mates[p]!=q)||(mates[q]>=0&&mates[q]!=p)){ok=false;break;}
         mates[p]=q;mates[q]=p;
       }
       if(ok)return false;
    }
    return true;
 }
 int inc(int p,int q,int j) {
    int b=links[j]++,c=incoming[q]++;
    f[p]=q;
    return (b==0?0:b==1?34:square?28:14)
         + (c==0?0:c==1?(square?5:21):2)
         + (f[q]==p?(square?116:8):0);
 }
 bool check(int base,int p,int score,int dup,const uint16_t* cycle=nullptr) {
    auto next=[&](int i){return cycle?int(cycle[i]):a[i].next;};
    if(!budget)return false;
    while(p<n&&next(base+p)==base+p)++p;
    if(p==n){
      --budget;
      return score>threshold&&eligible(dup);
    }
    int x=base+p;
    // The mate of each cell can be chosen independently since two
    // different rows in this column have distinct products.
    for(int y=next(x);y!=x&&budget;y=next(y)){
      const int j=cycle?y/n:a[y].col,q=cycle?y%n:a[y].row;
      int v=inc(p,q,j);
      bool pass=check(base,p+1,score+v,dup+(incoming[q]>1),cycle);
      f[p]=-1;
      --incoming[q];--links[j];
      if(pass)return true;
    }
    return false;
 }
 // Process all deterministic choices once per column. Removing these
 // single-choice levels preserves both DFS order and its leaf budget.
 int multiple[Rows],forced[Rows];
 template<bool Parent>
 bool options(int base,int i,int count,int score,int dup,const uint16_t* cycle){
    if(i==count){
       --budget;
       return score>threshold&&eligible(dup);
    }
    int p=multiple[i],x=base+p;
    auto next=[&](int t){return Parent?int(cycle[t]):a[t].next;};
    for(int y=next(x);y!=x&&budget;y=next(y)){
       int j=Parent?y/n:a[y].col,q=Parent?y%n:a[y].row;
       int v=inc(p,q,j);
       bool pass=options<Parent>(base,i+1,count,score+v,dup+(incoming[q]>1),cycle);
       f[p]=-1;
       --incoming[q];--links[j];
       if(pass)return true;
    }
    return false;
 }
 template<bool Parent>
 bool scan(int base,const uint16_t* cycle=nullptr){
    budget=64;
    if(n<16)return check(base,0,0,0,cycle);
    auto next=[&](int t){return Parent?int(cycle[t]):a[t].next;};
    int fixed=0,count=0,score=0,dup=0;
    for(int p=0;p<n;p++){
       int x=base+p,y=next(x);
       if(x==y)continue;
       if(next(y)!=x){multiple[count++]=p;continue;}
       int j=Parent?y/n:a[y].col,q=Parent?y%n:a[y].row;
       score+=inc(p,q,j);dup+=incoming[q]>1;
       forced[fixed++]=p;
    }
    // Maximal additions per choice: 34 + 5 + 116 for a square,
    // 34 + 21 + 8 otherwise. The score is independent of order.
    bool bad=score+(square?155:63)*count>threshold&&
             options<Parent>(base,0,count,score,dup,cycle);
    for(int i=0;i<fixed;i++){
       int p=forced[i],y=next(base+p);
       --links[Parent?y/n:a[y].col];--incoming[f[p]];f[p]=-1;
    }
    return bad;
 }
 bool greedy(int active) {
    // Reconstruct the BFS traversal independently of the DFS pivot order.
    std::fill_n(labels,active,-1);
    order[0]=labels[0]=0;
    int used=1;
    for(int i=0;i<used;i++)for(int p=0;p<n;p++){
      int x=order[i]*n+p,y=a[x].mate;
      if(y<0)return false;
      if(a[x].seen)continue;
      int j=a[y].col,code=(labels[j]<0?used:labels[j])*n+a[y].row;
      if(i)for(int z=a[x].next;z!=x;z=a[z].next){
         if(z==y||a[z].seen)continue;
         int b=labels[a[z].col];
         if((b<0?used:b)*n+a[z].row<code)return true;
      }
      a[x].seen=a[y].seen=true;
      if(labels[j]<0){labels[j]=used;order[used++]=j;}
    }
    return false;
 }
public:
 // Parent classes are circular lists. A prospective pairing splices
 // two lists. Only the columns of their union can obtain new scores.
 // Restore the two pointers before examining another sibling.
 bool inherited(int n_,int m_,int active,int x,int y,uint16_t *next,int rank){
    n=n_;m=m_;square=n==m;need=(3*n+m-1)/m;threshold=rank;
    for(int u=next[x];u!=x;u=next[u])if(u==y)return false;
    int count=1,u=x;
    do{
       ++count;int v=y;
       do{
          if(v/n==u/n||v%n==u%n)return true;
          v=next[v];
       }while(v!=y);
       u=next[u];
    }while(u!=x);
    for(int v=next[y];v!=y;v=next[v])++count;
    if(count>(n&~1))return true;
    std::swap(next[x],next[y]);
    std::fill_n(f,n,-1);std::fill_n(incoming,n,0);std::fill_n(links,active,0);
    bool bad=false;
    do{
       if(scan<true>(u/n*n,next)){bad=true;break;}
       u=next[u];
    }while(u!=x);
    std::swap(next[x],next[y]);
    return bad;
 }
 // If two reduced products coincide, then either their nonempty row
 // prefixes start with the same letter, or one row disappears entirely.
 // In the latter case the other column has the hash H(A_q^-1 X).
 // All candidates still go through the ordinary exact comparison.
 static bool candidates(int n,int active,const Word* A,const Word* B,
        const affine::Entry* row,uint64_t mark[][2],uint32_t* cols,int& count){
    int head[256],ends[256],next[Rows],prev[Rows],byhash[1024],link[Cols];
    std::fill_n(head,256,-1);std::fill_n(ends,256,-1);std::fill_n(byhash,1024,-1);
    auto slot=[](uint32_t h){return int((h*0x9e3779b9u)>>22);};
    for(int i=0;i<active;i++){
        if(B[i].n>1024)return false;
        uint32_t h=cols[i]=affine::image<false>(B[i]).b;
        int j=slot(h);
        for(int d=byhash[j];d!=-1;d=link[d])if(cols[d]==h)return false;
        link[i]=byhash[j];byhash[j]=i;
    }
    uint32_t inverse[Rows];
    uint64_t many[2]={};
    int empty=-1;
    auto put=[](uint64_t* r,int p){r[p>>6]|=uint64_t(1)<<(p&63);};
    for(int p=0;p<n;p++){
        if(!A[p].n){if(empty!=-1)return false;empty=p;put(many,p);continue;}
        if(A[p].n>1024)return false;
        uint32_t z=1,a=row[p].a;
        for(int j=0;j<5;j++)z*=2-a*z;
        inverse[p]=z;
        const int x=unsigned(A[p][0])&255;
        const int y=unsigned(-A[p][A[p].n-1])&255;
        if(head[x]>=0){put(many,p);put(many,head[x]);}
        next[p]=head[x];head[x]=p;
        prev[p]=ends[y];ends[y]=p;
    }
    if(__builtin_popcountll(many[0])+__builtin_popcountll(many[1])>n/2)return false;
    for(int i=0;i<active;i++){mark[i][0]=many[0];mark[i][1]=many[1];}
    for(int i=0;i<active;i++){
        auto v=B[i];
        auto expose=[&](int p){
            put(mark[i],p);
            if(A[p].n==v.n)return;
            uint32_t h=row[p].a*cols[i]+row[p].b;
            const int x=unsigned(v[A[p].n])&255;
            for(int q=head[x];q!=-1;q=next[q]){
                uint32_t g=inverse[q]*(h-row[q].b);
                for(int d=byhash[slot(g)];d!=-1;d=link[d])if(cols[d]==g)put(mark[d],q);
            }
        };
        if(empty>=0)expose(empty);
        if(v.n)for(int p=ends[unsigned(v[0])&255];p!=-1;p=prev[p])
            if(A[p].n<=v.n&&affine::split(A[p],v)==A[p].n)expose(p);
    }
    count=0;
    for(int i=0;i<active;i++)count+=__builtin_popcountll(mark[i][0])+__builtin_popcountll(mark[i][1]);
    return true;
 }
 bool prune(int n_,int m_,int active,const Word* A,const Word* B,
            const int32_t* edges,int depth,int rank,const int *equiv=nullptr,
            const int *diff=nullptr,std::vector<uint16_t> *known=nullptr,const std::vector<int>* sparseDiff=nullptr) {
    if(n_<3||n_>Rows||m_<n_||m_>Cols||active<2||active>m_||
       n_*active>Cells||depth<n_||((!A||!B)&&!diff)||!edges)return false;
    n=n_;m=m_;square=n==m;need=(3*n+m-1)/m;threshold=rank;
    const int len=n*active;

    std::fill_n(extra,active,false);
    if(n!=rowCount){initialized=0;rowCount=n;}
    else for(int i=0;i<dirtyCount;i++){
       int x=dirty[i];
       a[x].leader=a[x].next=x;a[x].mate=-1;a[x].seen=false;size[x]=1;
    }
    dirtyCount=0;
    for(int i=initialized,x=i*n;i<active;i++)for(int p=0;p<n;p++,x++){
       a[x]={x,x,-1,p,i,false};size[x]=1;
    }
    initialized=std::max(initialized,active);
    for(int k=0;k<depth;k++){
       auto e=edges+4*k;
       int x=e[0]*n+e[2],y=e[1]*n+e[3];
       dirty[dirtyCount++]=x;dirty[dirtyCount++]=y;
       a[x].next=a[x].mate=y;a[y].next=a[y].mate=x;
       a[y].leader=x;size[x]=2;
    }
    affine::Entry row[Rows];
    if(A&&B)for(int p=0;p<n;p++)if(A[p].n<=1024)row[p]=affine::image<true>(A[p]);
    bool any=false;
    if(A&&B){
      int count=len,slots=32;
      uint64_t mark[Cols][2];uint32_t cols[Cols];
      bool sparse=n>=16&&len>=480&&candidates(n,active,A,B,row,mark,cols,count);
      while(slots<2*count)slots*=2;
      std::fill_n(bucket,slots,-1);
      auto checkOne=[&](int i,int p,uint32_t col){
         int x=n*i+p;
         Word u=A[p],v=B[i];
         if(u.n+v.n>1024)return false;
         uint32_t h=row[p].a*col+row[p].b;
         const int mask=slots-1;
         int b=int(h^(h>>16))&mask;
         for(;;b=(b+1)&mask){
           int y=bucket[b];
           if(y<0){bucket[b]=x;keys[x]=h;break;}
           if(keys[y]!=h)continue;
           // An equal key in this class may skip a proof opportunity.
           // Every merge of different classes still requires exact equality.
           if(a[x].leader==a[y].leader)break;
           Word w=A[a[y].row],z=B[a[y].col];
           if(!equal(u,v,affine::split(u,v),w,z,affine::split(w,z)))continue;
           any=true;
           if(join(x,y))return true;
           break;
         }
         return false;
      };
      for(int i=0;i<active;i++){
        if(sparse){
            for(int w=0;w<2;w++){
                uint64_t bits=mark[i][w];
                while(bits){
                    int p=64*w+__builtin_ctzll(bits);
                    if(checkOne(i,p,cols[i]))return true;
                    bits&=bits-1;
                }
            }
        }else if(B[i].n<=1024){
            uint32_t col=affine::image<false>(B[i]).b;
            for(int p=0;p<n;p++)if(checkOne(i,p,col))return true;
        }
      }
    }
    return finish(active,known,equiv,diff,any,false,sparseDiff);
 }
 // Only valid immediately after prune() on the same prefix. Carry
 // forward the exact partition and add the difference equalities.
 bool append(int active,const int *diff,std::vector<uint16_t>* known,const std::vector<int>* sparseDiff=nullptr){
    return finish(active,known,nullptr,diff,false,true,sparseDiff);
 }
private:
 // The four matched pairs can be chosen from *known product*
 // classes, even when they are not current DFS edges. Distinct
 // component leaders suffice. Any chosen pair can be removed from
 // its even class independently. No arbitrary hash equality is used.
 bool forcedDoubleTriangle(int active)const{
    unsigned triple=0;
    uint64_t set[12]{};
    for(int i=0;i<active;++i)
        for(int p=0;p<5;++p)set[i]|=uint64_t(1)<<a[i*5+p].leader;
    for(int i=0;i<active;++i)for(int j=0;j<i;++j){
        uint64_t both=set[i]&set[j];
        if(!(both&(both-1)))continue;
        // Each common product forces a distinct row in each column.
        // At most two are possible, and those must use three rows.
        if(__builtin_popcountll(both)>2)return true;
        unsigned left=0,right=0;
        for(int p=0;p<5;++p){
            if((both>>a[5*i+p].leader)&1)left|=1u<<p;
            if((both>>a[5*j+p].leader)&1)right|=1u<<p;
        }
        if(__builtin_popcount(left|right)==4)return true;
        if(__builtin_popcount(left|right)==3){
            unsigned code=left|right|((left&right)<<5);
            if(triple&&code!=triple)return true;
            triple=code;
        }
        for(int k=0;k<active;++k)if(k!=i&&k!=j){
            uint64_t x=set[i]&set[k],y=set[j]&set[k];
            // Two disjoint pairs of products allow both double links
            // to be selected at once (proofs/adjacent).
            if(__builtin_popcountll(x&~both)>=2||__builtin_popcountll(y&~both)>=2)return true;
            if(!x||!y)continue;
            for(;x;x&=x-1){
                uint64_t u=x&-x;
                for(uint64_t f=y&~u;f;f&=f-1){
                    uint64_t rest=both&~(u|(f&-f));
                    if(rest&(rest-1))return true;
                }
            }
        }
    }
    return false;
 }
 bool finish(int active,std::vector<uint16_t>* known,const int *equiv,
             const int *diff,bool any,bool reused,const std::vector<int>* sparseDiff){
    const int len=n*active;
    for(auto table:{equiv,diff})if(table){
     if(table==diff&&sparseDiff){
       for(int i:*sparseDiff)if(a[i].leader!=a[table[i]].leader){
         any=true;
         if(join(i,table[i]))return true;
       }
       continue;
     }
     for(int i=0;i<len;++i){
      int j=table[i];
      if(j>=0&&a[i].leader!=a[j].leader){
        any=true;
        if(join(i,j))return true;
      }
    }
    }
    if(!any)return false;
    if(reused)for(int i=0;i<dirtyCount;++i)a[dirty[i]].seen=false;
    if(greedy(active))return true;
#ifdef KAP_DERIVED_BOUNDS64
    if(n==5&&m==12&&active<=12&&forcedDoubleTriangle(active))return true;
#endif
    std::fill_n(f,n,-1);std::fill_n(incoming,n,0);std::fill_n(links,active,0);
    if(threshold<0){
       threshold=0;
       for(int p=0;p<n;p++){
         const int y=a[p].mate;
         if(y<0)return false;
         threshold+=inc(p,a[y].row,a[y].col);
       }
       std::fill_n(f,n,-1);std::fill_n(incoming,n,0);std::fill_n(links,active,0);
    }
    for(int i=0;i<active;i++)if(extra[i]){
      if(scan<false>(i*n))return true;
    }
    if(known){
       known->resize(len);
       if(dirtyCount<len/3){
           for(int i=0;i<len;i++)(*known)[i]=i;
           for(int i=0;i<dirtyCount;i++){int x=dirty[i];(*known)[x]=a[x].next;}
       }else for(int i=0;i<len;i++)(*known)[i]=a[i].next;
    }
    return false;
 }
};
} // namespace kap
