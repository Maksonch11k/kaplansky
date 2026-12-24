#include <iostream>
#include <algorithm>
int32_t E[48];
struct Closure {
    static constexpr int W=17;
    int parent[W*W],next[W*W];
    static int idx(int a,int b){return W*a+b;}
    static int inv(int x){return x?W-x:0;}
    bool link(int a,int b){
        int x=parent[a],y=parent[b];if(x==y)return false;
        int j=y;do{parent[j]=x;j=next[j];}while(j!=y);
        std::swap(next[x],next[y]);return true;
    }
    bool reject(){
        for(int i=0;i<W*W;++i)parent[i]=next[i]=i;
        for(int i=1;i<W;++i){
            link(0,idx(i,i));
            link(idx(0,i),idx(inv(i),0));
        }
        for(int z=0;z<48;z+=4){
            auto c=[](int v){return v?v+4:0;};
            link(idx(E[z+2],E[z+3]),idx(c(E[z]),c(E[z+1])));
        }
        for(;;){
            bool change=false;
            for(int i=0;i<W*W;++i){
                int a=i/W,b=i%W;
                if(parent[i]==parent[0]&&a!=b){
                    int p=std::min(a,inv(a)),q=std::min(b,inv(b));
                    if(!a||!b||a==inv(b)||((a<=8)==(b<=8)&&(p<5)==(q<5)))return true;
                }
                if(parent[i]==parent[idx(b,a)])change|=link(0,i);
                for(int j=next[i];j!=i;j=next[j]){
                    int u=j/W,v=j%W;
                    change|=link(idx(b,a),idx(v,u));
                    change|=link(idx(inv(a),inv(u)),idx(inv(b),inv(v)));
                }
            }
            if(!change)return false;
        }
    }
};
int R[12],C[12],D[2][5][5];
long trials=0,opens=0;
bool closeall(int r,int c){
    for(;;){
        int x=r,y=c;
        for(int j=0;j<12;++j){
            int a=R[j]&~r,b=C[j]&~c;
            if(!a&&!(b&(b-1)))c|=b;
            if(!b&&!(a&(a-1)))r|=a;
        }
        if(r==31&&c==31)return true;
        if(x==r&&y==c)return false;
    }
}
long checked=0;
void dfs(unsigned mask,int n,int m,int level){
    if(!mask){
        ++trials;
        for(int i=1;i<32;++i)if(__builtin_popcount(i)==3)
            for(int j=1;j<32;j*=2)if(closeall(i,j)||closeall(j,i))return;
        ++checked;
        Closure d;if(d.reject())return;
        if(opens++<2){
            for(int i=0;i<12;i++)std::cout<<R[i]<<","<<C[i]<<" ";
            std::cout<<std::endl;
        }
        return;
    }
    int i=__builtin_ctz(mask);mask^=1u<<i;
    n=std::max(n,i%5+1);m=std::max(m,i/5+1);
    for(unsigned z=mask;z;z&=z-1){
        int j=__builtin_ctz(z);
        if(i%5==j%5||i/5==j/5||j%5>n||j/5>m)continue;
        int &u=D[0][std::min(i%5,j%5)][std::max(i%5,j%5)],&v=D[1][i/5][j/5];
        if(u>=2||v>=2)continue;
        R[level]=(1<<(i%5))|(1<<(j%5));
        C[level]=(1<<(i/5))|(1<<(j/5));
        auto e=E+4*level;e[0]=i/5;e[1]=j/5;e[2]=i%5;e[3]=j%5;
        ++u;++v;
        dfs(mask^(1u<<j),std::max(n,j%5+1),std::max(m,j/5+1),level+1);
        --u;--v;
    }
}
int main(){dfs((1u<<25)-2,1,1,0);std::cout<<trials<<" "<<checked<<" "<<opens<<std::endl;return opens?1:0;}
