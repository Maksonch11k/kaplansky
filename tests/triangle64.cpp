#include "map_state.hpp"
#include <random>
#include <cassert>
#include <iostream>
#include <numeric>
#include <array>
#include <algorithm>
int main(){
    std::array<int,6> perm={0,1,2,3,4,5};
    int checked=0;
    do{
        for(auto m:{10,12,14}){
            kap::MapState s(6,m);
            std::array<int,6> q={1,2,3,0,3,4},j={1,1,2,2,3,1};
            for(int z:{0,1,2,3,5}){
                assert(!s.midpoints(0));
                s.add(0,j[z],perm[z],perm[q[z]]);
            }
            assert(s.midpoints(0)==(m==10||m==12));
            s.add(0,j[4],perm[4],perm[q[4]]);
            assert(s.midpoints(0)==(m==10||m==12));
            s.remove(0,j[4],perm[4],perm[q[4]]);
            s.remove(0,j[3],perm[3],perm[q[3]]);
            assert(!s.midpoints(0));
            ++checked;
        }
    }while(std::next_permutation(perm.begin(),perm.end()));
    assert(checked==2160);
    int tested5=0;
    for(int u=0;u<5;++u)for(int v=0;v<5;++v)for(int w=0;w<5;++w){
        if(u==v||u==w||v==w)continue;
        kap::MapState s(5,12);
        s.add(0,1,u,v);s.add(0,1,v,w);s.seal();
        assert(!s.forbiddenFive(0));
        for(int x=0;x<5;++x)for(int y=0;y<5;++y)for(int z=0;z<5;++z){
            if(x==y||x==z||y==z)continue;
            bool conflict=y!=v||!((x==u&&z==w)||(x==w&&z==u));
            s.add(2,3,x,y);
            assert(s.newDoubleFive(2,3,y,z)==conflict);
            assert(s.newDoubleFive(3,2,z,y)==conflict);
            s.add(2,3,y,z);
            assert(s.forbiddenFive(2)==conflict);
            assert(s.forbiddenFive(3)==conflict);
            s.remove(2,3,y,z);s.remove(2,3,x,y);
            assert(!s.forbiddenFive(2)&&!s.forbiddenFive(3));
            ++tested5;
        }
    }
    assert(tested5==3600);
    // Differential check on random partial matchings and their reverse.
    std::mt19937 rng(612710);
    for(auto [n,m]:{std::pair{6,12},std::pair{6,20},std::pair{6,22},
                    std::pair{7,10},std::pair{7,20},std::pair{8,8}}){
        int hits=0;
        for(int trial=0;trial<600;++trial){
            kap::MapState s(n,m);
            std::vector<std::array<int,4>> hist;
            int links[22][22]{};
            std::vector<int> free(n*(trial%2?m:3));
            std::iota(free.begin(),free.end(),0);
            std::shuffle(free.begin(),free.end(),rng);
            auto compare=[&](int i,int j){
                int maxSize=0;
                for(int k=0;k<m;++k)if(k!=i&&k!=j)
                    maxSize=std::max(maxSize,links[i][j]+links[i][k]+links[j][k]);
                bool excluded=(n==6&&m<=20&&maxSize>6)||(n==7&&maxSize>(m==10?7:8));
                assert(excluded==s.manyInThree(i,j)&&excluded==s.manyInThree(j,i));
                hits+=excluded;
            };
            for(size_t h=1;h<free.size();h+=2){
                int i=free[h]/n,p=free[h]%n,j=free[h-1]/n,q=free[h-1]%n;
                if(i==j||p==q)continue;
                ++links[i][j];++links[j][i];s.add(i,j,p,q);hist.push_back({i,j,p,q});
                compare(i,j);
            }
            while(!hist.empty()){
                auto [i,j,p,q]=hist.back();hist.pop_back();
                compare(i,j);
                --links[i][j];--links[j][i];s.remove(i,j,p,q);compare(i,j);
            }
        }
        assert((hits>0)==((n==6&&m<=20)||n==7));
    }
    int denseHits=0;
    for(int count:{4,5,12,14})for(int rep=0;rep<900;rep++){
        const int m=count>12?14:12;
        kap::MapState s(6,m);
        int link[14][14]{},deg[14]{};
        std::vector<std::array<int,4>> hist;
        std::vector<int> free(count*6);
        std::iota(free.begin(),free.end(),0);
        std::shuffle(free.begin(),free.end(),rng);
        auto verify=[&](int i,int j){
            bool expected=false;
            if(m==12&&deg[i]>=4&&deg[j]>=4){
                for(int x=0;x<count;x++)if(x!=i&&x!=j&&deg[x]>=4)
                for(int y=0;y<x;y++)if(y!=i&&y!=j&&deg[y]>=4){
                    int a=link[i][j]+link[i][x]+link[i][y]+link[j][x]+link[j][y]+link[x][y];
                    expected|=a>=10;
                    for(int z=0;z<y;z++)if(z!=i&&z!=j&&deg[z]>=4)
                        expected|=a+link[z][i]+link[z][j]+link[z][x]+link[z][y]>=13;
                }
            }
            denseHits+=expected;assert(s.manyInBlock(i,j,count)==expected);
        };
        for(size_t h=1;h<free.size();h+=2){
            int i=free[h]/6,p=free[h]%6,j=free[h-1]/6,q=free[h-1]%6;
            if(i==j||p==q)continue;
            ++link[i][j];++link[j][i];++deg[i];++deg[j];
            s.add(i,j,p,q);hist.push_back({i,j,p,q});verify(i,j);
        }
        while(!hist.empty()){
            auto [i,j,p,q]=hist.back();hist.pop_back();
            verify(i,j);
            --link[i][j];--link[j][i];--deg[i];--deg[j];
            s.remove(i,j,p,q);verify(i,j);
        }
    }
    assert(denseHits>0);
    std::mt19937 rnd(7624);
    int trials=0,hits=0;
    for(int seed=0;seed<6000;++seed){
        int n=seed%10?5:6, m=seed%7?12:13;
        kap::MapState s(n,m);
        s.rank=10000;
        std::vector<std::array<int,4>> history;
        int links[13][13]{};
        std::vector<int> free(n*m);
        std::iota(free.begin(),free.end(),0);
        std::shuffle(free.begin(),free.end(),rnd);
        while(free.size()>1){
            int x=free.back();free.pop_back();
            int y=free.back();free.pop_back();
            int i=x/n,j=y/n,p=x%n,q=y%n;
            if(i==j||p==q)continue;
            ++links[i][j];++links[j][i];
            bool expected=false;
            for(int z=0;z<m;++z)if(links[i][z]&&links[j][z]&&
                (links[i][j]>=2||links[i][z]>=2||links[j][z]>=2))expected=true;
            expected&=(n==5&&m==12);
            bool conflict=false;
            if(n==5&&m==12&&links[i][j]>=2){
                for(auto [a,b,u,v]:history){
                    if(a==j&&b==i){std::swap(a,b);std::swap(u,v);}
                    if(a==i&&b==j&&__builtin_popcount((1<<u)|(1<<v)|(1<<p)|(1<<q))==4)conflict=true;
                }
                if(links[i][j]>2)conflict=true;
                for(int z=0;z<m;++z)if(z!=i&&z!=j&&(links[i][z]>=2||links[j][z]>=2))conflict=true;
            }
            ++trials;hits+=expected;
            assert(s.newDoubleFive(i,j,p,q)==conflict);
            assert(s.doubleTriangle(i,j,true)==expected);
            assert(s.prospect(i,j,p,q)==s.fits(i,j,p,q));
            s.triangleProof=true;
            assert(s.prospect(i,j,p,q)==(s.fits(i,j,p,q)&&!expected&&!conflict));
            s.triangleProof=false;
            s.add(i,j,p,q);
            assert(s.doubleTriangle(i,j,false)==expected);
            history.push_back({i,j,p,q});
            for(int a:{i,j}){
                bool bad=false;int mult=0;
                for(int b=0;b<m;b++)if(links[a][b]>=2){
                    ++mult; int mask=0;
                    for(auto [c,d,r,t]:history)if((c==a&&d==b)||(c==b&&d==a))mask|=(1<<r)|(1<<t);
                    bad|=links[a][b]>=3||__builtin_popcount(mask)==4;
                }
                assert(s.forbiddenFive(a)==(n==5&&m==12&&(bad||mult>=2)));
            }
        }
        while(!history.empty()){
            auto [i,j,p,q]=history.back();history.pop_back();
            bool was=s.doubleTriangle(i,j,false);
            s.remove(i,j,p,q);
            assert(was==s.doubleTriangle(i,j,true));
        }
    }
    assert(hits>1000);
    std::cout<<"Triangle tests / positives / rollback "<<trials<<" "<<hits<<" "<<trials<<"\n";
}
