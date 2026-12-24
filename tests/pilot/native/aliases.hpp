#pragma once
#include <algorithm>
#include <cstdint>
// Include after kap::Word, OUTSIDE namespace kap.
// Call only in the all-stars canonical search. Rank is score(0), as in
// Turbo3 state.cjs. A negative argument recomputes it from edges[0..n).
namespace kap {
class Aliases {
 static constexpr int Rows=64, Cols=512, Cells=4096, Hash=8192;
 struct Node {
   int leader,next,mate,split;
   int row,col;
   bool seen;
 };
 Node a[Cells];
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
 bool check(int base,int p,int score,int dup) {
    if(!budget)return false;
    while(p<n&&a[base+p].next==base+p)++p;
    if(p==n){
      --budget;
      return score>threshold&&eligible(dup);
    }
    int x=base+p;
    // The mate of each cell can be chosen independently since two
    // different rows in this column have distinct products.
    for(int y=a[x].next;y!=x&&budget;y=a[y].next){
      const int j=a[y].col,q=a[y].row;
      int v=inc(p,q,j);
      bool pass=check(base,p+1,score+v,dup+(incoming[q]>1));
      f[p]=-1;
      --incoming[q];--links[j];
      if(pass)return true;
    }
    return false;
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
 bool prune(int n_,int m_,int active,const Word* A,const Word* B,
            const int32_t* edges,int depth,int rank) {
    if(n_<3||n_>Rows||m_<n_||m_>Cols||active<2||active>m_||
       n_*active>Cells||depth<n_||!A||!B||!edges)return false;
    n=n_;m=m_;square=n==m;need=(3*n+m-1)/m;threshold=rank;
    const int len=n*active;
    int slots=32;
    while(slots<2*len)slots*=2;
    std::fill_n(bucket,slots,-1);
    std::fill_n(extra,active,false);
    for(int i=0,x=0;i<active;i++)for(int p=0;p<n;p++,x++){
       a[x]={x,x,-1,0,p,i,false};size[x]=1;
    }
    for(int k=0;k<depth;k++){
       auto e=edges+4*k;
       int x=e[0]*n+e[2],y=e[1]*n+e[3];
       a[x].next=a[x].mate=y;a[y].next=a[y].mate=x;
       a[y].leader=x;size[x]=2;
    }
    bool any=false;
    for(int i=0,x=0;i<active;i++)for(int p=0;p<n;p++,x++){
       Word u=A[p],v=B[i];
       if(u.n+v.n>1024)continue; // skips only proof opportunities
       int k=0;
       while(k<u.n&&k<v.n&&u[u.n-1-k]==-v[k])++k;
       a[x].split=k;
       uint32_t h=2166136261u;
       for(int t=0;t<u.n-k;t++)h=(h^uint32_t(u[t]))*16777619u;
       for(int t=k;t<v.n;t++)h=(h^uint32_t(v[t]))*16777619u;
       const int mask=slots-1;
       int b=int(h^(h>>16))&mask;
       for(;;b=(b+1)&mask){
         int y=bucket[b];
         if(y<0){bucket[b]=x;keys[x]=h;break;}
         if(keys[y]!=h)continue;
         if(a[x].leader==a[y].leader)break;
         if(!equal(u,v,k,A[a[y].row],B[a[y].col],a[y].split))continue;
         any=true;
         if(join(x,y))return true;
         break;
       }
    }
    if(!any)return false;
    if(greedy(active))return true;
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
      budget=64;
      if(check(i*n,0,0,0))return true;
    }
    return false;
 }
};
} // namespace kap
