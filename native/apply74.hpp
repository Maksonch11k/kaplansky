#pragma once
#include "nogoods.hpp"
#include <atomic>
#include <array>
#include <memory>
#include <vector>
#include <cstdint>
#include <stdexcept>
#include <limits>

// A rule is a sequence of instructions "read this cell pair, binding
// these coordinates, or matching earlier bindings". Columns and rows
// have disjoint host name spaces. The order is for selectivity ONLY.
// Each actual pair can arrive in either orientation and in any order.
namespace kap::apply74 {
using Id=uint32_t;
struct Token {
    Id bits;
    int operator[](int i)const{return (bits>>(8*i))&255;}
};
struct Node {
    Token edge{};
    Id next=0;
    std::atomic<Id> child{0},proof{0};
};
struct Proof {
    unsigned char key[73]{};
    unsigned char length=0;
    std::atomic<int8_t> verified{0};
};
// Append-only, single producer. No allocation can relocate a published
// node that another search thread may be using.
template<class T> struct Arena {
    static constexpr int shift=16;
    static constexpr size_t width=size_t(1)<<shift;
    std::vector<std::unique_ptr<T[]>> owned;
    std::unique_ptr<std::atomic<T*>[]> pages{new std::atomic<T*>[width]};
    Id last=0;
    T& operator[](Id pos)const{
        return pages[pos>>shift].load(std::memory_order_acquire)[pos&(width-1)];
    }
    Id add(){
        if(last==std::numeric_limits<Id>::max())throw std::overflow_error("pair index address space");
        Id pos=last+1;
        if((pos>>shift)==owned.size()){
            owned.emplace_back(new T[width]);
            pages[pos>>shift].store(owned.back().get(),std::memory_order_release);
        }
        return last=pos;
    }
};

class Index {
    // All four coordinates of every pair are retained. The next edge
    // prefers a cell whose row AND column are known (at most one mate).
    static void order(const PairRule& r,Token* path){
        int name[72],degree[72]{},v[18][4];
        std::fill_n(name,72,-1);
        for(int i=0;i<r.count;i++)for(int j=0;j<4;j++){
            v[i][j]=r.edge[4*i+j]+(j>=2?36:0);
            ++degree[v[i][j]];
        }
        int seed=0;
        // Score the closure reached with no free choice of a second
        // edge: specifying a cell uniquely fixes its partner.
        unsigned bestScore=0;
        for(int i=0;i<r.count;i++){
            uint64_t C=0,R=0;
            unsigned used=0;int a=i,d=0;
            unsigned score=0;
            do{
                auto z=v[a];
                C|=(1ull<<z[0])|(1ull<<z[1]);R|=(1ull<<(z[2]-36))|(1ull<<(z[3]-36));
                used|=1u<<a;d++;
                int pick=-1,high=-1;
                for(unsigned rest=((1u<<r.count)-1)^used;rest;rest&=rest-1){
                    int j=__builtin_ctz(rest);
                    auto p=v[j];
                    int x=(C>>p[0])&1,y=(C>>p[1])&1,u=(R>>(p[2]-36))&1,w=(R>>(p[3]-36))&1;
                    int q=16*((x&&u)||(y&&w))+4*(x+y+u+w)+((x&&y)+(u&&w));
                    if(q>high){pick=j;high=q;}
                }
                if(d<=5)score=score*64+high+1;
                if(d>=5||pick<0)break;
                a=pick;
            }while(true);
            if(score>bestScore){bestScore=score;seed=i;}
        }
        int count=0;
        unsigned left=(1u<<r.count)-1;
        for(int at=0;left;at++){
            int best=-1,pick=0,rev=0;
            for(unsigned mask=left;mask;mask&=mask-1){
                int i=__builtin_ctz(mask);
                const auto* x=v[i];
                int x0=name[x[0]]>=0,x1=name[x[1]]>=0,y0=name[x[2]]>=0,y1=name[x[3]]>=0;
                int a=2*x0+y0,b=2*x1+y1;
                int w0=degree[x[0]]+degree[x[2]],w1=degree[x[1]]+degree[x[3]];
                int score=10000*(a==3||b==3)+1000*(x0+x1+y0+y1)+
                          100*(x0*x1+y0*y1)+w0+w1;
                if(!at&&i==seed)score+=50000;
                if(score>best){
                    best=score;pick=i;
                    rev=a<b||(a==b&&(w0<w1||(w0==w1&&name[x[0]]>name[x[1]])));
                }
            }
            left^=1u<<pick;
            Id code=0;
            for(int j=0;j<4;j++){
                int& z=name[v[pick][j^rev]];
                if(z<0)z=count++;
                code|=Id(z)<<(8*j);
            }
            path[at]={code};
        }
    }
public:
    const int n,m;
    Arena<Node> nodes;
    Arena<Proof> proofs;
    std::atomic<Id> published{0};
    std::atomic_flag writing=ATOMIC_FLAG_INIT;
    size_t accepted=0;
    Index(int n_,int m_):n(n_),m(m_){nodes.add();}
    bool add(const PairRule& r){
        if(r.cols>m||r.rows>n||(r.allRows&&r.rows!=n))return false;
        Token path[18];
        order(r,path);
        Id parent=1;
        for(int i=0;i<r.count;i++){
            auto& p=nodes[parent];
            Id head=p.child.load(std::memory_order_relaxed),s=head;
            while(s&&nodes[s].edge.bits!=path[i].bits)s=nodes[s].next;
            if(!s){
                s=nodes.add();
                auto& node=nodes[s];node.edge=path[i];node.next=head;
                p.child.store(s,std::memory_order_release);
            }
            parent=s;
        }
        auto& dst=nodes[parent].proof;
        if(dst.load(std::memory_order_relaxed))return false;
        int32_t key[73];
        const int length=r.pack(key);
        Id id=proofs.add();auto& proof=proofs[id];
        proof.length=length;
        for(int i=0;i<length;i++)proof.key[i]=key[i];
        dst.store(id,std::memory_order_release);
        ++accepted;
        return true;
    }
    void publish(){published.store(proofs.last,std::memory_order_release);}
};

// Incremental join of a trie prefix with the remaining pairs of the
// host. A watch carries a partial pair of one-to-one maps. It can only
// wake when the required cell, row, column or pair of coordinates arrives.
class Matcher {
    using Label=uint16_t;
    struct Watch { Id node;int length;size_t base; };
    struct Step { int x[4];size_t watches,names; };
    struct Arc {int x[4],prev[7];};
    std::shared_ptr<Index> db;
    Id version=0,winner=0;
    int n,m,slot[7];
    std::vector<Step> path;
    std::vector<Arc> arcs;
    std::vector<int> head;
    // Keep an empty large diagram sparse. A page is allocated on the
    // first actual watch, never discarded or capped during a search.
    class Buckets {
        using List=std::vector<Watch>;
        static constexpr size_t width=128;
        std::vector<std::unique_ptr<List[]>> pages;
    public:
        void resize(size_t n){pages.resize((n+width-1)/width);}
        List& operator[](size_t i){
            auto& p=pages[i/width];
            if(!p)p.reset(new List[width]);
            return p[i%width];
        }
        const List& read(size_t i)const{
            static const List empty;
            const auto& p=pages[i/width];
            return p?p[i%width]:empty;
        }
    };
    Buckets waiting,finalStep;
    std::vector<int> watches;
    std::vector<Label> names;
    Label bind[72];
    int key(int kind,const int* a)const{
        switch(kind){
        case 0:return 0;
        case 1:return slot[1]+a[0];
        case 2:return slot[2]+a[2]-m;
        case 3:return slot[3]+a[0]*m+a[1];
        case 4:return slot[4]+(a[2]-m)*n+a[3]-m;
        case 5:return slot[5]+a[0]*n+a[2]-m;
        default:return slot[6]+a[0]*n+a[3]-m;
        }
    }
    int address(Token x,int len,int& kind)const{
        const bool a=x[0]<len,b=x[1]<len,c=x[2]<len,d=x[3]<len;
        if(a&&c){kind=5;return slot[5]+bind[x[0]]*n+bind[x[2]]-m;}
        if(a&&b){kind=3;return slot[3]+bind[x[0]]*m+bind[x[1]];}
        if(c&&d){kind=4;return slot[4]+(bind[x[2]]-m)*n+bind[x[3]]-m;}
        if(a&&d){kind=6;return slot[6]+bind[x[0]]*n+bind[x[3]]-m;}
        if(a){kind=1;return slot[1]+bind[x[0]];}
        if(c){kind=2;return slot[2]+bind[x[2]]-m;}
        kind=0;return 0;
    }
    bool prove(Id id,RuleBank& bank){
        auto& p=db->proofs[id];
        int state=p.verified.load(std::memory_order_relaxed);
        if(state<0)return false;
        int32_t key[73];std::copy_n(p.key,p.length,key);
        PairRule r;
        if(!r.decode(key,p.length))return false;
        if(!state){
            int code=bank.prove(r,r.allRows);
            bool ok=code==1||(code==2&&r.allRows&&r.rows==n);
            p.verified.store(ok?1:-1,std::memory_order_relaxed);
            if(!ok)return false;
        }
        winner=id;bank.winner=r;return true;
    }
    template<bool commit,bool lastOnly=false> bool extend(Id id,int len,const int* x,RuleBank& bank){
        Node& node=db->nodes[id];
        Token t=node.edge;
        int end=len;
        for(int i=0;i<4;i++){
            int v=t[i];
            if(v<len){if(bind[v]!=x[i])return false;}
            else{
                for(int j=0;j<len;j++)if(bind[j]==x[i])return false;
                bind[end++]=Label(x[i]);
            }
        }
        const Id proof=node.proof.load(std::memory_order_acquire);
        if(proof&&proof<=version&&prove(proof,bank))return true;
        if(lastOnly)return false;
        size_t base=0;
        for(Id child=node.child.load(std::memory_order_acquire);child;child=db->nodes[child].next){
            int kind,k=address(db->nodes[child].edge,end,kind);
            // Once a concrete cell is occupied, no future edge can reuse it.
            if(commit&&(kind!=5||head[k]<0)){
                if(!base){base=names.size()+1;names.insert(names.end(),bind,bind+end);}
                const auto p=db->nodes[child].proof.load(std::memory_order_acquire);
                // Remember individual terminal moves separately. They do
                // not need a traversal of any of the longer branches.
                if(p&&p<=version){
                    finalStep[k].push_back({child,end,base-1});
                    watches.push_back(~k);
                }
                if(!p||p>version||db->nodes[child].child.load(std::memory_order_acquire)){
                    watches.push_back(k);
                    waiting[k].push_back({child,end,base-1});
                }
            }
            for(int i=head[k];i>=0;i=arcs[i].prev[kind])
                if(extend<commit>(child,end,arcs[i].x,bank))return true;
        }
        return false;
    }
    void pop(){
        auto& last=path.back();
        while(watches.size()>last.watches){
            int k=watches.back();
            if(k<0)finalStep[~k].pop_back();else waiting[k].pop_back();
            watches.pop_back();
        }
        names.resize(last.names);
        for(int r=0;r<2;r++){
            const auto& a=arcs.back();
            for(int k=0;k<7;k++)head[key(k,a.x)]=a.prev[k];
            arcs.pop_back();
        }
        path.pop_back();winner=0;
    }
    bool closes(const int32_t* e,RuleBank& bank){
        for(int rev=0;rev<2;rev++){
            int x[4]={e[rev],e[1^rev],m+e[2^rev],m+e[3^rev]};
            for(int kind=6;kind>=0;--kind)
                for(const auto& w:finalStep.read(key(kind,x))){
                    std::copy_n(names.data()+w.base,w.length,bind);
                    if(extend<false,true>(w.node,w.length,x,bank))return true;
                }
        }
        return false;
    }
    template<bool commit> bool push(const int32_t* e,RuleBank& bank){
        path.push_back({{e[0],e[1],e[2],e[3]},watches.size(),names.size()});
        for(int rev=0;rev<2;rev++){
            Arc a{{e[rev],e[1^rev],m+e[2^rev],m+e[3^rev]},{}};
            for(int k=0;k<7;k++){
                const auto t=key(k,a.x);a.prev[k]=head[t];head[t]=int(arcs.size());
            }
            arcs.push_back(a);
        }
        // A newly published rule may close an already materialised
        // ancestor during restore. Record the winning edge in the trail
        // so its proof remains valid only until we backtrack past it.
        if(commit&&closes(e,bank))return true;
        size_t until[2][7];
        for(int rev=0;rev<2;rev++)for(int k=0;k<7;k++)
            until[rev][k]=waiting.read(key(k,arcs[arcs.size()-2+rev].x)).size();
        for(int rev=0;rev<2;rev++){
            const int* x=arcs[arcs.size()-2+rev].x;
            for(int kind=6;kind>=0;kind--){
                const auto& bucket=waiting.read(key(kind,x));
                for(size_t at=0;at<until[rev][kind];at++){
                    const Watch w=bucket[at];
                    std::copy_n(names.data()+w.base,w.length,bind);
                    if(extend<commit>(w.node,w.length,x,bank))return true;
                }
            }
            Id root=db->nodes[1].child.load(std::memory_order_acquire);
            if(root&&extend<commit>(root,0,x,bank))return true;
        }
        return false;
    }
public:
    Id generation()const{return version;}
    size_t watchCount()const{return watches.size();}
    explicit Matcher(std::shared_ptr<Index> source):db(std::move(source)),n(db->n),m(db->m){
        slot[0]=0;slot[1]=1;slot[2]=1+m;slot[3]=slot[2]+n;
        slot[4]=slot[3]+m*m;slot[5]=slot[4]+n*n;slot[6]=slot[5]+m*n;
        head.resize(slot[6]+m*n,-1);waiting.resize(head.size());finalStep.resize(head.size());
    }
    void refresh(){
        Id latest=db->published.load(std::memory_order_acquire);
        if(version!=latest){
            while(!path.empty())pop();
            version=latest;
        }
    }
    // Full and preview have the same trail. Neither inserts the proposed
    // pair permanently. Only a later child commits its parent to the trail.
    bool check(int rows,int cols,const int32_t* E,int depth,RuleBank& bank,bool preview=false){
        if(!version||rows!=n||cols!=m||depth<2)return false;
        int common=0;
        while(common<depth-1&&size_t(common)<path.size()&&std::equal(E+4*common,E+4*common+4,path[common].x))++common;
        while(path.size()>size_t(common))pop();
        if(winner)return prove(winner,bank);
        for(int i=common;i<depth;i++){
            auto e=E+4*i;
            if(unsigned(e[0])>=unsigned(m)||unsigned(e[1])>=unsigned(m)||unsigned(e[2])>=unsigned(n)||
               unsigned(e[3])>=unsigned(n)||e[0]==e[1]||e[2]==e[3])throw std::invalid_argument("invalid pair");
            if(i+1==depth){
                if(closes(e,bank)){winner=0;return true;}
                if(preview)return false;
                bool hit=push<false>(e,bank);pop();return hit;
            }
            if(push<true>(e,bank))return true;
        }
        return false;
    }
};
}

