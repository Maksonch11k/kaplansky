#pragma once
#include "kap_engine.hpp"
#include "collect.hpp"
namespace kap {
// Consequences of signed conjugations. Use the actual dense relator
// alphabet, never the numerical labels of the row coordinates.
struct Normal {
    static constexpr int limit=6;
    int8_t sign[limit+1][limit+1]{};
    bool add(Word w){
        Collect c;
        if(!c.parse(w)||c.x<1||c.x>limit||c.y<1||c.y>limit||sign[c.x][c.y])return false;
        sign[c.x][c.y]=c.invert?-1:1;
        if(!c.invert)sign[c.y][c.x]=1;
        return true;
    }
    bool complete(int n)const{
        for(int i=1;i<=n;i++)for(int j=1;j<i;j++)
            if(!sign[i][j]&&!sign[j][i])return false;
        return true;
    }
    bool derive(Word w,int x){
        if(w.n<6||w.n>64)return false;
        int32_t buf[64];int len=0,k=0;bool used=false;
        for(int y:w){
            int a=std::abs(y);
            if(a==x){k+=y>0?1:-1;used=true;continue;}
            if(k){
                if(!sign[x][a])return false;
                if(k%2)y*=sign[x][a];
            }
            if(len&&buf[len-1]==-y)--len;
            else buf[len++]=y;
        }
        if(!used||k||len<4)return false;
        return add(Engine::root({buf,len}));
    }
    static bool reject(const Engine& e){
        int n=e.rank;
        if(n<3||n>limit||int(e.R.size())<n-1)return false;
        Normal tab;
        int learned=0;
        for(auto w:e.R)if(w.n==4)learned+=tab.add(w);
        if(!learned)return false;
        if(tab.complete(n))return true;
        // Move x to the right in every relation where this is justified.
        // Each productive iteration permanently adds a matrix entry.
        if(learned<2||e.R.size()>32)return false;
        bool changed;
        do{
            changed=false;
            for(int x=1;x<=n;x++){
                int count=0;
                for(int y=1;y<=n;y++)count+=tab.sign[x][y]!=0;
                if(count<2)continue;
                for(auto w:e.R)if(tab.derive(w,x))changed=true;
            }
        }while(changed&&!tab.complete(n));
        return changed;
    }
};
}
