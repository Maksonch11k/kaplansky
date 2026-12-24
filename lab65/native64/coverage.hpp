#pragma once
#include "kap_engine.hpp"
#include "map_state.hpp"
#include "matching63.hpp"
#include "chains63.hpp"
#include "relation_data.hpp"
#include <cstdint>

namespace kap {
// A necessary condition on unpaired products. The only algebraic
// assumption for the table is a pair of generators of the row subgroup.
// Support sizes, order of the columns and width do not enter the table.
class Coverage {
    // A witness for packing existing cells may leave future columns
    // unfilled. Demand their full coverage only for a complete diagram.
    const bool completion;
    using Mask=uint32_t;
    static constexpr int limit=32, maxWord=36;
    struct Product {
        int32_t p[2*maxWord];
        int len;
        int i,row;
        void set(int v,int n,const Word *w){
            len=0;i=v/n;row=v%n;
            for(int x:w[row])p[len++]=x;
            for(int x:w[n+i]){
                if(len&&p[len-1]==-x)--len;
                else p[len++]=x;
            }
        }
    };
    struct Equation {
        int32_t p[6*maxWord];
        int len=0;
        void push(int x){
            if(len&&p[len-1]==-x)--len;
            else p[len++]=x;
        }
        int shared(const Product& a,const Product& b,Word s,Word r){
            // X=s*C, Y=r*C imply X Y^-1 r s^-1 = 1.
            for(int i=0;i<a.len;i++)push(a.p[i]);
            for(int i=b.len;i;)push(-b.p[--i]);
            for(int x:r)push(x);
            for(int i=s.n;i;)push(-s[--i]);
            if(len>1&&p[len-1]==-p[0]){
                int k=1;while(k*2<len&&p[k]==-p[len-1-k])++k;
                return label({p+k,len-2*k});
            }
            return label({p,len});
        }
    };
    static int direct(const Product& a,const Product& b){
        // Free reduction of X Y^-1 cancels the shared suffix.
        int i=a.len,j=b.len,k=0;
        while(i&&j&&a.p[i-1]==b.p[j-1]){--i;--j;}
        while(k<i&&k<j&&a.p[k]==b.p[k])++k;
        // A whole word may have disappeared. Finish cyclic reduction
        // inside the remaining segment before reading its label.
        if(k==i||k==j){
            auto p=k==i?b.p:a.p;
            return label(Engine::root({p+k,i+j-2*k}));
        }
        if(i+j-2*k>relation_data::cost)return 1;
        int32_t buf[relation_data::cost];
        int u=0;
        for(int p=k;p<i;p++)buf[u++]=a.p[p];
        for(int p=j;p>k;)buf[u++]=-b.p[--p];
        return label({buf,u});
    }
    struct Edge { Mask ends;int id; };
    static int count(Mask m){return Matching63::count(m);}
    // When just one column C remains, its n cells must have n different
    // internal partners. An isolated product X must be one of them.
    // Try every X=a_s C. Dummy rows may only consume nonisolated cells.
    static bool lastColumn(const Product* a,int b,Mask live,int k,int n,
                           MapState& state,const Word *w,int c1,int c2){
        if(b<n)return true;
        Mask forced=Matching63::all(b)^live;
        if(!forced)return false;
        const int x=Matching63::first(forced);
        for(int s=0;s<n;s++){
            if(s==a[x].row||!state.fits(a[x].i,k,a[x].row,s))continue;
            Matching63 assignment;
            assignment.adj[s]=Matching63::bit(x);
            for(int r=0;r<n;r++)if(r!=s){
                for(int y=0;y<b;y++)if(y!=x&&r!=a[y].row&&state.fits(a[y].i,k,a[y].row,r)){
                    Equation eq;
                    int d=eq.shared(a[x],a[y],w[s],w[r]);
                    if(possible(c1,d)&&possible(c2,d))assignment.adj[r]|=Matching63::bit(y);
                }
                if(!assignment.adj[r])break;
            }
            for(int i=n;i<b;i++)assignment.adj[i]=live;
            if(assignment.perfect(b))return false;
        }
        return true;
    }
    // Two new columns have equally many old partners. A product with
    // no internal edge must use one of the new columns. Naming it C,
    // enumerate each possible X = a_s C and count the rows that can
    // still have old partners. Reusing an old partner only overestimates.
    static bool twoColumns(const Product* a,int b,Mask live,int k,int n,
                           MapState& state,const Word *w,int c1,int c2){
        Mask forced=Matching63::all(b)^live;
        if(!forced)return false;
        int need=std::max(quota(n,k+2,2),(count(forced)+1)/2);
        int x=Matching63::first(forced);
        for(int s=0;s<n;s++){
            if(s==a[x].row||!state.fits(a[x].i,k,a[x].row,s))continue;
            int have=1;
            for(int r=0;r<n;r++)if(r!=s){
                for(int y=0;y<b;y++)if(y!=x&&r!=a[y].row&&state.fits(a[y].i,k,a[y].row,r)){
                    Equation eq;
                    int d=eq.shared(a[x],a[y],w[s],w[r]);
                    if(!possible(c1,d)||!possible(c2,d))continue;
                    if(++have>=need)return false;
                    break;
                }
            }
        }
        return true;
    }
    // A set of cells which need pairwise distinct new columns.
    static bool excess(const Product* a,int b,Mask live,int k,int n,int missing,
                       MapState& state,const Word *w,int c1,int c2,int c3=1){
        if(b-count(live)<=missing)return false;
        int keep[limit],used=0;
        for(int i=0;i<b;i++){
            if(live&(Mask(1)<<i))continue;
            bool shared=false;
            for(int j=0;j<used&&!shared;j++){
                const auto &x=a[i],&y=a[keep[j]];
                for(int s=0;s<n&&!shared;s++)if(s!=x.row&&state.fits(x.i,k,x.row,s)){
                    for(int r=0;r<n;r++)if(r!=s&&r!=y.row&&state.fits(y.i,k,y.row,r)){
                        Equation eq;
                        int d=eq.shared(x,y,w[s],w[r]);
                        if(possible(c1,d)&&possible(c2,d)&&possible(c3,d)){shared=true;break;}
                    }
                }
            }
            if(!shared){
                keep[used++]=i;
                if(used>missing)return true;
            }
        }
        return false;
    }
public:
    explicit Coverage(bool complete=false):completion(complete){}
    // A pair of new columns contains at most h matched cell pairs.
    // Thus each new column needs at least n-(t-1)h old partners.
    static int quota(int n,int m,int t){
        int h=n-(Chains63::twoPaths(n,m)?3:2);
        return std::max(0,n-(t-1)*h);
    }
    bool vacancies(int n,int m,int k,int depth){
        int t=m-k;
        if(!completion||!t||n*k-2*depth>=t*quota(n,m,t))return false;
        ++checks;++blocked;
        return true;
    }
    int checks=0,blocked=0,algebra=0;
    // 0 is impossible, 1 unknown. Each later digit is either 1
    // (opposite sign), or 00/01 (same sign, generator 1/2).
    // Only use cyclically reduced words on the dense two-letter alphabet.
    static int label(Word w){
        if(!w.n||w.n>relation_data::cost)return 1;
        int p=w[0],cost=w.n;
        uint32_t key=4+2*(std::abs(p)-1)+(p<0);
        for(int j=1;j<w.n;j++){
            const int v=w[j];
            unsigned change=unsigned((p<0)!=(v<0));
            key=(key<<(2-change))+(change|unsigned(std::abs(v)-1));
            cost+=1-change;
            p=v;
        }
        cost+=((p<0)==(w[0]<0));
        return cost>relation_data::cost?1:relation_data::ids[key];
    }
    static bool possible(int a,int b){
        if(a<=1||b<=1)return a&&b;
        using namespace relation_data;
        int j=relation_data::rename[relation_data::move[a]*relation_data::count+b];
        return (pairs[offset[a]*stride+(j>>6)]>>(j&63))&1;
    }
    bool rejects(const std::vector<Word>& words){
        int seen[6],n=0;
        for(Word w:words){
            int d=label(w);
            if(!d){++algebra;return true;}
            if(d==1)continue;
            for(int j=0;j<n;j++)if(!possible(seen[j],d)){++algebra;return true;}
            if(n<6)seen[n++]=d;
        }
        return false;
    }
    bool reject(const Engine::Basis &base,int n,int m,int k,int depth,int first,
                MapState& state){
        int b=n*k-2*depth,t=m-k,need=b-n*t;
        if(base.r!=2||b<4||b>limit||b<=t||t>7||base.n!=n||base.k!=k)return false;
        int c1=1,c2=1;
        const auto w=base.words.data();
        for(size_t j=n+k;j<base.words.size();j++){
            int c=label(w[j]);
            if(!possible(c,c1)||!possible(c,c2)){++algebra;return true;}
            if(c>1){c2=c1;c1=c;}
        }
        // When the words are long, most potential edges would be
        // unknown. A missed attempt leaves the original traversal intact.
        if(b>20&&c1==1)return false;
        int total=0;
        for(int i=0;i<n+k;i++){
            if(w[i].n>maxWord)return false;
            total+=w[i].n;
        }
        if(total>6*(n+k))return false;
        int size=0;
        Product a[limit];
        for(int v=first;v<n*k;v++)if(state.target[v]<0){
            if(size>=b)return false;
            a[size++].set(v,n,w);
        }
        if(size!=b)return false;
        ++checks;
        Edge es[limit*(limit-1)/2];
        Mask any=0,free=0;
        int num=0;
        for(int i=0;i<b;i++){
            auto &x=a[i];
            for(int j=i+1;j<b;j++){
                auto &y=a[j];
                if(x.i==y.i||x.row==y.row)continue;
                int id=direct(x,y);
                if(!possible(c1,id)||!possible(c2,id)||
                   !state.fits(x.i,y.i,x.row,y.row))continue;
                Mask mask=(Mask(1)<<i)|(Mask(1)<<j);
                es[num++]={mask,id};
                any|=mask;
                if(id==1) {
                    free|=mask;
                    if(count(free)>=b-t)return false;
                }
            }
        }
        auto insufficient=[&](Mask live){
            return count(live)<need||(t&&excess(a,b,live,k,n,t,state,w,c1,c2));
        };
        if(insufficient(any)){++blocked;return true;}
        if(completion&&t==1&&lastColumn(a,b,any,k,n,state,w,c1,c2)){++blocked;return true;}
        if(completion&&t==2&&twoColumns(a,b,any,k,n,state,w,c1,c2)){++blocked;return true;}
        if(need>2&&num<=100){
            Matching63 graph;
            for(int j=0;j<num;j++)graph.add(es[j].ends);
            if(graph.shortfall(any,need)){++blocked;return true;}
        }
        if(need<=2||num>100||count(free)>=b-t)return false;
        // Supposing a particular edge is used, all other internal
        // edges must be disjoint from it and compatible with its label.
        Mask live=0;
        for(int i=0;i<num;i++){
            auto e=es[i];
            if((live&e.ends)==e.ends)continue;
            Mask reach=e.ends;
            Matching63 graph;
            for(int j=0;j<num;j++){
                auto u=es[j];
                if(!(e.ends&u.ends)&&possible(e.id,u.id)){
                    reach|=u.ends;graph.add(u.ends);
                }
            }
            if(count(reach)>=need&&!graph.shortfall(reach^e.ends,need-2)&&(!t||
               !excess(a,b,reach,k,n,t,state,w,c1,c2,e.id))){
                live|=e.ends;
                if(live==any)return false;
            }
        }
        if(insufficient(live)){++blocked;return true;}
        return false;
    }
};
}
