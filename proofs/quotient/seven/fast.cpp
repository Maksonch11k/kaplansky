#include "kap_engine.hpp"
#include <iostream>
using namespace std;
kap::Engine engine;
int n,k,m,E[72],used[10];
long trials=0,opens=0;
bool reject(){
    int a[72];
    for(int s=0;s<n*k;++s){
        for(int i=0;i<4*m;++i)a[i]=(i%4<2?(E[i]+s/n)%k:(E[i]+s%n)%n);
        int r=engine.pattern(n,k,a,m);
        if(r==3)r=engine.certificate(true);
        if(r>0)return true;
    }
    return false;
}

bool canonical(int h) {
    int t=0,last=0;
    for(int i=0;i<h;i++){
        int p=E[4*i+2],q=E[4*i+3];
        if(p!=last||q!=p+1)return false;
        int j=i;
        while(i+1<h&&E[4*i+6]==E[4*i+3]){
            if(E[4*i+7]!=E[4*i+6]+1)return false;
            i++;
        }
        if(i+1-j<t)return false;
        t=i+1-j;last=E[4*i+3]+1;
    }
    return true;
}
void dfs(int l,int names){
    if(l<m&&E[4*l+1]!=1&&l&&E[4*l-3]==1&&!canonical(l))return;
    if(l==m){
        if(reject())return;
        ++opens;
        for(int i=0;i<4*m;++i)cout<<E[i];
        cout<<endl;
        return;
    }
    int *e=E+4*l,x=e[0],y=e[1];
    int a=l&&e[-4]==x&&e[-3]==y?e[-2]+1:0;
    for(int p=a;p<=min(n-1,names);++p)if(!(used[x]>>p&1)){
        int h=max(names,p+1);
        for(int q=0;q<=min(n-1,h);++q)if(q!=p&&!(used[y]>>q&1)){
            e[2]=p;e[3]=q;++trials;
            int r=l?engine.pattern(n,y+1,E,l+1):-1;
            if(r==3)r=engine.certificate();
            if(r>0)continue;
            used[x]^=1<<p;used[y]^=1<<q;
            dfs(l+1,max(h,q+1));
            used[x]^=1<<p;used[y]^=1<<q;
        }
    }
}
int main(){
    while(cin>>n>>k>>m){
        for(int i=0;i<m;++i)cin>>E[4*i]>>E[4*i+1];
        dfs(0,0);cerr<<trials<<' '<<opens<<endl;
    }
    cerr<<trials<<" "<<opens<<endl;
}

