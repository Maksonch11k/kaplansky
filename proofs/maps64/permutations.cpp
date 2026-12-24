#include "kap_engine.hpp"
#include "shifts.hpp"
#include "coverage.hpp"
#include "differences.hpp"
#include <iostream>
#include <array>
#include <algorithm>
#include <numeric>
using namespace std;
using namespace kap;
int m;
using M=array<int,4>;
vector<M> types;
int id[24],used[24],adj[24],rem[9];
int raw[128];
uint64_t nodes=0,opens=0;
Engine g;Engine::Basis saved[32];Differences diff(true);Coverage cov(true);
void visit(int d,int k,bool valid){
    ++nodes;
    if(d==2*m){++opens;return;}
    int best=10000,l=-1,p=-1,q=-1;
    for(int u=0;u<k;u++)for(int s=0;s<4;s++)if(!(used[u]>>s&1)){
        int t=types[id[u]][s];
        int w=0;
        for(int v=0;v<k;v++)w+=v!=u&&!(adj[u]>>v&1)&&!(used[v]>>t&1)&&types[id[v]][t]==s;
        int ext=0;for(int z=0;z<9;z++)ext+=rem[z]&&types[z][t]==s;
        if(!w&&!ext)return;
        int score=ext*6+w;
        if(score<best){best=score;l=u;p=s;q=t;}
    }
    if(l<0)return;
    for(int j=0;j<k+9;j++){
        bool add=j>=k;int b=j-k,v=add?k:j;
        if(add){
            if(!rem[b]||types[b][q]!=p)continue;
            id[v]=b;
        }else if(v==l||(adj[l]>>v&1)||(used[v]>>q&1)||types[id[v]][q]!=p)continue;
        int *e=raw+4*d;
        e[0]=l;e[1]=v;e[2]=p;e[3]=q;
        diff.rewind(d);
        if(diff.check(4,m,k+add,raw,d+1))continue;
        int r=valid&&saved[d].r?g.extend(saved[d],e):g.classify(4,k+add,raw,d+1);
        if(r==1||r==2||r==4)continue;
        if(!add&&r>=0){
            if(ShiftTest::reject(4,m,k,g)||ShiftTest::left(4,m,k,g))continue;
            if(r==3&&g.R.size()>=2){
                if(g.rank==2&&cov.rejects(g.R))continue;
                if(g.R.size()>=size_t(g.rank)&&g.certificate(true)>0)continue;
            }
        }
        if(r>=0)g.saveBasis(saved[d+1]);
        if(add)--rem[b];
        used[l]|=1<<p;used[v]|=1<<q;
        adj[l]|=1<<v;adj[v]|=1<<l;
        visit(d+1,k+add,r>=0);
        adj[l]^=1<<v;adj[v]^=1<<l;
        used[l]^=1<<p;used[v]^=1<<q;
        if(add)++rem[b];
    }
}
int main(){
    M a={0,1,2,3};
    do{
        bool ok=true;M b;
        for(int i=0;i<4;i++){ok&=a[i]!=i;b[a[i]]=i;}
        if(ok&&a<b){types.push_back(a);types.push_back(b);}
    }while(next_permutation(a.begin(),a.end()));
    do{
        bool ok=true;
        for(int i=0;i<4;i++)ok&=a[i]!=i&&a[a[i]]==i;
        if(ok)types.push_back(a);
    }while(next_permutation(a.begin(),a.end()));
    for(auto t:types){for(int x:t)cout<<x;cout<<" ";}cout<<endl;
    for(m=14;m<=15;m++){
    int runs=0;uint64_t total=0;
    for(int x=1;x<=2;x++)for(int y=x;2*(x+y+y)<=m;y++)for(int z=y;2*(x+y+z)<=m;z++){
        int n=m-2*(x+y+z);
        for(int i=0;i<=n;i++)for(int j=0;i+j<=n;j++){
            ++runs;

            int c[9]={x,x,y,y,z,z,i,j,n-i-j};
            copy_n(c,9,rem);--rem[0];id[0]=0;
            nodes=opens=0;
            diff.rewind(0);visit(0,1,false);
            total+=nodes;
            if(opens){cerr<<"survivor "<<m<<" "<<runs<<endl;return 1;}
        }
    }
    cout<<"4 x "<<m<<" families "<<runs<<" nodes "<<total<<" cpu "<<clock()/1e6<<endl;
    }
}
