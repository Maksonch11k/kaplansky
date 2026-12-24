#include "kap_engine.hpp"

#include "coverage.hpp"

#include <iostream>
#include <array>
#include <algorithm>
#include <numeric>
using namespace std;
using namespace kap;
int m;
using M=array<int,4>;
vector<M> types;
int id[24],used[24],rem[9];
int raw[128];
uint64_t nodes=0,opens=0;
Engine g;Coverage cov(true);
uint64_t restarts[16]{};
void visit(int d,int k,int base){
    ++nodes;
    if(d==2*m){++opens;return;}
    int best=10000,l=-1,p=-1,q=-1;
    for(int u=0;u<k;u++)for(int s=0;s<4;s++)if(!(used[u]>>s&1)){
        int t=types[id[u]][s];
        int w=0;
        for(int v=0;v<k;v++)w+=v!=u&&!(used[v]>>t&1)&&types[id[v]][t]==s;
        int ext=0;for(int z=0;z<9;z++)ext+=rem[z]&&types[z][t]==s;
        if(!w&&!ext)return;
        int score=ext*6+w;
        if(score<best){best=score;l=u;p=s;q=t;}
    }
    if(l<0){
        if(k>=m||d!=2*k)abort();
        ++restarts[m-k];
        int f=0;while(!rem[f])++f;
        id[k]=f;--rem[f];
        visit(d,k+1,k);
        ++rem[f];return;
    }
    for(int j=0;j<k+9;j++){
        bool add=j>=k;int b=j-k,v=add?k:j;
        if(add){
            if(!rem[b]||types[b][q]!=p)continue;
            id[v]=b;
        }else if(v==l||(used[v]>>q&1)||types[id[v]][q]!=p)continue;
        int *e=raw+4*d;
        e[0]=l-base;e[1]=v-base;e[2]=p;e[3]=q;

        
        int r=g.classify(4,k+add-base,raw+8*base,d+1-2*base);
        if(r==1||r==2||r==4)continue;
        if(!add&&r>=0){
            if(r==3&&g.R.size()>=2){
                if(g.rank==2&&cov.rejects(g.R))continue;
                if(g.R.size()>=size_t(g.rank)&&g.certificate(true)>0)continue;
            }
        }

        if(add)--rem[b];
        used[l]|=1<<p;used[v]|=1<<q;
        visit(d+1,k+add,base);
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
    for(int x=0;x<=2;x++)for(int y=x;2*(x+y+y)<=m;y++)for(int z=y;2*(x+y+z)<=m;z++){
        int n=m-2*(x+y+z);
        for(int i=0;i<=n;i++)for(int j=0;i+j<=n;j++){
            ++runs;

            int c[9]={x,x,y,y,z,z,i,j,n-i-j};
            copy_n(c,9,rem);int f=0;while(!rem[f])++f;id[0]=f;--rem[f];
            nodes=opens=0;
            visit(0,1,0);
            total+=nodes;
            if(opens){cerr<<"survivor "<<m<<" "<<runs<<endl;return 1;}
        }
    }
    for(int k=0;k<m;k++)if(restarts[k]){cout<<"restarts "<<k<<" "<<restarts[k]<<endl;restarts[k]=0;}
    cout<<"4 x "<<m<<" families "<<runs<<" nodes "<<total<<" cpu "<<clock()/1e6<<endl;
    }
}
