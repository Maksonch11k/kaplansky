#pragma once
#include "kap_engine.hpp"
#include "cubic_data.hpp"
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <memory>

// A proof for the complete 3 x m problem. See proofs/cubic/PROOF_RU.md.
// Failure, a budget cut and an inconclusive group test all mean "fall back".
namespace kap {
namespace cubic_detail {
constexpr uint32_t digest() {
    uint32_t h=2166136261u;
    for(uint32_t x:data) h=(h^x)*16777619u;
    return h;
}
class Search {
    static constexpr int sz=27*27*27*27;
    static constexpr int scale[3]={1,3,9};
    static constexpr int next[3]={27,729,19683};
    int m,limit;
    int& nodes;
    Engine& eng;
    bool ok[sz];
    uint8_t allow[32768],degree[20],st[20];
    int8_t other[60],target[60];
    int32_t edges[120];
    // In a row different from a, the remaining two labels are coded by 0,1.
    static int pos(int a,int b){return b-(b>a);}
    static int enc(int code,int prev,int x){return (code<<1)|pos(prev,x);}
    static int delta(int p,int q){return (1+pos(p,q))*scale[p];}
    struct WordCode {
        int n=0;
        int w[14]{};
        bool load(uint32_t value){
            while(value>1&&n<14){w[n++]=value%3;value/=3;}
            if(value!=1||n<8||(n&1))return false;
            std::reverse(w,w+n);
            for(int i=0;i<n;++i)if(w[i]==w[(i+1)%n])return false;
            return true;
        }
    };
    void permit(const WordCode& word){
        // Key = p (the free row at the pivot) followed by the oriented
        // labels of a simple path. Value = possible rows at its far end.
        const int l=word.n;
        for(int dir:{-1,1})for(int i=0;i<l;i+=2){
            int r=i-(dir==1);if(r<0)r+=l;
            int prev=word.w[r],code=4+prev;
            for(int k=1;k<l;k++){
                r+=dir;if(r<0)r=l-1;if(r>=l)r=0;
                int x=word.w[r];
                if(k==l-1)allow[code]|=uint8_t(1u<<x);
                else code=enc(code,prev,x);
                prev=x;
            }
        }
    }
    void permit(int code){
        // A template describes one full star and the full stars of its
        // three neighbours. Any of the six outer arrows can be missing.
        int t[3],g[3];
        for(int i=0;i<3;i++){
            int q=code/scale[i]%3-1;
            t[i]=q+(q>=i);
            g[i]=code/next[i]%27;
        }
        for(int x=0;x<64;x++){
            int z=code%27;
            for(int i=0;i<3;i++){
                int r=g[i];
                for(int j=0,k=0;j<3;j++)if(j!=t[i]){
                    if(x>>(2*i+k)&1)r-=(g[i]/scale[j]%3)*scale[j];
                    k++;
                }
                z+=r*next[i];
            }
            ok[z]=true;
        }
    }
    bool valid(int i)const{
        int u=i*3;
        return degree[i]<3||ok[st[i]+27*(st[other[u]]+27*(st[other[u+1]]+27*st[other[u+2]]))];
    }
    bool around(int i,int p)const{
        if(!valid(i))return false;
        int x=3*i;
        for(int a=0;a<3;a++)if(a!=p&&other[x+a]>=0&&!valid(other[x+a]))return false;
        return true;
    }
    void add(int i,int j,int p,int q,int d){
        int x=3*i+p,y=3*j+q;
        other[x]=int8_t(j);other[y]=int8_t(i);target[x]=int8_t(q);target[y]=int8_t(p);
        st[i]+=delta(p,q);st[j]+=delta(q,p);degree[i]++;degree[j]++;
        edges[4*d]=i;edges[4*d+1]=j;edges[4*d+2]=p;edges[4*d+3]=q;
    }
    void del(int i,int j,int p,int q){
        int x=3*i+p,y=3*j+q;
        other[x]=other[y]=target[x]=target[y]=-1;
        st[i]-=delta(p,q);st[j]-=delta(q,p);degree[i]--;degree[j]--;
    }
    void paths(int u,int prev,int code,int l,unsigned seen,uint64_t &cells)const{
        seen|=1u<<u;
        for(int p=0;p<3;p++){
            int x=u*3+p,v=other[x];if(v<0||(seen>>v&1))continue;
            int q=target[x],z=enc(enc(code,prev,p),p,q);
            unsigned a=allow[z];
            if(l<6&&a){
                // Every listed cycle of length <= 6 is required. Its
                // relator forces equality of the endpoint products.
                // With three rows every product occurs exactly twice.
                cells&=(a&(a-1))?0:uint64_t(a)<<(3*v);
            }else if(degree[v]<3)cells&=~(uint64_t(a^7)<<(3*v));
            if(!cells)return;
            if(l<6&&degree[v]>1)paths(v,q,z,l+1,seen,cells);
        }
    }
    bool dfs(int active,int d,uint64_t cells){
        if(nodes>=limit)return false;
        ++nodes;
        if(!cells){
            // Coordinate changes are bijections. Only a positive
            // mathematical certificate may close a complete graph.
            int perm[3]={0,1,2};
            int32_t rel[120];
            do{
                for(int base=0;base<=m;base++){
                    if(!base)std::copy_n(edges,4*d,rel);
                    else{
                        int count=0,tail=0,order[20],id[20];
                        std::fill_n(id,m,-1);
                        for(int z=0;z<m;z++){
                            int root=(base-1+z)%m;
                            if(id[root]>=0)continue;
                            id[root]=tail;order[tail++]=root;
                            for(int u=id[root];u<tail;u++)for(int p=0;p<3;p++){
                                int x=3*order[u]+p,v=other[x];
                                if(id[v]<0){id[v]=tail;order[tail++]=v;}
                                if(u<id[v]){
                                    rel[count++]=u;rel[count++]=id[v];
                                    rel[count++]=p;rel[count++]=target[x];
                                }
                            }
                        }
                        if(count!=4*d)return false;
                    }
                    for(int j=0;j<4*d;j+=4){
                        rel[j+2]=perm[rel[j+2]];rel[j+3]=perm[rel[j+3]];
                    }
                    int r=eng.classify(3,m,rel,d);
                    if(r==3)r=eng.certificate();
                    if(r==1||r==2||r==4)return true;
                }
            }while(std::next_permutation(perm,perm+3));
            return false;
        }
        int x=__builtin_ctzll(cells),p=x%3,u=x/3;
        const int stop=std::min(m,std::max(active,u+1)+1);
        uint64_t avail=cells&((uint64_t(1)<<(3*stop))-1);
        avail&=~(UINT64_C(0x9249249249249249)<<p);
        avail&=~(uint64_t(7)<<(3*u));
        paths(u,p,4+p,1,0,avail);
        while(avail){
            int y=__builtin_ctzll(avail);avail&=avail-1;
            int v=y/3,q=y%3;
            add(u,v,p,q,d);
            if(around(u,p)&&around(v,q)&&
               !dfs(std::max(active,v+1),d+1,cells^(uint64_t(1)<<x)^(uint64_t(1)<<y)))return false;
            del(u,v,p,q);
        }
        return true;
    }
    bool run(const WordCode& start){
        int g=start.n/2;
        if(g>m)return true;
        std::memset(degree,0,sizeof(degree));
        std::memset(st,0,sizeof(st));
        std::memset(other,-1,sizeof(other));
        std::memset(target,-1,sizeof(target));
        uint64_t cells=(uint64_t(1)<<(3*m))-1;
        for(int i=0;i<g;i++){
            int p=start.w[2*i],q=start.w[2*i+1],j=(i+1)%g;
            add(i,j,p,q,i);
            cells^=(uint64_t(1)<<(3*i+p))^(uint64_t(1)<<(3*j+q));
        }
        return dfs(g,g,cells);
    }
public:
    Search(int m,int lim,int& used,Engine& e):m(m),limit(lim),nodes(used),eng(e){}
    bool prove(){
        constexpr size_t length=sizeof(data)/sizeof(data[0]);
        if(length!=541||data[0]!=1||data[1]!=20||digest()!=0xda57708bu)return false;
        size_t k=2;
        while(k+3<length){
            unsigned required=data[k++],total=data[k++],count=data[k++];
            if(!required||required>total||!count||total>length-k||count>length-k-total)return false;
            std::memset(allow,0,sizeof(allow));
            std::memset(ok,0,sizeof(ok));
            WordCode start;
            for(unsigned j=0;j<total;j++){
                WordCode c;
                if(!c.load(data[k++])||(c.n<=12)!=(j<required))return false;
                permit(c);
                if(j+1==required)start=c;
            }
            for(unsigned j=0;j<count;j++){
                unsigned u=data[k++];if(u>=sz)return false;
                permit(int(u));
            }
            if(!run(start))return false;
        }
        return k+1==length&&data[k]==0;
    }
};
} // namespace cubic_detail

inline bool cubicExclude(int m,Engine& engine,int& nodes,int budget=100000){
    nodes=0;
    if(m<4||m>20||(m&1)||budget<1)return false;
    try{
        auto search=std::make_unique<cubic_detail::Search>(m,budget,nodes,engine);
        return search->prove();
    }catch(const std::bad_alloc&){return false;}
}
} // namespace kap
