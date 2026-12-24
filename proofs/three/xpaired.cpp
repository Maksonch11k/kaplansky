#include <set>
#include <array>
#include "base.hpp"
using U=uint64_t;
struct Trie{
 vector<vector<pair<int,int>>> t{{}};
 int n;
 int load(int s,int p,int q,int copies){
  int count=0;U g;
  set<array<int,10>> plans;
  while(cin>>g){
    ++count;
    int deg[10]={};
    array<int,10> code{};
    vector<pair<int,int>> opt;
    for(int k=1;k<n;k++){
      int pos=n*(n-1)/2-k*(k+1)/2;
      int m=(g>>pos)&((1<<k)-1);
      assert(m&&unsigned(__builtin_popcount(m))<=4);
      code[k]=m;
      for(int a=m;a;a&=a-1){
        int i=__builtin_ctz(a);
        ++deg[i];++deg[k];
        if(int(i==s)+int(i==p)+int(i==q)+int(k==s)+int(k==p)+int(k==q)>=2)opt.emplace_back(i,k);
      }
    }
    for(int mask=0;mask<(1<<opt.size());mask++)if(__builtin_popcount(mask)==copies){
      auto path=code;int total[10];copy_n(deg,n,total);
      bool ok=true;
      for(int m=mask;m;m&=m-1){
        auto [i,k]=opt[__builtin_ctz(m)];
        path[k]|=1<<(10+i);
        if(++total[i]>4||++total[k]>4)ok=false;
      }
      if(ok)plans.insert(path);
    }
  }
  for(auto& path:plans){
    int u=0;
    for(int k=1;k<n;k++){
      int m=path[k];
      if(t[u].empty()||t[u].back().first!=m){
        t[u].push_back({m,int(t.size())});
        t.emplace_back();
      }
      u=t[u].back().second;
    }
  }
  return plans.size();
 }
} trie;
struct Core:Audit{
 int n,s,p,q,copies,used[12]{},paired[44]{};
 long levels[12]{},countZ=0,finals=0,nodes=0;
 clock_t begin;
 double cap;
 void prepare(int k){
   for(int a=0;a<4;a++){
     W v;if(a&2)v.put(2);if(a&1){v.put(1);if(k==s)v.put(1);if(k==p)v.put(1);if(k==q)v.put(1);}
     P[4*k+a].product(v,B[k]);
   }
   if(k==s){W f;f.put(1);B[9].product(f,B[k]);}
   if(k==p){W f;f.put(1);if(k==s)f.put(1);B[10].product(f,B[k]);}
   if(k==q){W f;f.put(1);if(k==s)f.put(1);if(k==p)f.put(1);B[11].product(f,B[k]);}
 }
 void endgame(int k,U mask){
    ++countZ;
    if(!mask){++opens;return;}
    W tmp,v;
    for(auto m=mask;m;m&=m-1){
      int j=__builtin_ctzll(m);
      if(!k)A[4]=P[j];
      else v.product(A[4],B[k]);
      int len=eq.words.size();
      if(k){
        auto w=tmp.relation(v,P[j]);
        if(w.n&&eliminate(w))continue;
        if(w.n)eq.words.push_back(w);
      }
      endgame(k+1,mask^(1ull<<j));eq.words.resize(len);
    }
 }
 void terminal(){
    ++finals;
    U mask=0;for(int i=0;i<n;i++)mask|=U(15^used[i])<<(4*i);
    if(n==9){
      assert(__builtin_popcountll(mask)==12);
      endgame(0,mask);
    }else{
      cout<<n<<" "<<s<<" "<<p<<" "<<q<<" "<<mask;
      for(int i=0;i<4*n;i++)if(!(mask>>i&1)&&paired[i]>i)cout<<" "<<i<<" "<<paired[i];
      cout<<'\n';
    }
 }
 void attach(int k,int m,int node){
   if(!m){dfs(k+1,node);return;}
   int i=__builtin_ctz(m);
   for(auto a=m&1023;a;a&=a-1){
     int q=__builtin_ctz(a);
     if(__builtin_popcount(used[i])<__builtin_popcount(used[q]))i=q;
   }
   for(int a=0;a<4;a++)if(!(used[i]>>a&1)){
     if(k==1&&!used[k]&&(a&2))continue;
     if(n==9&&(s>=3||copies>0)&&k==1&&!used[k]&&(a&1))continue;
     int u=i*4+a;
     for(int b=(a^2)&2;b<((a^2)&2)+2;b++)if(!(used[k]>>b&1)){
       int v=4*k+b;W z;
       int cnt=eq.words.size();
       if(!used[k]){
         W f;if(b&2)f.put(2);if(b&1){f.put(1);if(k==s)f.put(1);if(k==p)f.put(1);if(k==q)f.put(1);}
         B[k].invprod(f,P[u]);prepare(k);
         bool bad=false;
         for(int j=0;j<k;j++){
           if(B[j].equal(B[k])||P[4*j+1].equal(B[k])||P[4*k+1].equal(B[j]))bad=true;
           if((s==k&&B[9].equal(B[j]))||(s==j&&B[9].equal(B[k])))bad=true;
           if((p==k&&B[10].equal(B[j]))||(p==j&&B[10].equal(B[k])))bad=true;
           if((q==k&&B[11].equal(B[j]))||(q==j&&B[11].equal(B[k])))bad=true;
         }
         if(bad)continue;
       }else{
         auto w=z.relation(P[u],P[v]);
         if(w.n&&eliminate(w))continue;
         if(w.n)eq.words.push_back(w);
       }
       used[i]|=1<<a;used[k]|=1<<b;
       paired[u]=v;paired[v]=u;
       attach(k,m^(1<<((m>>(10+i)&1)?10+i:i)),node);
       used[i]^=1<<a;used[k]^=1<<b;
       eq.words.resize(cnt);
     }
   }
 }
 void dfs(int k,int node){
   if((++nodes%16384)==0&&cap>0&&double(clock()-begin)>cap*CLOCKS_PER_SEC)throw 1;
   ++levels[k];
   if(k==n){terminal();return;}
   for(auto [m,v]:trie.t[node])attach(k,m,v);
 }
 void solve(int mark,int lim){
   n=trie.n;s=mark;r=eq.r=2;cap=lim;
   begin=clock();
   prepare(0);bool done=true;
   try{dfs(1,0);}catch(int){done=false;}
   cerr<<n<<" "<<mark<<" "<<p<<" "<<q<<" "<<copies<<" "<<done<<" "<<trials<<" "<<hits<<" "<<finals<<" "<<countZ<<" "<<opens<<" "<<double(clock()-begin)/CLOCKS_PER_SEC;
   for(int i=1;i<=n;i++)cerr<<" "<<levels[i];cerr<<endl;
 }
};
int main(int argc,char**argv){
 trie.n=atoi(argv[1]);int s=atoi(argv[2]),p=atoi(argv[3]),q=atoi(argv[4]),h=atoi(argv[5]);
 int plans=trie.load(s,p,q,h);cerr<<"plans "<<plans<<" trie "<<trie.t.size()<<endl;
 auto c=make_unique<Core>();c->p=p;c->q=q;c->copies=h;c->solve(s,atoi(argv[6]));
}
