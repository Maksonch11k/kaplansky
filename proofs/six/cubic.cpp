#include "tail.hpp"
#include <iostream>
#include <cassert>
#include <ctime>
using namespace kap;
using namespace std;
struct W{
 int n=0,v[160];
 void put(int x){if(!x)return;if(n&&v[n-1]==-x)--n;else{assert(n<160);v[n++]=x;}}
 void append(const W &w){for(int i=0;i<w.n;i++)put(w.v[i]);}
 bool same(const W&w)const{return n==w.n&&!memcmp(v,w.v,n*4);}
 Word relation(const W&a,const W&b){n=0;append(a);for(int i=b.n;i;)put(-b.v[--i]);return Engine::root({v,n});}
};
struct Search{
 // B slots: 0=1,1=t,2=z. D slots: 3=1,4=1,5=x. Letters t=1,x=2,z=3.
 int shift[6]={0,1,3,0,0,2};
 int kinds[2][3]={{0,1,3},{2,4,5}};
 int maxB=0,d=0;
 int tp[32],l[32],mate[96],type[96],used[6]{},V[2]{},remain[2]{};
 unsigned adj[32]{};
 W val[32],P[96];
 long calls=0,opens=0,trials=0,work[35]{};
 Engine eng;Engine::Basis eq;EquationCache memo;
 TrialTable<3,3072> triple;
 double cap=2;clock_t began;
 bool eliminate(Word w){
    EquationCache::Key key;
    bool ok=EquationCache::extend(key,w,3);
    for(auto v:eq.words)if(ok)ok=EquationCache::extend(key,v,3);
    if(ok){
      auto g=memo.lookup(key);if(g>=0)return g;
      if(memo.subset(key))return true;
    }
    ++trials;bool bad=false;int n=eq.words.size();
    if(n>=2&&n<=7&&w.n<=64){
      Word words[8];copy_n(eq.words.begin(),n,words);words[n]=w;
      bad=triple.solve<true,true,true>(words,n+1,3072,true);
    }
    if(!bad){int r=eng.impose(eq,w);if(r==3)r=eng.certificate(true);bad=r>0;}
    if(ok)memo.save(key,bad);
    return bad;
 }
 int side(int i){return i>=3;}
 int group(int i){return i==2||i>3;}
 int span(int i){
    int len=1;
    while(true){
      int j=3*(i/3)+(type[i]<2?1-i%3:3-i%3);
      if(mate[j]<0||tp[mate[j]/3]!=tp[i/3])return len;
      ++len;if(len>32)return 100;
      i=mate[j];
    }
 }
 void activate(int k,int a,const W& v){
    val[k]=v;tp[k]=a;
    for(int r=0;r<3;r++){
       int i=3*k+r;type[i]=3*a+r;
       mate[i]=-1;P[i].n=0;P[i].put(shift[type[i]]);P[i].append(v);
    }
    ++V[a];
 }
 void join(int i,int j,int h){
    int x=i/3,y=j/3;
    if(tp[x]==tp[y])remain[tp[x]]-=h;
    adj[x]^=1u<<y;adj[y]^=1u<<x;
    mate[i]=h>0?j:-1;mate[j]=h>0?i:-1;
 }
 void dfs(int k){
    ++work[k];
    if((++calls%512)==0 && cap>0&&clock()-began>cap*CLOCKS_PER_SEC)throw 1;
    int i=-1,best=100000;
    int avail[6]{};
    for(int a=0;a<3*k;a++)if(mate[a]<0)avail[type[a]]++;
    for(int a=0;a<3*k;a++)if(mate[a]<0){
       int c=type[a],cost=P[a].n*2;
       int cnt=0;
       for(int t:kinds[group(c)])if(t!=c){
          int b=side(t);
          if(side(c)==b&&(!remain[b]||(b==0&&span(a)>=maxB)))continue;
          cnt+=avail[t]+8*(V[b]<(b?d:12));
       }
       if(!cnt)return;
       cost+=cnt;
       if(cost<best)best=cost,i=a;
    }
    if(i<0){if(k==d+12)opens++;return;}
    int c=type[i];W tmp;
    for(int t:kinds[group(c)])if(t!=c){
       int b=side(t);bool local=side(c)==b;
       if(local&&(!remain[b]||(b==0&&span(i)>=maxB)))continue;
       for(int j=t%3;j<3*k;j+=3)if(type[j]==t&&mate[j]<0&&i/3!=j/3&&!(adj[i/3]>>(j/3)&1)){
          if(local&&span(i)+span(j)>(b?d-5:maxB))continue;
          Word w=tmp.relation(P[i],P[j]);
          if(w.n&&eliminate(w))continue;
          if(w.n)eq.words.push_back(w);
          join(i,j,1);dfs(k);join(i,j,-1);
          if(w.n)eq.words.pop_back();
       }
       if(V[b]==(b?d:12))continue;
       tmp.n=0;tmp.put(-shift[t]);tmp.append(P[i]);
       bool valid=true;
       for(int j=0;j<k;j++)if(tp[j]==b&&tmp.same(val[j]))valid=false;
       if(!valid)continue;
       activate(k,b,tmp);
       int j=3*k+t%3;
       join(i,j,1);dfs(k+1);join(i,j,-1);
       --V[b];
    }
 }
 void run(){
    began=clock();eq.r=3;
    remain[0]=12-d/2;remain[1]=d-6;
    W v;
    for(int i=0;i<maxB;++i){
       activate(i,0,v);if(i)join(3*i-2,3*i,1);
       v.put(1);
    }
    bool done=true;
    try{dfs(maxB);}catch(int){done=false;}
    cout<<d<<" "<<maxB<<" "<<(done?"complete":"unfinished")<<" "<<calls<<" "<<trials<<" "<<opens<<" "<<double(clock()-began)/CLOCKS_PER_SEC;
    for(int j=maxB;j<=12+d;j++)cout<<" "<<work[j];
    cout<<endl;
 }
};
int main(int argc,char**argv){
 for(int d=12;d<=20;d+=2)for(int m=13-d/2;m>=3;m--){
  if(argc>2&&d!=atoi(argv[2]))continue;
  if(argc>3&&m!=atoi(argv[3]))continue;
  auto s=make_unique<Search>();s->d=d;s->maxB=m;
  if(argc>1)s->cap=atof(argv[1]);
  s->run();
 }
 return 0;
}
