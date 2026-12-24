#define main pilot
#include "../six/cubic.cpp"
#undef main
using U=uint64_t;
#include "../six/reduce.hpp"
struct Blocks:Search{
 Proof2 proof; int goal=6;int branch=0,part=0; long shorts=0;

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
 int link[60],off[12];unsigned priority=0;
 unsigned key(int a,int flip){
   int L=length[a],pivot=L%2?L/2:1,mid=off[a]+4;
   auto slot=[&](int i){return link[mid+(flip?L-1-i:i)];};
   int center=slot(pivot);
   if(center<0)return 0;
   if(L%2&&((center-off[from[center]])%2!=flip))return 0;
   auto digit=[&](int i){
     int x=slot(i);if(x<0)return 0u;
     return unsigned(4*length[from[x]] + 2*((x-off[from[x]])%2^flip)+(wordClass[x]!=wordClass[center]));
   };
   unsigned code=digit(pivot);
   for(int i=0;i<L;i++)if(i!=pivot)code=(code<<5)+digit(i);
   return code;
 }
 bool dominates(int a){return key(a,0)>priority||key(a,1)>priority;}
 bool allowed(int a,int i,int j){
   if(maxB>5||wordClass[i]!=3&&wordClass[j]!=3)return true;
   int t=from[wordClass[i]==3?i:j];
   if(length[t]!=maxB)return true;
   if(t){
     if(!priority)return true;
     return !dominates(t);
   }
   for(int k=0;k<maxB;k++)if(link[4+k]<0)return true;
   priority=key(0,0);
   if(key(0,1)>priority)return false;
   if(maxB==2&&4*(goal-(12-goal))<2*(12-goal)&&priority<8*32)return false;
   for(int r=1;r<a;r++)if(length[r]==maxB&&dominates(r))return false;
   return true;
 }
 int which[60],adj[12]{},twin[12]{},sameX[12]{};
 bool forbidden(int i,int j){
   int u=which[i],v=which[j];
   return u==v||(twin[u]&adj[v])||(twin[v]&adj[u])||(wordClass[i]!=3&&wordClass[j]!=3&&(sameX[u]>>v&1));
 }
 void extend(int a,int n,U free,int i,int j){
   if(part&&(i==4||j==4)){
      int y=i==4?j:i,block=from[y],spot=y-off[block];
      assert(spot>=0&&spot<4);
      if(4*(length[block]-1)+spot+1!=part)return;
   }
   int u=which[i],v=which[j];
   int old=adj[u]>>v&1;
   bool shift=wordClass[i]!=3&&wordClass[j]!=3;
   adj[u]|=1<<v;adj[v]|=1<<u;
   if(shift)sameX[u]|=1<<v,sameX[v]|=1<<u;
   link[i]=j;link[j]=i;
   unsigned prev=priority;
   if(allowed(a,i,j))grow(a,n,free);
   link[i]=link[j]=-1;priority=prev;
   if(!old)adj[u]^=1<<v,adj[v]^=1<<u;
   if(shift)sameX[u]^=1<<v,sameX[v]^=1<<u;
 }
 int wordClass[60],from[60],length[12];
 W base[12],end[12];
 int decode(int i){return i>=4?3:i>=2?2:0;}
 void prepare(int a,int p,int k,const W& y){
    off[a]=p;fill_n(link+p,4+k,-1);length[a]=k;base[a]=y;
    int start=p-4*a;
    for(int u=start;u<start+k;u++){
      twin[u]=(u>start?1<<(u-1):0)|(u+1<start+k?1<<(u+1):0);
      adj[u]=twin[u];sameX[u]=0;
    }
    for(int j=0;j<4+k;j++)which[p+j]=start+(j<4?(j&1?k-1:0):j-4);
    end[a].n=0;for(int l=0;l<k;l++)end[a].put(1);end[a].append(y);
    for(int j=0;j<4+k;j++){
      int i=p+j;from[i]=a;wordClass[i]=decode(j);
      P[i].n=0;P[i].put(wordClass[i]);
      if(j>=4)for(int z=4;z<j;z++)P[i].put(1);
      P[i].append(j<4&&(j&1)?end[a]:base[a]);
    }
 }
 bool repeat(int a){
    for(int b=0;b<a;b++){
      W x=base[a],y=base[b];
      for(int s=0;s<=length[a];s++){
        if(x.same(base[b]))return true;
        W tmp;tmp.put(1);tmp.append(x);x=tmp;
      }
      for(int s=0;s<=length[b];s++){
        if(y.same(base[a]))return true;
        W tmp;tmp.put(1);tmp.append(y);y=tmp;
      }
    }
    return false;
 }
 int low(U u){return __builtin_ctzll(u);}
 long peaks[60]{};
 void grow(int a,int n,U free){
    ++work[a];
    if((++calls%512)==0 && cap>0&&clock()-began>cap*CLOCKS_PER_SEC)throw 1;
    if(!free){if(n==12)++opens;else ++shorts;return;}
    bool shifted=false;
    if(proof.install(eq,shifted))return;
    int p=4*a+n;
    int i=-1,best=100000;
    int avail[4]{};for(U u=free;u;u&=u-1)++avail[wordClass[low(u)]];
    int half=(__builtin_popcountll(free)+12-n+4*(goal-a))/2;
    int demand[6]={};
    for(int j:{0,2,3}){
      demand[j]=half-avail[j]-(j==3?12-n:2*(goal-a));
      if(demand[j]<0)return;
    }
    for(U u=free;u;u&=u-1){
      int j=low(u);
      int len=P[j].n;
      if(shifted&&proof.sub.transform(proof.tmp,{P[j].v,P[j].n}))len=proof.tmp.n;
      int c=len*4-avail[wordClass[j]]+(wordClass[j]==3&&n<12?1:0);
      if(j>=4&&j<maxB+4)c-=1000;
      if(c<best)best=c,i=j;
    }
    int pivot=maxB%2?4+maxB/2:5;
    if(a==1&&__builtin_popcountll(free)==4+maxB)i=pivot;
    int kind=wordClass[i];
    free^=1ull<<i;
    W tmp;
    U candidates=0;
    U ids[60];int q=0;
    int d=eq.words.size();
    for(U u=free;u;u&=u-1){
       int j=low(u);
       if(wordClass[j]==kind||!demand[5-kind-wordClass[j]]||forbidden(i,j))continue;
       if(from[j]==from[i]&&(wordClass[j]!=3&&kind!=3))continue;
       if(from[j]==from[i]){
          int a0=from[i],offset=0;
          for(int pos=0;pos<a0;pos++)offset+=4+length[pos];
          int posZ=(kind==3?i:j)-offset-4,posD=(kind==3?j:i)-offset;
          int exponent=(posD%2)*length[a0]-posZ;
          if(-2<=exponent&&exponent<=3)continue;
       }
       if(a==1&&i==pivot&&(j>=2||(maxB%2&&j)))continue;
       Word w=tmp.relation(P[i],P[j]);
       U code=canonical(w);
       bool forced=!w.n;
       if(code)for(int r=d;r;r--)if(code==saved[r].id)forced=true;
       if(forced){extend(a,n,free^(1ull<<j),i,j);return;}
       if(shifted){
          int r=proof.reject(w,eng);
          if(r==2){extend(a,n,free^(1ull<<j),i,j);return;}
          if(r==1)continue;
          if(r<0)shifted=false;
       }
       if(code&&find(ids,ids+q,code)!=ids+q)continue;
       ids[q++]=code;candidates|=1ull<<j;
    }
    int z=0;
    for(U u=candidates;u;u&=u-1){
       int j=low(u);U code=ids[z++];
       Current next=saved[d];next.id=code;
       next.ok=next.ok&&insert(next.key,code);
       Word w=tmp.relation(P[i],P[j]);
       if(!shifted&&reject(w,next))continue;
       saved[d+1]=next;eq.words.push_back(w);
       extend(a,n,free^(1ull<<j),i,j);eq.words.pop_back();
    }
    for(int k=1;k<=maxB&&n+k<=12;k++){
      if(a+1+12-(n+k)<goal)break; if((goal-a-1)*maxB<12-n-k)continue;
      for(int j=0;j<4+k;j++){
        if(kind==decode(j)||!demand[5-kind-decode(j)])continue;
        if(a==1&&i==pivot&&(j>=2||(maxB%2&&j)))continue;
        if(a==1&&branch&&branch!=2*k+j-1)continue;
        tmp.n=0;int t=j>=4?j-4:(j&1)*k;
        while(t--)tmp.put(-1);
        tmp.put(-decode(j));tmp.append(P[i]);
        prepare(a,p,k,tmp);
        if(repeat(a))continue;
        extend(a+1,n+k,free|((((1ull<<(4+k))-1)^(1ull<<j))<<p),i,p+j);
      }
    }
 }
 void solve(int k){
   began=clock();eq.r=3;maxB=k;
   W y;prepare(0,0,k,y);
   bool done=true;
   try{grow(1,k,(1ull<<(4+k))-1);}catch(int){done=false;}
   cout<<proof.checks<<" "<<proof.work<<" "<<proof.hit<<" | "<<k<<" "<<(done?"complete":"unfinished")<<" "<<calls<<" "<<trials<<" "<<opens<<" "<<double(clock()-began)/CLOCKS_PER_SEC;
   for(int a=1;a<=13-k;a++)cout<<" "<<work[a];
   cout<<endl;
 }
};
int main(int argc,char**argv){
 for(int k=7;k>=2;k--){
  if(argc>2&&k!=atoi(argv[2]))continue;
  auto s=make_unique<Blocks>();
  if(argc>1)s->cap=atof(argv[1]);
  s->goal=atoi(argv[3]);if(argc>=5)s->branch=atoi(argv[4]);if(argc>=6)s->part=atoi(argv[5]);s->solve(k);cerr<<"shorts "<<s->shorts<<endl;
 }
 return 0;
}
