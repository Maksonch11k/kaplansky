#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>
#include "chains63.hpp"

// Consequences of the raw product equations, independent of the word
// presentation.  Every item denotes D(x,y)=g[x]^{-1}g[y].  See
// proofs/DIFFERENCES_RU.md for normalization and soundness under rollback.
namespace kap {
class Differences {
    // Store both inverse indices once. Simultaneously inverting
    // endpoints preserves distinctness and avoids division per union.
    struct Node { int parent, next, size; uint16_t x,y; };
    struct Pair { int a,b; };
    int rows=0,cols=0,width=0,used=0,conflict=0;
    std::vector<Node> items;
    std::vector<Pair> history,queue;
    std::vector<int> marks,cells,last,links;
    int rev(int z) const {return inv(items[z].y)*width+inv(items[z].x);}
    int inv(int x) const {return x?width-x:0;}
    int index(int x,int y) const {return x*width+y;}
    bool distinct(int x,int y) const {
        if(x==y)return false;
        if(!x||!y||x+y==width)return true;
        return (2*x<width)==(2*y<width) &&
           (std::min(x,width-x)<rows)==(std::min(y,width-y)<rows);
    }
    void attach(int a,int b){
        int i=b;
        do{items[i].parent=a;i=items[i].next;}while(i!=b);
        items[a].size+=items[b].size;
        std::swap(items[a].next,items[b].next);
    }
    void push(int a,int b){
        if(items[a].parent!=items[b].parent)queue.push_back({a,b});
    }
    bool impose(int x,int y){
        queue.clear();
        push(x,y);
        int work=65536;
        while(!queue.empty()){
            auto eq=queue.back();queue.pop_back();
            int a=items[eq.a].parent,b=items[eq.b].parent;
            if(a==b)continue;
            if(items[a].size<items[b].size)std::swap(a,b);
            // Dropping outstanding deductions can only weaken this proof.
            if(int64_t(items[a].size)*items[b].size>work)return false;
            work-=items[a].size*items[b].size;
            const int one=items[0].parent;
            if(a==one||b==one){
                int z=a==one?b:a,t=z;
                do{
                    if(distinct(items[t].x,items[t].y))return true;
                    t=items[t].next;
                }while(t!=z);
            }
            if(items[rev(eq.a)].parent==items[eq.b].parent)push(0,eq.a);
            push(rev(eq.a),rev(eq.b));
            // D(x,y)=D(u,v) implies D(-x,-u)=D(-y,-v).
            int i=a;
            do{
                int sx=items[i].x*width,sy=items[i].y*width;
                int j=b;
                do{
                    push(sx+items[j].x,sy+items[j].y);
                    j=items[j].next;
                }while(j!=b);
                i=items[i].next;
            }while(i!=a);
            history.push_back({a,b});
            attach(a,b);
        }
        return false;
    }
    // Raw pair consistency alone need not admit a complete matching.
    // The caller must explicitly supply the zero-product hypothesis.
    const bool completion;
    bool sized=false;
    // In a D class, positive coordinates represent A and B^-1.
    // Inverting both coordinates yields the two *outer* actions.
    // Vertex zero belongs to each side. All unseen labels are isolated.
    bool chains(int root,int m)const{
        int from[4][Chains63::limit],to[4][Chains63::limit],q[4]={};
        int i=root;
        do{
            int x=inv(items[i].x),y=inv(items[i].y);
            if(x!=y){
                bool rev=2*x>width||2*y>width;
                if(rev){x=inv(x);y=inv(y);}
                if(2*x<width&&2*y<width){
                    int side=-1;
                    if(x<rows&&y<rows)side=0;
                    else if((!x||x>=rows)&&(!y||y>=rows)){
                        side=1;
                        if(x)x-=rows-1;
                        if(y)y-=rows-1;
                    }
                    if(side>=0){
                        const int k=2*rev+side;
                        if(q[k]>=(side?m:rows)-1)return true;
                        from[k][q[k]]=x;to[k][q[k]++]=y;
                    }
                }
            }
            i=items[i].next;
        }while(i!=root);
        if(2*q[0]>=rows||2*q[1]>=m){
            Chains63::Paths a,b;
            if(!a.build(rows,from[0],to[0],q[0])||!b.build(m,from[1],to[1],q[1]))return true;
            if(Chains63::internal(rows,m,a,b)||Chains63::internal(m,rows,b,a))return true;
        }
        for(int k=2;k<4;k++){
            const int n=k==2?rows:m;
            if(2*q[k]<n)continue;
            Chains63::Paths a;
            if(!a.build(n,from[k],to[k],q[k])||Chains63::outer(n,k==2?m:rows,a))return true;
        }
        return false;
    }
    bool support(int begin,int m){
        // Inspect only newly merged classes. Stopping early weakens the
        // test and never changes the union/rollback state.
        const int one=items[0].parent;
        int credit=2048;
        for(int j=begin;j<int(history.size());j++){
            int a=history[j].a;
            if(items[a].parent!=a||items[a].size*2<rows||a==one)continue;
            if((credit-=items[a].size)<0)break;
            if(chains(a,m))return true;
        }
        return false;
    }
    void init(int n,int m,int active){
        // Grow with the exposed columns, not the whole rectangular board.
        rows=n;cols=std::min(m,std::max(16,2*active));width=2*(rows+cols)-3;
        used=conflict=0;history.clear();
        items.resize(width*width);
        for(int x=0;x<width;x++)for(int y=0;y<width;y++){
            int i=index(x,y);items[i]={i,i,1,uint16_t(inv(x)),uint16_t(inv(y))};
        }
        for(int x=1;x<width;++x){
            attach(0,index(x,x));
            attach(index(0,x),index(inv(x),0));
        }
        marks.resize(n*m/2+1);marks[0]=0;
        cells.resize(rows*cols);
        // A[p]=a[0]^-1 a[p], B[i]=b[i] b[1]^-1.
        // Vertices represent A[p] and B[i]^-1 and their inverses.
        for(int i=0;i<cols;i++){
            int c=i==1?0:rows-1+(i==0?1:i);
            for(int p=0;p<rows;p++)cells[i*rows+p]=index(inv(p),inv(c));
        }
        last.assign(items.size(),-1);
        links.resize(rows*cols);
    }
public:
    explicit Differences(bool complete=false):completion(complete){}
    bool bySize()const{return sized;}
    void rewind(int depth){
        if(depth>=used)return;
        conflict=0;sized=false;
        while(int(history.size())>marks[depth]){
            auto it=history.back();history.pop_back();
            auto a=it.a,b=it.b;
            std::swap(items[a].next,items[b].next);
            items[a].size-=items[b].size;
            int t=b;
            do{items[t].parent=b;t=items[t].next;}while(t!=b);
        }
        used=depth;
    }
    int check(int n,int m,int active,const int32_t* edges,int depth){
        if(conflict)return conflict;
        if(active>cols)init(n,m,active);
        while(used<depth){
            auto e=edges+4*used;
            bool failed=impose(cells[e[0]*n+e[2]],cells[e[1]*n+e[3]]);
            marks[++used]=int(history.size());
            if(failed)return conflict=used;
            if(completion&&support(marks[used-1],m)){sized=true;return conflict=used;}
        }
        return 0;
    }
    const int* overlay(int active,int depth){
        if(!used||used!=depth||conflict)return nullptr;
        const int len=active*rows;
        int ties=0;
        for(int c=0;c<len;c++){
            int& prev=last[items[cells[c]].parent];
            links[c]=prev;
            ties+=prev!=-1;
            prev=c;
        }
        for(int c=0;c<len;c++)last[items[cells[c]].parent]=-1;
        return ties>depth?links.data():nullptr;
    }
};
}
