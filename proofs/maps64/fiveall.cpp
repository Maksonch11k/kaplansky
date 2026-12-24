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
using M=array<int,5>;
vector<M> types;
int id[24],used[24],adj[24],rem[24];
int raw[128];
uint64_t nodes=0,opens=0;
Engine g;Engine::Basis saved[32];Differences diff(true);Coverage cov(true);
void visit(int d,int k,bool valid){
    ++nodes;
    if(d==30){++opens;return;}
    int best=10000,l=-1,p=-1,q=-1;
    for(int u=0;u<k;u++)for(int s=0;s<5;s++)if(!(used[u]>>s&1)){
        int t=types[id[u]][s];
        int w=0;
        for(int v=0;v<k;v++)w+=v!=u&&!(used[v]>>t&1)&&types[id[v]][t]==s;
        int ext=0;for(int z=0;z<24;z++)ext+=rem[z]&&types[z][t]==s;
        if(!w&&!ext)return;
        int score=ext*6+w;
        if(score<best){best=score;l=u;p=s;q=t;}
    }
    if(l<0)return;
    for(int j=0;j<k+24;j++){
        bool add=j>=k;int b=j-k,v=add?k:j;
        if(add){
            if(!rem[b]||types[b][q]!=p)continue;
            id[v]=b;
        }else if(v==l||(used[v]>>q&1)||types[id[v]][q]!=p)continue;
        int *e=raw+4*d;
        e[0]=l;e[1]=v;e[2]=p;e[3]=q;
        diff.rewind(d);
        if(diff.check(5,m,k+add,raw,d+1))continue;
        int r=valid&&saved[d].r?g.extend(saved[d],e):g.classify(5,k+add,raw,d+1);
        if(r==1||r==2||r==4)continue;
        if(!add&&r>=0){
            if(ShiftTest::reject(5,m,k,g)||ShiftTest::left(5,m,k,g))continue;
            if(r==3&&g.R.size()>=2){
                if(g.rank==2&&cov.rejects(g.R))continue;
                if(g.R.size()>=size_t(g.rank)&&g.certificate(true)>0)continue;
            }
        }
        if(r>=0)g.saveBasis(saved[d+1]);
        if(add)--rem[b];
        used[l]|=1<<p;used[v]|=1<<q;
        visit(d+1,k+add,r>=0);
        used[l]^=1<<p;used[v]^=1<<q;
        if(add)++rem[b];
    }
}

int main(){
 m=12;
 M a={0,1,2,3,4};
 do{
    bool ok=true;
    for(int i=0;i<5;i++)ok&=a[i]!=i&&a[a[i]]!=i;
    if(ok)types.push_back(a);
 }while(next_permutation(a.begin(),a.end()));
 if(types.size()!=24)return 2;
 int i,runs=0;
 uint64_t total=0;
 while(cin>>i){
    fill_n(rem,24,0);
    if(i!=0)return 2;
    id[0]=i;
    for(int j=1;j<12;j++){if(!(cin>>i)||i<0||i>=24)return 2;++rem[i];}
    nodes=opens=0;
    diff.rewind(0);visit(0,1,false);
    total+=nodes;
    cout<<++runs<<" nodes "<<nodes<<" total "<<total<<" cpu "<<clock()/1e6<<endl;
    if(opens){cerr<<"survivor "<<runs<<endl;return 1;}
 }
 if(!cin.eof()||runs!=321)return 2;
}
