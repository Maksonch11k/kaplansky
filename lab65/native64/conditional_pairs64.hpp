#pragma once
// The parent has two generators, no relators and at most one future
// column. Fix a candidate equation u. Every other vacant product must
// have an internal partner compatible with u or use the future column.
// Only the geometric and algebraic inputs independent of u are cached.
struct ConditionalPairs {
    using U=uint64_t;
    static constexpr int limit=48;
    struct Link {kap::Charts::Label label; U code;};
    struct Cell {int end;U done;Link links[limit];};
    struct Future {int i,j,count;Link links[49];};
    kap::Charts::Product products[limit];
    Cell row[limit];
    int size,remaining;
    std::unique_ptr<Future[]> next;
    kap::LocalDistinct64 support;
    void init(int n,int k,int first,int pivot,const kap::Engine::Basis &base,kap::MapState& state){
        size=remaining=0;
        if(base.n!=n||base.k!=k||base.r!=2||base.words.size()!=size_t(n+k))return;
        for(int i=0;i<n+k;++i)if(base.words[i].n>32)return;
        support.init(base);
        for(int i=first;i<n*k;++i)if(i!=pivot&&state.target[i]<0){
            if(size==limit){size=0;return;}
            auto &x=products[size];
            x.len=0;x.col=i/n;x.row=i%n;
            for(int t:base.words[x.row])x.push(t);
            for(int t:base.words[n+x.col])x.push(t);
            row[size].end=0;
            row[size].done=0;
            ++size;
        }
    }
    bool prepare(Link &slot,kap::Word h,kap::Charts& charts){
        if(h.n&&h.n<=4)return false;
        auto l=charts.lookup(h);
        for(auto id:l.id)if(!id)return false;
        slot={l,kap::EquationCache::normal(h)};return !support.conflict(slot.code);
    }
    template<class Prove>
    bool reject(kap::Word u,int skip,int n,kap::Charts& charts,kap::EquationCache& cache,kap::MapState& state,const kap::Engine::Basis &base,int missing,Prove prove){
        if(!size||u.n>31||!u.n||missing<0||missing>1||n>7)return false;
        int skipIndex=0;
        while(skipIndex<size&&products[skipIndex].col*n+products[skipIndex].row!=skip)++skipIndex;
        if(skipIndex==size)return false;
        auto known=charts.lookup(u);
        auto key=kap::EquationCache::normal(u);
        if(support.conflict(key))return true;
        int allowance=64;
        auto viable=[&](const Link& slot){
            if(!kap::Charts::possible(known,slot.label))return false;
            if(!slot.code)return true;
            kap::EquationCache::Key k{std::max(key,slot.code),std::min(key,slot.code)};
            int hit=cache.lookup(k);
            if(hit>=0)return hit==0;
            if(allowance<=0)return true;
            --allowance;return !prove(slot.code,k);
        };
        // X=A_a C and Y=A_b C imply X Y^-1 A_b A_a^-1=1.
        // Overestimate the choices of a,b independently. At most 7*7
        // row pairs and 64+64+32+32 letters in Charts::Pair.
        auto share=[&](int i,int j){
            for(int t=0;t<remaining;++t)if(next[t].i==i&&next[t].j==j){
                for(int l=0;l<next[t].count;++l)if(viable(next[t].links[l]))return true;
                return false;
            }
            if(remaining==16)return true;
            if(!next)next.reset(new Future[16]);
            auto& out=next[remaining++];out.i=i;out.j=j;out.count=0;
            const auto &x=products[i],&y=products[j];
            for(int a=0;a<n;++a)if(a!=x.row&&state.fits(x.col,base.k,x.row,a))
                for(int b=0;b<n;++b)if(b!=a&&b!=y.row&&state.fits(y.col,base.k,y.row,b)){
                    kap::Charts::Pair pair;pair.set(x,y);
                    for(int t:base.words[b])pair.push(t);
                    auto v=base.words[a];for(int t=v.n;t;)pair.push(-v[--t]);
                    if(prepare(out.links[out.count],pair.value(),charts))++out.count;
                }
            for(int l=0;l<out.count;++l)if(viable(out.links[l]))return true;
            return false;
        };
        int forced=-1;
        U used=U(1)<<skipIndex,linked=0;
        for(int i=0;i<size;++i){
            if((used|linked)>>i&1)continue;
            const auto &x=products[i];auto& r=row[i];
            int mate=-1;
            for(U choices=r.done&~used;choices;choices&=choices-1){
                int j=__builtin_ctzll(choices);
                if(viable(r.links[j])){mate=j;break;}
            }
            // Build each row lazily, including the cell omitted by this
            // particular sibling. Later siblings can need that cell.
            while(mate<0&&r.end<size){
                int j=r.end++;const auto& y=products[j];
                if(x.row==y.row||x.col==y.col||!state.fits(x.col,y.col,x.row,y.row))continue;
                kap::Charts::Pair pair;
                if(!prepare(r.links[j],kap::Engine::root(pair.direct(x,y)),charts))continue;
                r.done|=U(1)<<j;
                if(!(used>>j&1)&&viable(r.links[j]))mate=j;
            }
            if(mate>=0){linked|=U(1)<<mate;continue;}
            if(!missing)return true;
            if(forced<0)forced=i;
            else if(!share(i,forced))return true;
        }
        return false;
    }
};
