#pragma once
// The dense walk has no sealed column and no preferred star. Only verified
// implications of the equations or of the selected cell pairs are reusable.
// Included after the N-API worker context and callback definitions.
class DenseTraining {
    using U=kap::PairRule::Mask;
    using Rule=kap::PairRule;
    Context& ctx;
    Host& host;
    kap::Nogoods bans;
    kap::Differences pure{false};
    int exported=0,probes=0,cache=0,systems=0,shortHits=0;
    int difference=0,group=0,offered=0,large=0,queued=0,recent=0,blocking=0;
    int allowance;
    const bool linked,backlog,full,indexed;
    int checks74=0,hits74=0,last74=0;
    // Select a small, reproducible subgraph near the new pair. Omitting
    // old edges is allowed ONLY for a hint or an exact subgraph match.
    static int project(const int32_t* E,int d,int32_t* out){
        const auto last=E+4*(d-1);
        U high=0,mid=0,rest=0;
        for(int i=0;i<d;i++){
            int score=0;
            for(int j=0;j<4;j++){
                int k=j&2;
                score+=E[4*i+j]==last[k]||E[4*i+j]==last[k+1];
            }
            (score>=2?high:score?mid:rest)|=U(1)<<i;
        }
        U mask=0;int left=Rule::limit;
        for(U part:{high,mid,rest}){
            while(part&&left){
                U bit=U(1)<<(63-__builtin_clzll(part));
                mask|=bit;part^=bit;--left;
            }
        }
        return copy(E,mask,out);
    }
    static int copy(const int32_t* E,U mask,int32_t* out){
        int n=0;
        for(;mask;mask&=mask-1)std::copy_n(E+4*Rule::low(mask),4,out+4*n++);
        return n;
    }
    // A scratch congruence closure, with all support-specific tests off.
    // Greedy deletion here cannot reject a search node. The retained set
    // must still pass the independent PairRule proof and scope checks.
    int shrink(const int32_t* E,int d,int32_t* out){
        pure.rewind(0);
        if(!pure.check(10,10,10,E,d))return 0;
        int n=d;
        std::copy_n(E,4*d,out);
        for(int i=d-1;i>=0&&n>2;--i){
            pure.rewind(i);
            int32_t old[4];std::copy_n(out+4*i,4,old);
            std::move(out+4*(i+1),out+4*n,out+4*i);
            if(pure.check(10,10,10,out,n-1))--n;
            else{
                std::move_backward(out+4*i,out+4*(n-1),out+4*n);
                std::copy_n(old,4,out+4*i);
            }
        }
        return n;
    }
    void use(int d){
        if(!linked)return;
        int32_t key[73];int n=ctx.bans.winner.pack(key);
        host.call(10,n,100-2*d,key,n);
    }
public:
    const bool enabled;
    DenseTraining(Context& c,Host& h,int flags):
        ctx(c),host(h),allowance(flags&8?12:64),linked(flags&4),backlog(flags&16),full(flags&2048),indexed((flags&4096)&&c.matcher),enabled(flags&2){}
    bool tracks()const{return enabled&&indexed;}
    bool apply(const int32_t* E,int d,bool early=false){
        if(!indexed||d<2)return false;
        if(early){++checks74;++bans.checks;}
        if(!ctx.matcher->check(10,10,E,d,ctx.bans,early))return false;
        ++bans.hits;++hits74;last74+=early;use(d);return true;
    }
    bool banned(const int32_t* E,int d){
        if(d<2)return false;
        if(indexed)return apply(E,d,true);
        const int tick=probes++;
        // Anchoring the last edge of a proved rule to the new pair keeps
        // all 50 host pairs available, even when the 2-core is too large.
        if(ctx.bans.hasLocal()&&!(tick&7)){
            ++bans.checks;
            if(ctx.bans.denseRecent(E,d,10)){
                ++bans.hits;++recent;use(d);return true;
            }
        }
        const bool cold=linked&&!ctx.hints.empty();
        if((!cold&&ctx.bans.empty())||(tick&(d>18?31:3)))return false;
        auto pull=[&](int tag){
            if(!ctx.maybe(tag,true))return false;
            struct Guard{bool& f;~Guard(){f=false;}} guard{ctx.pulling};
            ctx.pulling=true;
            return host.call(9,tag,10)>0;
        };
        int32_t shortE[4*Rule::limit];
        const int depth=d;
        if(d>Rule::limit){d=project(E,d,shortE);E=shortE;}
        if(!bans.check(ctx.bans,10,E,d,!(tick&31),pull,cold))return false;
        // Never jump by an edge ordinal. Two levels choose a shape only.
        use(depth);return true;
    }
    void propose(const int32_t* E,int d,bool fromDiff){
        if(d<2)return;
        const bool async=ctx.deferRules&&linked;
        // The live search processes every conflict. The old sampled
        // mode is retained for reproducing laboratory runs.
        if(!full){
            if(async&&backlog)return;
            int& count=fromDiff?difference:group;
            int step=fromDiff?192:24;
            if((count++%step)||offered>=(async?32:8))return;
        }
        ++offered;
        int32_t buf[200],small[4*Rule::limit];
        int n=0;
        if(fromDiff||d>Rule::limit)n=shrink(E,d,buf);
        if(!n||n>Rule::limit){
            n=d>Rule::limit?project(E,d,buf):copy(E,(U(1)<<d)-1,buf);
        }
        kap::Nogoods::Graph g(buf,n);
        U core=g.core();
        if(Rule::bits(core)<2)return;
        n=copy(buf,core,small);
        if(d>Rule::limit)++large;
        if(async){
            Rule raw;
            if(!raw.select(small,(U(1)<<n)-1)||ctx.bans.match(raw,10))return;
            int32_t key[73];int len=raw.pack(key);
            // Raw candidates carry the ambient row count. The reducer
            // independently proves the rule and determines the final scope.
            key[0]=10;
            if(host.call(14,len,10,key,len))++queued;
            return;
        }
        bans.learn(ctx.bans,10,small,n,[&](const Rule& rule){
            if(!linked)return;
            int32_t key[73];int len=rule.pack(key);
            host.call(8,len,d,key,len);
        },true);
    }
    int prove(kap::Engine& engine,int d){
        const int rank=engine.rank,number=int(engine.R.size());
        const int free=100-2*d;
        if(linked&&ctx.lemmas.check(rank,engine.R.data(),number,{},free)){
            ++shortHits;return 4;
        }
        int32_t key[4096];key[0]=rank;key[1]=number;
        int size=2;
        for(auto w:engine.R){
            if(size+w.size()>=4096)return engine.certificate();
            key[size++]=w.size();
            std::copy(w.begin(),w.end(),key+size);size+=w.size();
        }
        int code=ctx.access(key,size);
        if(code==2||code==4){++cache;return code;}
        auto found=[&](int hit){
            if(hit!=2&&hit!=4)return false;
            ++systems;ctx.access(key,size,hit);return true;
        };
        if(linked&&ctx.maybe(Context::fingerprint(key,size))){
            code=host.call(11,free,d,key,size);
            if(found(code))return code;
        }
        if(linked&&rank<=3&&number>=2&&number<=10&&(full||blocking++<128)){
            code=host.call(7,free,d,key,size);
            if(found(code))return code;
        }
        code=engine.certificate();
        if(code==2||code==4){
            ctx.access(key,size,code);
            if(linked&&(full||(exported<allowance&&size<=1024))){
                host.call(6,code,d,key,size);++exported;
            }
        }
        return code;
    }
    void append74(std::vector<int32_t>& out)const{
        out.insert(out.end(),{checks74,hits74,last74});
    }
    void finish(std::vector<int32_t>& out){
        if(enabled&&linked)ctx.lemmas.flush([&](int32_t* buf,int size){
            host.call(13,size,0,buf,size);
        });
        out.insert(out.end(),{bans.checks,bans.hits,bans.learned,bans.removed,bans.proofs,
            bans.portable,bans.archived,recent,offered,large,queued,cache,systems,shortHits,exported});
    }
};
