#include <bits/stdc++.h>
using namespace std;
#include "shape.hpp"
int seq[14],k,m,n,v;
int coord[64],id[64],p[4096],wt[4096],st[4096],hh;
M src[4096],dst[4096];int N=64;
int get(int i){while(i!=p[i])i=p[i];return i;}
bool join(int a,int b,int c,int d){
    int u=get(N*a+b),w=get(N*c+d);
    if(u==w)return true;
    if((src[u]&src[w])||(dst[u]&dst[w]))return false;
    if(wt[u]<wt[w])swap(u,w);
    st[hh++]=w;p[w]=u;wt[u]+=wt[w];src[u]|=src[w];dst[u]|=dst[w];
    return true;
}
void undo(int h){
    while(hh>h){
        int w=st[--hh],u=p[w];p[w]=w;wt[u]-=wt[w];src[u]^=src[w];dst[u]^=dst[w];
    }
}
int F[32],T[32],target,dshort;
long long visits,accept,disto,attempts;
bool torsion(int len){
    for(int u=0;u<len;u++)for(int w=0;w<len;w++)if(u!=w){
        int r=get(u*N+w);
        if(get(w*N+u)==r)return true;
        if(wt[r]>=3&&wt[r]==__builtin_popcountll(src[r]&dst[r]))return true;
    }
    return false;
}
M masks[16],allU,allV;
void walk(int e,M U,M V,M active){
    visits++;
    if(e==target){
        if((active&allU)!=allU||torsion(n))return;
        ++accept;
        cout<<m<<" "<<v<<" "<<k<<" ";
        for(int j=0;j<k;j++)cout<<seq[j]<<" ";
        cout<<"|";for(int j=0;j<e;j++)cout<<" "<<F[j]<<":"<<T[j];
        cout<<"\n";
        return;
    }
    int ru=__builtin_popcountll(U)+e-target,rv=__builtin_popcountll(V)+e-target;
    if(ru<0||rv<0||!((U|V)&active))return;
    bool flip=!(U&active)||((V&active)&&rv<ru);
    int u=__builtin_ctzll((flip?V:U)&active);
    M allowed=active;
    int prev=-1;
    for(int h=0;h<k;h++)if(!(masks[h]&active)&&seq[h]!=prev){
        allowed|=masks[h];prev=seq[h];
    }
    for(M S=(flip?U:V)&allowed;S;S&=S-1){
        int a=flip?__builtin_ctzll(S):u,b=flip?u:__builtin_ctzll(S);
        if(id[a]==id[b])continue;
        int h=hh;bool pass=true;
        for(int j=0;pass&&j<e;j++){
            pass=join(a,F[j],b,T[j])&&join(F[j],a,T[j],b);
        }
        if(pass){
            ++attempts;
            F[e]=a;T[e]=b;
            walk(e+1,U^(1ull<<a),V^(1ull<<b),active|masks[id[a]]|masks[id[b]]);
        }
        undo(h);
    }
    if(flip&&rv>0)walk(e,U,V^(1ull<<u),active);
    if(!flip&&ru>0)walk(e,U^(1ull<<u),V,active);
}
void run(){
    M U=0,V=0;
    n=0;
    for(int j=0;j<k;j++){
        auto &b=B[seq[j]];
        if(n+b.len>63)return;
        masks[j]=((1ull<<b.len)-1)<<n;
        for(int a:b.A)U|=1ull<<(n+a);
        for(int a:b.V)V|=1ull<<(n+a);
        for(int t=0;t<b.len;t++)coord[n+t]=t,id[n+t]=j;
        n+=b.len;
    }
    int w=__builtin_popcountll(V); int m=__builtin_popcountll(U);if((w+m-v)&1)return;
    if(abs(w-m)>v)return;
    target=(w+m-v)/2;dshort=m-target;
    if(target<0||target>m)return;
    for(int j=0;j<k;j++){
        if(B[seq[j]].A.size()+target>m+w-B[seq[j]].V.size())return;
    }
    ++disto;hh=0;
    for(int i=0;i<n;i++)for(int j=0;j<n;j++){
        int r=N*i+j;p[r]=r;wt[r]=1;src[r]=1ull<<i;dst[r]=1ull<<j;
    }
    for(int i=0;i<n;i++)for(int j=0;j<n;j++){
        if(!coord[i]||!coord[j])continue;
        join(i-1,j-1,i,j);
    }
    allU=U;allV=V;
    walk(0,U,V,masks[0]);
}
void groups(int left,int start){
    if(!left){run();return;}
    for(int j=start;j<B.size()&&B[j].cnt<=left;j++){
        seq[k++]=j;groups(left-B[j].cnt,j);--k;
    }
}
int main(int argc,char**argv){
 readJ(argv[3]);
 v=atoi(argv[1]);
 for(m=1;m<=atoi(argv[2]);m++){
    addBlocks(m);
    visits=accept=disto=attempts=0;groups(m,0);
    cerr<<m<<" count "<<disto<<" vis "<<visits<<" survivors "<<accept<<endl;
 }
}
