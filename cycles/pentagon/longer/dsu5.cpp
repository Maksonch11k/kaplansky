#include <algorithm>
#include <cstring>
#include <cstdint>
#include <ctime>
#include <iostream>
using namespace std;
using mask=uint64_t;
struct DSU{
    static constexpr int N=40;
    int p[N*N],weight[N*N],saved[N*N],h;
    mask left[N*N],right[N*N];
    int get(int i){while(i!=p[i])i=p[i];return i;}
    bool join(int i,int j,int k,int l){
        int a=get(i*N+j),b=get(k*N+l);
        if(a==b)return true;
        if((left[a]&left[b])||(right[a]&right[b]))return false;
        if(weight[a]<weight[b])swap(a,b);
        saved[h++]=b;p[b]=a;weight[a]+=weight[b];
        left[a]|=left[b];right[a]|=right[b];
        return true;
    }
    void undo(int pos){
        while(h>pos){
            int b=saved[--h],a=p[b];
            left[a]^=left[b];right[a]^=right[b];
            weight[a]-=weight[b];p[b]=b;
        }
    }
    void init(int n){
        h=0;
        for(int i=0;i<2*n;i++)for(int j=0;j<2*n;j++){
            int u=N*i+j;p[u]=u;weight[u]=1;
            left[u]=mask(1)<<i;right[u]=mask(1)<<j;
        }
        for(int i=0;i<2*n;i++)for(int j=0;j<2*n;j++)join(i,j,i^1,j^1);
        for(int i=0;i<2*n;i++)join(0,0,i,i);
    }
} G;
struct Type{int w[2][2];int count;};
Type T[24];int n,L;
int mate[2][40],adj[20],from[40],to_[40],id[20],total;
long long calls,complete,counter[64];
int value(int i,int f){return T[id[i/2]].w[f][i%2];}
bool allowed(int i,int j){
    return i!=j&&!(adj[i]>>j&1)&&!(adj[i]&adj[j]);
}
bool freshOK(int t,int f,int j,int w){
    return T[t].count&&T[t].w[f][j]==w&&(!j||T[t].w[f][0]!=w||T[t].w[f^1][0]!=T[t].w[f^1][1]);
}
void dfs(int k,int d);
void step(int k,int d,int u,int v,int t){
    int i=u/2,j=v/2,h=G.h;
    for(int q=0;q<d;q++){
        int a=from[q],b=to_[q];
        if(!G.join(u,a,v,b)||!G.join(a,u,b,v)){G.undo(h);return;}
    }
    from[d]=u;to_[d]=v;
    if(t>=0){id[k]=t;--T[t].count;}
    adj[i]|=1<<j;adj[j]|=1<<i;
    mate[0][u]=v;mate[1][v]=u;
    dfs(k+(t>=0),d+1);
    mate[0][u]=mate[1][v]=-1;
    adj[i]^=1<<j;adj[j]^=1<<i;
    if(t>=0)++T[t].count;
    G.undo(h);
}
void dfs(int k,int d){
 ++calls;++counter[d];
 int m=1000,u=-1,b=1;
 for(int i=0;i<2*k;i++)for(int f=0;f<2;f++)if(mate[f][i]<0&&value(i,f)){
     int a=0,w=value(i,f);
     for(int t=0;t<L;t++)for(int j=0;j<2;j++)a+=freshOK(t,f^1,j,w);
     a*=3;
     if(a>m)continue;
     for(int j=0;j<2*k;j++)a+=mate[f^1][j]<0&&value(j,f^1)==w&&allowed(i/2,j/2);
     if(!a)return;
     if(a<m){m=a;u=i;b=f;}
 }
 if(u<0){
    if(k<n)return;
    ++complete;
    for(int i=0;i<2*k;i++)cout<<mate[0][i]<<" ";cout<<"\n";
    return;
 }
 int w=value(u,b);
 for(int j=0;j<2*k;j++)if(mate[b^1][j]<0&&value(j,b^1)==w&&allowed(u/2,j/2))step(k,d,b?j:u,b?u:j,-1);
 for(int t=0;t<L;t++)for(int j=0;j<2;j++)if(freshOK(t,b^1,j,w))step(k,d,b?2*k+j:u,b?u:2*k+j,t);
}
int main(){
 int runs=0;
 while(cin>>L){
    n=0;total=0;
    for(int i=0;i<L;i++){
        auto &t=T[i];
        cin>>t.count;
        for(auto& u:t.w)for(int &v:u)cin>>v;
        n+=t.count;
    }
    if(!cin||n>18||n<13)return 1;
    id[0]=0;--T[0].count;
    G.init(n);
    memset(mate,-1,sizeof mate);
    dfs(1,0);
    cerr<<++runs<<" nodes "<<calls<<" complete "<<complete<<" cpu "<<clock()/1e6<<endl;
 }
}
