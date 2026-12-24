#include <bits/stdc++.h>
using namespace std;
struct Block{
    int len,cnt;vector<int> A,V;
};
vector<Block>B;int seq[14],k,m,n,v;
using M=uint32_t;
int coord[30],id[30],p[900],wt[900],st[1800],hh;
M src[900],dst[900];int N=30;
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
        if(wt[r]>=3&&wt[r]==__builtin_popcount(src[r]&dst[r]))return true;
    }
    return false;
}
void walk(int e,M U,M V,int used){
    visits++;
    if(e==target){
        if(torsion(n))return;
        ++accept;
        cout<<m<<" "<<v<<" "<<k<<" ";
        for(int j=0;j<k;j++)cout<<seq[j]<<" ";
        cout<<"|";for(int j=0;j<e;j++)cout<<" "<<F[j]<<":"<<T[j];
        cout<<"\n";
        return;
    }
    if(__builtin_popcount(U)+e<target)return;
    int a=__builtin_ctz(U);
    assert(id[a]<used);
    for(M S=V;S;S&=S-1){
        int b=__builtin_ctz(S);
        if(id[a]==id[b])continue;
        int h=hh;bool pass=true;
        for(int j=0;pass&&j<e;j++){
            pass=join(a,F[j],b,T[j])&&join(F[j],a,T[j],b);
        }
        if(pass){
            ++attempts;
            F[e]=a;T[e]=b;
            walk(e+1,U^(1u<<a),V^(1u<<b),used);
        }
        undo(h);
    }
    if(dshort)walk(e,U^(1u<<a),V,used);
}
void run(){
    M U=0,V=0;
    n=0;
    for(int j=0;j<k;j++){
        auto &b=B[seq[j]];
        for(int a:b.A)U|=1u<<(n+a);
        for(int a:b.V)V|=1u<<(n+a);
        for(int t=0;t<b.len;t++)coord[n+t]=t,id[n+t]=j;
        n+=b.len;
    }
    int w=__builtin_popcount(V);
    if(__builtin_popcount(U^(U<<1))>=(14-v))return;
    if(abs(w-m)>v)return;
    target=(w+m-v)/2;dshort=m-target;
    if(target<0||target>m)return;
    for(int j=0;j<k;j++){
        if(B[seq[j]].A.size()+target>m+w-B[seq[j]].V.size())return;
    }
    ++disto;hh=0;
    for(int i=0;i<n;i++)for(int j=0;j<n;j++){
        int r=N*i+j;p[r]=r;wt[r]=1;src[r]=1u<<i;dst[r]=1u<<j;
    }
    for(int i=0;i<n;i++)for(int j=0;j<n;j++){
        if(!coord[i]||!coord[j])continue;
        join(i-1,j-1,i,j);
    }
    walk(0,U,V,k);
}
void groups(int left,int start){
    if(!left){run();return;}
    for(int j=start;j<B.size()&&B[j].cnt<=left;j++){
        seq[k++]=j;groups(left-B[j].cnt,j);--k;
    }
}
int main(int argc,char**argv){
 v=atoi(argv[1]);
 for(m=1;m<=atoi(argv[2]);m++){
    for(int g=0;g<(1<<(m-1));g++){
        int a=0,mask=7;vector<int> W={0},Q;
        for(int i=0;i<m-1;i++){
            a+=1+(g>>i&1);mask^=7<<a;W.push_back(a);
        }
        for(int i=0;i<a+3;i++)if(mask>>i&1)Q.push_back(i);
        B.push_back({a+3,m,W,Q});
    }
    visits=accept=disto=attempts=0;groups(m,0);
    cerr<<m<<" count "<<disto<<" vis "<<visits<<" survivors "<<accept<<endl;
 }
}
