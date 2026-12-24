#define main pilot
#include "../six/cubic.cpp"
#undef main
using U=uint64_t;
#include "../six/reduce.hpp"
struct Blocks:Search{
 Proof2 proof; int goal=6; long shorts=0;

 U canonical(Word w){
    U u=memo.pack3(w);if(!u)return 0;
    int n=w.n*3;U t=1ull<<n,b=t-1;
    u&=b;U v=0;
    for(int j=0;j<w.n;++j)v=v*8+6-((u>>(3*j))&7);
    U z=b;
    for(int j=0;j<w.n;++j){
       z=min(z,min(u,v));
       u=((u<<3)&b)|(u>>(n-3));
       v=((v<<3)&b)|(v>>(n-3));
    }
    return t|z;
 }
 struct Current{U id;EquationCache::Key key;bool ok;};
 Current saved[35]={{0,{},true}};
 static bool insert(EquationCache::Key& k,U u){
    if(!u||k.f)return false;
    if(u>k.a)swap(u,k.a);
    if(u>k.b)swap(u,k.b);
    if(u>k.c)swap(u,k.c);
    if(u>k.d)swap(u,k.d);
    if(u>k.e)swap(u,k.e);
    k.f=u;return true;
 }
 bool reject(Word w,Current next){
    if(next.ok){
      int h=memo.lookup(next.key);if(h>=0)return h;
      if(memo.subset(next.key))return true;
    }
    ++trials;int n=eq.words.size();bool bad=false;
    if(n>=2&&n<=7&&w.n<=64){
       Word words[8];copy_n(eq.words.begin(),n,words);words[n]=w;
       bad=triple.solve<true,true,true>(words,n+1,3072,true);
    }
    if(!bad){int r=eng.impose(eq,w);if(r==3)r=eng.certificate(true);bad=r>0;}
    if(next.ok)memo.save(next.key,bad);
    return bad;
 }

 int adj[12]{},twin[12]{},paired[60]{};
 W A[5];int active=0,probes=0,roots=0;
 int slots[6]={0,3,4,7,8,9};
 Proof2 hTest;
 bool has(int i,int j){return adj[i]>>j&1;}
 bool legal(int u,int v){
   int i=u/5,j=v/5;
   if(i==j||u%5==v%5)return false;
   if(has(i,j)){
     if(twin[i]||twin[j]||(adj[i]&adj[j]))return false;
     bool ok=false;
     for(int k=5*i;k<5*i+5;k++)if(paired[k]>=0&&paired[k]/5==j)
       if(k%5==v%5||paired[k]%5==u%5)ok=true;
     return ok;
   }
   return !(adj[i]&twin[j])&&!(adj[j]&twin[i]);
 }
 bool install(int k){
   for(int i=0;i<k;i++)if(b[i].same(b[k]))return false;
   for(int j=0;j<5;j++){
     W &w=P[5*k+j];w.n=0;w.append(A[j]);w.append(b[k]);
     if(k>=2&&(w.n==0||(w.n==1&&w.v[0]==1)))return false;
   }
   return true;
 }
 W b[12];
 void extend(int k,U mask,int u,int v){
   int i=u/5,j=v/5;
   bool dub=has(i,j);
   int &a=dub?twin[i]:adj[i],&d=dub?twin[j]:adj[j];
   a|=1<<j;d|=1<<i;paired[u]=v;paired[v]=u;
   dfs(k,mask);
   paired[u]=paired[v]=-1;a^=1<<j;d^=1<<i;
 }
 bool projection(Word w){
    int seen=0;for(int a:w)seen|=1<<abs(a);
    if((seen&12)==12||w.n>31)return false;
    int32_t v[32];for(int j=0;j<w.n;j++)v[j]=abs(w[j])==3?w[j]>0?2:-2:w[j];
    ++probes;
    return hTest.chart.lookup({v,w.n}).id[0]==0;
 }
 void dfs(int k,U mask){
    ++work[k];
    if((++calls%1024)==0&&cap>0&&clock()-began>cap*CLOCKS_PER_SEC)throw 1;
    if(!mask){if(k==12)++opens;else ++shorts;return;}
    bool shifted=false;
    if(proof.install(eq,shifted))return;
    int i=-1,best=100000;
    for(U t=mask;t;t&=t-1){
      int j=__builtin_ctzll(t);
      int len=P[j].n;
      if(shifted&&proof.sub.transform(proof.tmp,{P[j].v,P[j].n}))len=proof.tmp.n;
      int score=5*len;
      if(score<best)best=score,i=j;
    }
    mask^=1ull<<i;
    W tmp;U candidates=0;U ids[60];int q=0,d=eq.words.size();
    for(U u=mask;u;u&=u-1){
       int j=__builtin_ctzll(u);
       if(!legal(i,j))continue;
       Word w=tmp.relation(P[i],P[j]);
       U code=canonical(w);bool forced=!w.n;
       if(code)for(int r=d;r;r--)if(code==saved[r].id)forced=true;
       if(forced){extend(k,mask^(1ull<<j),i,j);return;}
       if(projection(w))continue;
       if(shifted){
          int r=proof.reject(w,eng);
          if(r==2){extend(k,mask^(1ull<<j),i,j);return;}
          if(r==1)continue;
          if(r<0)shifted=false;
       }
       if(code&&find(ids,ids+q,code)!=ids+q)continue;
       ids[q++]=code;candidates|=1ull<<j;
    }
    int z=0;
    for(U u=candidates;u;u&=u-1){
       int j=__builtin_ctzll(u);U code=ids[z++];
       Current next=saved[d];next.id=code;
       next.ok=next.ok&&insert(next.key,code);
       Word w=tmp.relation(P[i],P[j]);
       if(!shifted&&reject(w,next))continue;
       saved[d+1]=next;eq.words.push_back(w);
       extend(k,mask^(1ull<<j),i,j);eq.words.pop_back();
    }
    if(k==12)return;
    for(int row=0;row<5;row++)if(row!=i%5){
       int j=5*k+row;
       b[k].n=0;
       for(int s=A[row].n;s;s--)b[k].put(-A[row].v[s-1]);
       b[k].append(P[i]);
       if(!install(k))continue;
       extend(k+1,mask|((31ull^(1ull<<row))<<(5*k)),i,j);
    }
 }
 int label[6]{};
 void start(int p,U mask){
   if(p==6){++active;dfs(8,mask);return;}
   int i=slots[p],k=p+2;
   for(int r=0;r<5;r++)if(r!=i%5&&(p>=3||r==label[p])){
      if(p==3&&getenv("R")&&r!=atoi(getenv("R")))continue;
      if(p==4&&getenv("S")&&r!=atoi(getenv("S")))continue;
      if(p==5&&getenv("T")&&r!=atoi(getenv("T")))continue;
      b[k].n=0;
      for(int s=A[r].n;s;s--)b[k].put(-A[r].v[s-1]);b[k].append(P[i]);
      if(!install(k))continue;
      label[p]=r;adj[i/5]|=1<<k;adj[k]|=1<<(i/5);paired[i]=5*k+r;paired[5*k+r]=i;
      start(p+1,mask|((31ull^(1ull<<r))<<(5*k)));
      paired[i]=paired[5*k+r]=-1;adj[i/5]^=1<<k;adj[k]^=1<<(i/5);
   }
 }
 void solve(int id,int a,int d,int f){
   began=clock();eq.r=3;
   A[0].put(-1);A[2].put(1);A[3].put(2);A[4].put(3);
   b[1].put(1);assert(install(0));assert(install(1));
   fill_n(paired,60,-1);paired[1]=5;paired[5]=1;paired[2]=6;paired[6]=2;
   adj[0]=twin[0]=2;adj[1]=twin[1]=1;
   label[0]=a;label[1]=d;label[2]=f;
   bool done=true;
   try{start(0,0);}catch(int){done=false;}
   cout<<id<<" "<<done<<" "<<active<<" "<<calls<<" "<<trials<<" "<<proof.work<<" "<<probes<<" "<<opens<<" "<<shorts<<" "<<double(clock()-began)/CLOCKS_PER_SEC;
   for(int i=8;i<=12;i++)cout<<" "<<work[i];cout<<endl;
 }
};
int main(int argc,char**argv){
 int id,a,b,c;
 while(cin>>id>>a>>b>>c){
   if(argc>=3&&id!=atoi(argv[2]))continue;
   auto s=make_unique<Blocks>();s->cap=atoi(argv[1]);s->solve(id,a,b,c);
 }
}
