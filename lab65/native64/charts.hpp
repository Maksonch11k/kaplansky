#pragma once
#include "coverage.hpp"
#include <memory>

namespace kap {
// At a connected parent of rank two the row subgroup cannot be cyclic.
// In any free basis its two generators are therefore distinct and nontrivial.
// A substitution must be applied to both equations at once.
struct Charts {
    struct Label {uint16_t id[6];};
    struct Entry {uint64_t code; Label label;};
    std::unique_ptr<Entry[]> memo;
    static constexpr int bits=15;
    int hits=0,blocked=0;
    static int transformed(Word w,int a,int b){
        int32_t buf[64];int len=0;
        auto put=[&](int x){
            if(len&&buf[len-1]==-x)--len;
            else buf[len++]=x;
        };
        for(int x:w){
            if(x==-a)put(-b);
            put(x);
            if(x==a)put(b);
        }
        return Coverage::label(Engine::root({buf,len}));
    }
    static Label compute(Word w){
        Label l{};
        l.id[0]=Coverage::label(w);
        int32_t buf[32];
        for(int i=0;i<w.n;i++)buf[i]=std::abs(w[i])==1?-w[i]:w[i];
        l.id[1]=Coverage::label({buf,w.n});
        l.id[2]=transformed(w,1,2);
        l.id[3]=transformed(w,1,-2);
        l.id[4]=transformed(w,2,1);
        l.id[5]=transformed(w,2,-1);
        return l;
    }
    // A non-sentinel relation id identifies precisely one cyclic class
    // including its inverse. Each of the six substitutions respects both.
    std::unique_ptr<Label[]> classes;
    Label lookup(Word w,int d=-1){
        if(d<0)d=Coverage::label(w);
        if(d>1){
            if(!classes)classes.reset(new Label[relation_data::count]());
            auto& e=classes[d];
            if(e.id[0]){++hits;return e;}
            return e=compute(w);
        }
        if(!w.n||w.n>31)return {{1,1,1,1,1,1}};
        uint64_t k=1;
        for(int x:w) k=(k<<2)|(x<0)|(std::abs(x)==2?2:0);
        if(!memo)memo.reset(new Entry[1<<bits]());
        auto &e=memo[(k*0x9e3779b97f4a7c15ull)>>(64-bits)];
        if(e.code==k){++hits;return e.label;}
        e.label=compute(w);
        e.code=k;return e.label;
    }
    static bool possible(const Label& a,const Label& b){
        for(int i=0;i<6;i++)if(!Coverage::possible(a.id[i],b.id[i]))return false;
        return true;
    }
    // Per matching prefix only. Entries store labels by value, so a
    // subsequent eviction in lookup() cannot change a prior equation.
    struct Prefix {
        static constexpr int limit=10;
        Label known[limit];
        int ready=0;
        void rewind(int size){ready=std::min(size,ready);}
    };
    bool reject(const Engine::Basis &base,Word w,Prefix* prefix=nullptr){
        if(base.r!=2||w.n>31||!w.n)return false;
        if(w.n<=4)return true;
        int d=Coverage::label(w);
        if(!d)return true;
        int first=base.n+base.k,count=int(base.words.size())-first;
        if(prefix&&count<=Prefix::limit){
            while(prefix->ready<count){
                int i=prefix->ready++;
                prefix->known[i]=lookup(base.words[first+i]);
            }
        }else prefix=nullptr;
        if(d>1)for(int j=0;j<count;++j){
            int q=prefix?prefix->known[j].id[0]:Coverage::label(base.words[first+j]);
            if(!Coverage::possible(d,q))return true;
        }
        Label l=lookup(w,d);
        for(int id:l.id)if(!id)return true;
        for(int j=0;j<count;++j)
            if(!possible(l,prefix?prefix->known[j]:lookup(base.words[first+j])))return true;
        return false;
    }
    // Build an overestimate of the remaining internal matching. Find
    // isolated products, then prove they cannot share a future column.
    struct Product {
        int32_t buf[64];
        int len=0,col,row;
        void push(int t){
            if(len&&buf[len-1]==-t)--len;
            else buf[len++]=t;
        }
    };
    struct Pair {
        int32_t buf[192];
        int len=0;
        void push(int t){
            if(len&&buf[len-1]==-t)--len;
            else buf[len++]=t;
        }
        void set(const Product& a,const Product& b){
            for(int i=0;i<a.len;i++)push(a.buf[i]);
            for(int i=b.len;i;)push(-b.buf[--i]);
        }
        Word value()const{return Engine::root({buf,len});}
        Word direct(const Product& a,const Product& b){
            int i=a.len,j=b.len,k=0;
            while(i&&j&&a.buf[i-1]==b.buf[j-1]){--i;--j;}
            while(k<i&&k<j&&a.buf[k]==b.buf[k])++k;
            if(i==k||j==k)return Engine::root({(i==k?b.buf:a.buf)+k,i+j-2*k});
            for(int t=k;t<i;t++)buf[len++]=a.buf[t];
            for(int t=j;t>k;)buf[len++]=-b.buf[--t];
            return {buf,len};
        }
    };
    bool exclude(const Engine::Basis &base,int n,int m,int depth,int first,
                 MapState& state){
        int k=base.k,t=m-k,b=n*k-2*depth;
        if(base.n!=n||base.r!=2||b<2||b>48||t>5||b<=t||base.words.size()<size_t(n+k))return false;
        auto w=base.words.data();
        for(int i=0;i<n+k;++i)if(w[i].n>32)return false;
        Label known[4];int count=0;
        for(size_t j=n+k;j<base.words.size()&&count<4;++j){
            Label a=lookup(w[j]);
            for(int d:a.id)if(!d)return true;
            for(int r=0;r<count;r++)if(!possible(a,known[r]))return true;
            known[count++]=a;
        }
        auto valid=[&](Word h){
            if(!h.n||h.n>31)return true;
            if(h.n<=4)return false;
            int d=Coverage::label(h);
            if(!d)return false;
            if(d>1)for(int i=0;i<count;i++)if(!Coverage::possible(d,known[i].id[0]))return false;
            auto l=lookup(h);
            for(int c:l.id)if(!c)return false;
            for(int i=0;i<count;i++)if(!possible(l,known[i]))return false;
            return true;
        };
        Product a[48];int size=0;
        for(int v=first;v<n*k;v++)if(state.target[v]<0){
            if(size>=b)return false;
            Product& p=a[size++];
            p.col=v/n;p.row=v%n;
            for(auto x:w[p.row])p.push(x);
            for(auto x:w[n+p.col])p.push(x);
        }
        if(size!=b)return false;
        int keep[6],used=0;
        uint64_t no[48]={};
        uint64_t linked=0;
        for(int i=0;i<b&&b-i+used>t;i++){
            if((linked>>i)&1)continue;
            const auto &x=a[i];
            bool match=false;
            for(int j=0;j<b;j++){
                const auto &y=a[j];
                if(y.col==x.col||y.row==x.row)continue;
                if((no[i]>>j)&1)continue;
                Pair pair;
                if(!valid(pair.direct(x,y))||!state.fits(x.col,y.col,x.row,y.row)){
                    no[j]|=uint64_t(1)<<i;continue;
                }
                match=true;linked|=uint64_t(1)<<j;break;
            }
            if(match)continue;
            if(!t)return true;
            for(int z=0;z<used&&!match;z++){
                const auto &y=a[keep[z]];
                for(int s=0;s<n&&!match;s++)if(s!=x.row&&state.fits(x.col,k,x.row,s)){
                    for(int r=0;r<n;r++)if(r!=s&&r!=y.row&&state.fits(y.col,k,y.row,r)){
                        Pair p;p.set(x,y);
                        for(int v:w[r])p.push(v);
                        for(int h=w[s].n;h;)p.push(-w[s][--h]);
                        if(valid(p.value())){match=true;break;}
                    }
                }
            }
            if(!match){
                keep[used++]=i;
                if(used>t)return true;
            }
        }
        return false;
    }
};
}
