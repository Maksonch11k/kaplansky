#pragma once
#include <algorithm>
#include <array>
#include <numeric>
#include <vector>
#include <stdexcept>
#include <cstdint>

extern "C" int kap_label66(int,size_t,size_t*,int*,int*,int*,int*,int*,int,
                            void(*)(void*,const int*),void*);
extern "C" void kap_free66();

namespace kap::iso66 {
// Acting on rows and columns separately loses correlations. Take the
// transitive closure of the generators acting on the Cartesian product.
struct Cells {
    int n,m;
    std::vector<int> parent;
    Cells(int rows,int cols):n(rows),m(cols),parent(n*m){
        std::iota(parent.begin(),parent.end(),0);
    }
    int find(int x){
        while(x!=parent[x])x=parent[x]=parent[parent[x]];
        return x;
    }
    void join(int x,int y){
        x=find(x);y=find(y);
        if(x!=y)parent[std::max(x,y)]=std::min(x,y);
    }
    static void generator(void *data,const int *g){
        auto &c=*static_cast<Cells*>(data);
        for(int j=0;j<c.m;j++){
            const int v=g[c.n+j]-c.n;
            for(int p=0;p<c.n;p++)if(v!=j||g[p]!=p)
                c.join(j*c.n+p,v*c.n+g[p]);
        }
    }
};

// Vertex colours are represented by consecutive blocks in lab/ptn.
// Each occupied cell is a vertex incident with its own row, its own
// column and its unique mate. Free cells are implicit.
struct Graph {
    int size;
    std::vector<int> lab,ptn,orbit,degree,adj;
    std::vector<size_t> start;
    std::vector<std::pair<int,int>> links;
    explicit Graph(int k):size(k),orbit(k),degree(k),start(k){
        lab.reserve(k);ptn.reserve(k);
    }
    void block(int a,int b,int x=-1,int y=-1){
        size_t old=lab.size();
        for(int i=a;i<b;++i)if(i!=x&&i!=y){lab.push_back(i);ptn.push_back(1);}
        if(lab.size()!=old)ptn.back()=0;
        if(x>=a&&x<b){lab.push_back(x);ptn.push_back(0);}
        if(y>=a&&y<b&&y!=x){lab.push_back(y);ptn.push_back(0);}
    }
    void link(int a,int b){
        links.emplace_back(a,b);++degree[a];++degree[b];
    }
    Graph(int n,int m,const int32_t *edges,int count,bool centre,int pivot):
          Graph(n+m+2*count){
        block(0,n,pivot<0?-1:pivot%n);
        block(n,n+m,centre?n:-1,pivot<0?-1:n+pivot/n);
        block(n+m,size);
        links.reserve(5*count);
        for(int k=0;k<count;k++){
            const int32_t *e=edges+4*k;
            const int x=n+m+2*k;
            link(x,e[2]);link(x,n+e[0]);
            link(x+1,e[3]);link(x+1,n+e[1]);
            link(x,x+1);
        }
    }
    // In a pivoted graph the first n-1 labels are non-pivot rows.
    // Individualise the specified subset without splitting its complement.
    void fixRows(int n,const bool* fixed){
        const int stop=int(std::partition(lab.begin(),lab.begin()+n-1,
            [fixed](int i){return !fixed[i];})-lab.begin());
        std::fill(ptn.begin()+std::max(0,stop-1),ptn.begin()+n,0);
    }
    void run(bool canonical,Cells *cells=nullptr){
        size_t offset=0;
        for(int i=0;i<size;i++){start[i]=offset;offset+=degree[i];degree[i]=0;}
        adj.resize(offset);
        for(auto [a,b]:links){
            adj[start[a]+degree[a]++]=b;
            adj[start[b]+degree[b]++]=a;
        }
        // Stable adjacency order also makes the raw labelling reproducible.
        for(int i=0;i<size;i++)if(degree[i]>1)
            std::sort(adj.begin()+start[i],adj.begin()+start[i]+degree[i]);
        if(kap_label66(size,offset,start.data(),degree.data(),adj.data(),lab.data(),
                       ptn.data(),orbit.data(),canonical,cells?Cells::generator:nullptr,cells))
            throw std::runtime_error("nauty labelling error");
    }
};

// Label the directed, uncoloured function graph using distinct tail
// and head vertices. Colour classes keep the first n labels on rows.
inline std::vector<int> order(const std::vector<int>& f){
    int n=int(f.size());
    Graph g(3*n);
    for(int i=0;i<3*n;i+=n)g.block(i,i+n);
    for(int i=0;i<n;++i){
        g.link(i,n+i);g.link(n+i,2*n+i);g.link(2*n+i,f[i]);
    }
    g.run(true);
    g.lab.resize(n);
    return std::move(g.lab);
}

// Two leaves with the same target have distinct colours. Swap their
// colours if the first occurrence outside this pair is in inverse order.
// Each swap strictly decreases the restricted-growth word after renaming.
// This makes the cheap, identical earlierLeaves() rejection safe.
inline void sortLeaves(const std::vector<int>& f,std::vector<int>& colours){
    const int n=int(f.size());
    int indegree[128]{};
    for(int q:f)++indegree[q];
    for(;;){
        int first[129],next[129],last[128],pos[128]{};
        std::fill_n(first,n+1,n);std::fill_n(next,n+1,n);
        for(int i=n-1;i>=0;i--){
            int c=colours[i];next[c]=first[c];first[c]=i;
        }
        bool sorted=true;
        for(int i=0;i<n;i++)if(!indegree[i]){
            int c=colours[i],q=f[i],other=first[c]==i?next[c]:first[c];
            if(other<pos[q]){
                std::swap(colours[i],colours[last[q]]);
                sorted=false;break;
            }
            pos[q]=other;last[q]=i;
        }
        if(sorted)return;
    }
}

// One representative *in the existing catalogue*, without a visited
// table. First canonicalise the rooted coloured star. Then transport
// its canonical function back to the catalogue's fixed function f.
// Both order() calls depend only on their function. An automorphism
// chosen differently by nauty cannot affect the canonical input word.
inline std::vector<int> transport(int n,int width,const int32_t *edges,
                                  const std::vector<int>& f,const std::vector<int>& dst){
    Graph g(n,width,edges,n,true,-1);
    g.run(true);
    std::vector<int> rev(n),canonical(n),colours(n),back(n);
    for(int i=0;i<n;i++)rev[g.lab[i]]=i;
    for(int i=0;i<n;i++)canonical[i]=rev[f[g.lab[i]]];
    const auto src=order(canonical);
    for(int i=0;i<n;i++)back[src[i]]=dst[i];
    for(int i=0;i<n;i++){
        if(back[canonical[i]]!=f[back[i]])throw std::runtime_error("star transport failed");
        colours[back[i]]=edges[4*g.lab[i]+1];
    }
    sortLeaves(f,colours);
    int rename[129]{},seen=0;
    for(int &c:colours){
        if(!rename[c])rename[c]=++seen;
        c=rename[c];
    }
    return colours;
}

// The planner visits many colourings of the same f consecutively.
// For a small centraliser an exhaustive lexicographic comparison is
// faster than labelling each graph separately. The decision depends
// ONLY on f. A truncated group is never used for a comparison.
class StarSelector {
    using Perm=std::array<uint8_t,12>;
    std::vector<int> f,dst;
    std::vector<Perm> perms;
    Perm image{},degree{};
    int remaining=0;
    bool enumerate(int p,unsigned used){
        if(--remaining<0)return false;
        if(p==int(f.size())){perms.push_back(image);return true;}
        for(int r=0;r<int(f.size());r++){
            if((used>>r&1)||degree[r]!=degree[p])continue;
            bool ok=true;
            for(int i=0;i<p;i++){
                if((f[p]==i)!=(f[r]==image[i])||(f[i]==p)!=(f[image[i]]==r)){
                    ok=false;break;
                }
            }
            if(!ok)continue;
            image[p]=uint8_t(r);
            if(!enumerate(p+1,used|(1u<<r)))return false;
        }
        return true;
    }
public:
    std::vector<int> representative(int n,int width,const int32_t *edges){
        bool same=int(f.size())==n;
        for(int i=0;same&&i<n;i++)same=f[i]==edges[4*i+3];
        if(!same){
            f.resize(n);perms.clear();dst.clear();
            for(int i=0;i<n;i++)f[i]=edges[4*i+3];
            if(n<=12){
                degree.fill(0);
                for(int q:f)++degree[q];
                remaining=4096;
                if(!enumerate(0,0))perms.clear();
            }
            if(perms.empty())dst=order(f);
        }
        if(perms.empty())return transport(n,width,edges,f,dst);
        uint64_t best=UINT64_MAX;
        for(const auto& g:perms){
            uint8_t rename[13]{},count=0;
            uint64_t word=0;
            for(int i=0;i<n;i++){
                int c=edges[4*g[i]+1];
                if(!rename[c])rename[c]=++count;
                word=(word<<4)|rename[c];
            }
            best=std::min(best,word);
        }
        std::vector<int> colours(n);
        for(int i=n-1;i>=0;i--){colours[i]=int(best&15);best>>=4;}
        return colours;
    }
};
} // namespace kap::iso66
