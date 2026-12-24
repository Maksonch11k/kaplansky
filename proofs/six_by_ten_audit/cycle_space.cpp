// Check the cycle-space condition without reading the search program.
#include <cstdint>
#include <algorithm>
#include <iostream>
#include <stdexcept>
using namespace std;
int k, edge[10][10], cyc[10], mate[10], leftdeg[10], support[10], ID[10][10];
uint64_t basis[46], candidate[11], tested[11];
int rank0;
void add(uint64_t a){
    while(a){
        int i=__builtin_ctzll(a);
        if(basis[i])a^=basis[i];else{basis[i]=a;rank0++;return;}
    }
}
// Insert all simple cycles of length <=6. Orientation doesn't matter in F_2.
void walk(int start,int i,unsigned visits,int len,uint64_t vector){
    if(len>=3&&ID[i][start]>=0)add(vector^(1ULL<<ID[i][start]));
    if(len==6)return;
    for(int j=start+1;j<10;j++)if(!(visits>>j&1)&&ID[i][j]>=0)
        walk(start,j,visits|(1u<<j),len+1,vector^(1ULL<<ID[i][j]));
}
void closed(){
    candidate[k]++;
    for(int m=0;m<1024;m++)if(__builtin_popcount((unsigned)m)==5){
        int e=0;
        for(int i=1;i<10;i++)if(m>>i&1)
            for(int j=0;j<i;j++)if(m>>j&1)e+=edge[i][j];
        if(e>10)return;
    }
    tested[k]++;
    int s=0;fill(basis,basis+46,0);rank0=0;
    for(int i=0;i<10;i++)for(int j=0;j<=i;j++)ID[i][j]=ID[j][i]=edge[i][j]?s++:-1;
    for(int i=0;i<10;i++)walk(i,i,1u<<i,1,0);
    if(rank0!=s-9)throw runtime_error("cycle rank deficiency");
}
void outside(int i,int j){
    if(i==10){closed();return;}
    if(j==10){if(!leftdeg[i])outside(i+1,i+2);return;}
    for(int h=max(0,leftdeg[i]-3*(9-j));h<=min({3,leftdeg[i],leftdeg[j]});h++){
        edge[i][j]=edge[j][i]=h;leftdeg[i]-=h;leftdeg[j]-=h;
        outside(i,j+1);leftdeg[i]+=h;leftdeg[j]+=h;
    }
}
void residual(int i,int j,int need){
    if(i==k){outside(k,k+1);return;}
    if(j==10){
        if(!need)residual(i+1,k,i+1<k?6-cyc[i]-cyc[i+1]:0);
        return;
    }
    int top=(mate[i]&support[j])?0:min({3,need,leftdeg[j]});
    for(int h=max(0,need-3*(9-j));h<=top;h++){
        edge[i][j]=edge[j][i]=h;leftdeg[j]-=h;
        if(h)support[j]|=1<<i;
        residual(i,j+1,need-h);
        if(h)support[j]^=1<<i;
        leftdeg[j]+=h;
    }
}
void ring(int n,int sum){
    if(n==k){
        if(6*k-2*sum>6*(10-k))return;
        for(int i=0;i<k;i++){
            int t=0;
            for(int j=0;j<4;j++)t+=cyc[(i+j)%k];
            if(t>10)return;
        }
        for(int i=0;i<k;i++)edge[i][(i+1)%k]=edge[(i+1)%k][i]=cyc[i];
        residual(0,k,6-cyc[k-1]-cyc[0]);return;
    }
    for(int w=1;w<=3;w++){cyc[n]=w;ring(n+1,sum+w);}
}
int main(){
    for(k=7;k<=10;k++){
        for(int i=0;i<10;i++){
            leftdeg[i]=6;mate[i]=0;
            for(int j=0;j<10;j++){
                edge[i][j]=0;
                if(min(abs(j-i),k-abs(j-i))>=3)mate[i]|=1<<j;
            }
        }
        ring(0,0);
        cout<<"length="<<k<<" degree_and_cycle_caps="<<candidate[k]<<" all_caps="<<tested[k]<<" deficient=0"<<endl;
    }
    cout<<"CYCLE SPACE OK"<<endl;
}
