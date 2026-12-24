#include <iostream>
#include <algorithm>
int32_t E[48];
struct Closure {
    static constexpr int W=13;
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
        for(int z=0;z<24;z+=4){
            auto c=[](int v){return v?v+4:0;};
            link(idx(E[z+2],E[z+3]),idx(c(E[z]),c(E[z+1])));
        }
        for(;;){
            bool change=false;
            for(int i=0;i<W*W;++i){
                int a=i/W,b=i%W;
                if(parent[i]==parent[0]&&a!=b){
                    int p=std::min(a,inv(a)),q=std::min(b,inv(b));
                    if(!a||!b||a==inv(b)||((a<=6)==(b<=6)&&(p<5)==(q<5)))return true;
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
int n=0,o=0,L[6][3];
void run(int i){
    if(i<5){
        auto x=L[i];x[0]=0;x[1]=1;x[2]=2;
        do run(i+1);while(i&&std::next_permutation(x,x+3));return;
    }
    for(int k=0;k<6;++k){
        int a=k/3,b=k%3;
        auto e=E+4*k;e[0]=L[a][b];e[1]=L[2+b][a];e[2]=a;e[3]=2+b;
        if(e[0]==e[1])return;
    }
    ++n;

    for(int u=0;u<3;++u)for(int v=0;v<5;++v){
       auto tr=[](int& x,int t){x=x==t?0:x==0?t:x;};
       auto f=[&](){for(int j=0;j<24;++j)tr(E[j],j%4<2?u:v);};
       f();Closure d;bool failed=d.reject();f();
       if(failed)return;
    }
    ++o;
    for(int k=0;k<6;++k)std::cout<<E[4*k]<<E[4*k+1]<<" ";std::cout<<std::endl;
}
int main(){run(0);std::cout<<n<<" "<<o<<std::endl;}
