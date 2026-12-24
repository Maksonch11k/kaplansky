#pragma once
// Called by the addon after validation. The stack records ordinal choices,
// not rounded fractions. The reference JS engine uses the identical DFS.
#include "conditional_pairs64.hpp"
class Walk {
    kap::Families65 families;
    struct Frame {
        int u,p,at,active,first,next=0,end=0;
        std::vector<uint16_t> choices,known;
        std::vector<uint16_t> orbit66;
        bool detached66=false;
        kap::Engine::Basis basis;
        std::unique_ptr<ConditionalPairs> conditional;
        bool connected,rescue=false;
        int started=0,phase=0;
        kap::Siblings::Mask free=0;
    };
    Context &ctx;
    kap::Engine &engine;
    const int n,m,budget,flags,cap;
    Host& host;
    kap::MapState state;
    kap::ForcedColumns residual;
    kap::Coverage coverage{true};
    kap::Tail tail;
    kap::Packing packing;
    kap::Nogoods bans;
    int early=0,fromEquation=0;
    // The overlap is a consequence of a and b alone. Even if the
    // caller passed eight equations, this ban has only two premises.
    bool conflict(kap::Word a,kap::Word b,const uint8_t* x,int len){
        if(len<1||len>16)return false;
        bool impossible=len<=4;
        if(!impossible){
            int32_t buf[16];
            for(int i=0;i<len;++i)buf[i]=(x[i]&1?-1:1)*(1+x[i]/2);
            kap::Word w{buf,len};
            int id=kap::Coverage::label(w);
            impossible=!id||(id>1&&(!kap::Coverage::possible(id,kap::Coverage::label(a))||
                                   !kap::Coverage::possible(id,kap::Coverage::label(b))));
        }
        if(!impossible)return false;
        ++early;
        kap::EquationCache::Key key;
        if(ctx.equations.extend(key,a)&&ctx.equations.extend(key,b))ctx.equations.save(key,1);
        return true;
    }
    bool learning()const{return flags<0;}
    bool banned(){
        if(!learning()||depth<=n||active>stack[depth-n-1].active)return false;
        const bool linked=(flags&1)&&!ctx.hints.empty();
        auto pull=[&](int tag){
            if(!ctx.maybe(tag,true))return false;
            struct Guard{bool& f;~Guard(){f=false;}} guard{ctx.pulling};
            ctx.pulling=true;
            return host.call(9,tag,n)>0;
        };
        int d=bans.check(ctx.bans,n,edges.data(),depth,(tested&3)==0,pull,linked);
        if(!d)return false;
        if(linked){
            int32_t buf[73];int size=ctx.bans.winner.pack(buf);
            host.call(10,size,n*m-2*d,buf,size);
        }
        while(depth>std::max(n,d))leave();
        fullWidth=m;wide=0;
        return true;
    }
    void learnConflict(){
        if(!learning()||depth<=n||active>stack[depth-n-1].active)return;
        if(ctx.deferRules&&(flags&1)){
            // Every eligible conflict contributes a candidate. It is not
            // an implication until independently proved by a reducer.
            const int off=std::max(0,depth-64);
            kap::Nogoods::Graph g(edges.data()+4*off,depth-off);
            kap::PairRule p;
            if(p.select(g.E,g.core())&&p.count>=2){
                int32_t buf[73];int size=p.pack(buf);
                buf[0]=n;
                host.call(14,size,n,buf,size);
            }
            return;
        }
        int d=bans.learn(ctx.bans,n,edges.data(),depth,[&](const kap::PairRule& p){
            if(flags&1){
                int32_t buf[1+4*kap::PairRule::limit];
                int len=p.pack(buf);
                host.call(8,len,depth,buf,len);
            }
        });
        if(d>0&&d<depth){
            while(depth>std::max(d,n))leave();
            fullWidth=m;wide=0;
        }
    }
    int packingCut=0;
    int expensive=0;
    bool learned(kap::Engine::Basis const& b,kap::Word w,const kap::EquationCache::Key* cached=nullptr){
        if(!learning()||!(flags&1)||ctx.lemmas.entries.empty())return false;
        if(cached)return ctx.lemmas.ready(b.r,*cached,n*m-2*depth);
        int first=b.n+b.k;
        if(first>=int(b.words.size()))return false;
        return ctx.lemmas.check(b.r,b.words.data()+first,int(b.words.size())-first,w,n*m-2*depth);
    }
    // Exact replay only for the two private rank-three Nielsen probes.
    // Pack signed letters ±1..±3 in [1,7], with 8 ending each relator.
    // Trailing zero nibbles cannot be mistaken for part of a word.
    struct TripleMemo {
        uint64_t key[6];
        int rows;
        bool answer;
    };
    std::unique_ptr<TripleMemo[]> tripleMemo;
    int tripleWarm=0;
    bool tripleProbe(const kap::Word* words,int count,int rows){
        auto run=[&]{return ctx.tripleTrial->solve<true,true,true>(words,count,rows,true);};
        if(!tripleMemo&&++tripleWarm<32)return run();
        TripleMemo q{};
        int nibbles=0;
        for(int i=0;i<count;++i){
            auto w=words[i];
            if(w.n<2||w.n>64||nibbles+w.n+1>96)return run();
            for(int x:w){
                if(!x||x< -3||x>3)return run();
                q.key[nibbles>>4]|=uint64_t(x+4)<<((nibbles&15)*4);
                ++nibbles;
            }
            q.key[nibbles>>4]|=uint64_t(8)<<((nibbles&15)*4);
            ++nibbles;
        }
        uint64_t h=rows;
        for(auto v:q.key)h=(h^v)*0x9e3779b97f4a7c15ull;
        if(!tripleMemo)tripleMemo.reset(new TripleMemo[8192]());
        auto &slot=tripleMemo[h>>51];
        if(slot.rows==rows&&!std::memcmp(slot.key,q.key,sizeof(q.key)))return slot.answer;
        q.rows=rows;q.answer=run();
        slot=q;return q.answer;
    }
    int directTrials=0,directProofs=0,overlapRules=0;
    // The full set of equations stays in the dense parent alphabet.
    // These private trials use no original-coordinate assumptions.
    bool trial(const kap::Engine::Basis &basis,kap::Word w,const kap::EquationCache::Key* cached){
        const int from=basis.n+basis.k;
        const int count=int(basis.words.size())-from;
        if(families.budget&&basis.r==3&&learning()&&families.reject(basis,w,cached,ctx.charts)){
            // Count only trials the existing lemma gate would have run.
            if(enhanced()&&n*m-2*depth>=16&&count>=3&&!learned(basis,w,cached))++families.directSaved;
            return true;
        }
        if(!enhanced()||n*m-2*depth<16||count<basis.r||count>7||
           (basis.r!=2&&basis.r!=3)||w.n<2||w.n>64)return probe(basis,w,cached);
        auto rel=basis.words.data()+from;
        for(int j=0;j<count;++j)if(rel[j].n<2||rel[j].n>64)return probe(basis,w,cached);
        if(learned(basis,w,cached))return true;
        ++directTrials;
        // Only sample costly successes. The coordinator must verify every
        // proposal independently before admitting it to durable storage.
        using Timer=std::chrono::steady_clock;
        const bool timeTrial=learning()&&(flags&1)&&!ctx.hints.empty()&&expensive<12&&
            count<=2&&w.n<=31&&!(directTrials&7);
        Timer::time_point begin;
        if(timeTrial)begin=Timer::now();
        bool bad;
        if(basis.r==2){
            if(!ctx.pairTrial)ctx.pairTrial.reset(new kap::TrialTable<2,7680>);
            ctx.pairTrial->added=0;
            if(learning()){
                kap::Word words[8];std::copy_n(rel,count,words);words[count]=w;
                bad=ctx.pairTrial->solve<true,true>(words,count+1,7680,true,
                    [&](kap::Word a,kap::Word b,const uint8_t* x,int len){return conflict(a,b,x,len);});
            }else bad=ctx.pairTrial->trial(rel,count,w,true);
            overlapRules+=ctx.pairTrial->added;
        }else{
            if(!ctx.tripleTrial)ctx.tripleTrial.reset(new kap::TrialTable<3,3072>);
            kap::Word words[8];std::copy_n(rel,count,words);words[count]=w;
            bad=tripleProbe(words,count+1,3072);
        }
        if(bad&&timeTrial){
            auto us=std::chrono::duration_cast<std::chrono::microseconds>(Timer::now()-begin).count();
            if(us>=32){
                int32_t buf[210];int pos=2;buf[0]=basis.r;buf[1]=count+1;
                for(int j=0;j<=count;j++){
                    auto x=j==count?w:rel[j];buf[pos++]=x.n;
                    std::copy(x.begin(),x.end(),buf+pos);pos+=x.n;
                }
                host.call(12,int(std::min<int64_t>(5000,us)),depth,buf,pos);
                ++expensive;
            }
        }
        if(bad)++directProofs;
        return bad;
    }
    bool enhanced()const{return accelerated()&&(flags&131072);}
    bool accelerated()const{return (flags&16)&&(flags&16384);}
    kap::BasisMoves moves;
    kap::Siblings siblings;
    kap::Star star;
    kap::Polynomial polynomial;
    kap::Collect collect;
    kap::Layers layers;
    kap::Differences differences{true};
    // cut is nonzero only while restoring a cursor below an impossible
    // prefix. Replay still validates every ordinal in the supplied path.
    int byDifference=0,byJump=0,cut=0,byInherited=0,byOverlay=0;
    int contradiction(){
        if(!(flags&33554432)||depth==n)return 0;
        const Frame& parent=stack[depth-n-1];
        // A full pass on every small prefix pays mainly where the
        // two-chain test is strong. Else retain the long-word fallback.
        const bool eager=m<=18&&n>=4&&(n>5||kap::Chains63::twoPaths(n,m));
        if(!eager&&!parent.rescue&&(!parent.basis.r||parent.basis.letters.size()<192))return 0;
        return differences.check(n,m,active,edges.data(),depth);
    }
    bool earlyConflict(){
        if(!(flags&33554432)||depth==n)return false;
        const auto& parent=stack[depth-n-1];
        // Offer the cheap raw proof before an expensive substitution.
        // On survivors, refine() reuses all unions made here.
        return (parent.rescue||(parent.basis.r&&parent.basis.letters.size()>=1024))&&pruneDiff();
    }
    bool pruneDiff(){
        int d=cut?cut:contradiction();
        if(!d)return false;
        cut=0;
        if(differences.bySize()){fullWidth=m;wide=0;++byShift;}
        ++byDifference;
        d=std::max(n,d);
        if(depth>d)++byJump;
        while(depth>d)leave();
        return true;
    }
    bool layered(bool valid,bool &saved){
        if(!(flags&16777216)||!valid||engine.rank<2||engine.rank>=n||engine.R.empty()||
           (depth>n&&!stack[depth-n-1].connected))return false;
        if(engine.rank==2){
#ifdef KAP_DERIVED_BOUNDS64
            if(n==6&&m==12){
                for(auto w:engine.R)if(w.n==14){
                    auto& b=stack[depth-n].basis;
                    engine.saveBasis(b,flags&8388608);saved=true;
                    if(kap::S4Gap64::reject(b,n,m)){
                        fullWidth=m;wide=0;return true;
                    }
                    break;
                }
            }
#endif
            return false;
        }
#ifdef KAP_DERIVED_BOUNDS64
        if(m<=12||(active+1>=m&&n<=12)){
            kap::Subgroup64::Rule h;
            for(auto w:engine.R)if(h.parse(w)){
                auto& b=stack[depth-n].basis;
                engine.saveBasis(b,flags&8388608);saved=true;
                if(kap::Subgroup64::reject(b,n,m)){
                    fullWidth=m;wide=0;return true;
                }
                break;
            }
        }
#endif
        kap::Layers::Chart rule;
        for(auto w:engine.R)if(rule.parse(w)){
            auto& base=stack[depth-n].basis;
            if(!saved){engine.saveBasis(base,flags&8388608);saved=true;}
            if(!layers.reject(base,n,m))return false;
            fullWidth=m;wide=0;
            return true;
        }
        return false;
    }
    bool limited()const{
        return (flags&8388608)&&2*depth<n*m;
    }
    bool inherited(){
        if(depth<=n)return false;
        auto& a=stack[depth-1-n];
        if(a.known.empty()||active>a.active)return false;
        return ctx.aliases->inherited(n,m,active,a.u*n+a.p,a.choices[a.at],a.known.data(),state.rank);
    }
    int byChart=0,byAtlas=0,byNormal=0,polynomialCut=0;
    bool conditionalReject(ConditionalPairs &pairs,const kap::Engine::Basis &base,
                           kap::Word u,int skip){
        kap::Engine::Basis mini;
        mini.r=2;
        return pairs.reject(u,skip,n,ctx.charts,ctx.equations,state,base,m-active,
            [&](uint64_t code,kap::EquationCache::Key key){
                // EquationCache::normal stores an exact cyclic representative
                // with a sentinel above two bits per letter. Only nonzero
                // encodings reach this callback. The equation may be inverted.
                int len=(63-__builtin_clzll(code))/2;
                int32_t word[31];
                for(int i=len;i;--i){
                    word[i-1]=(1+int((code>>1)&1))*(code&1?-1:1);
                    code>>=2;
                }
                if(mini.words.empty())mini.words.push_back(u);
                bool bad=probe(mini,{word,len},&key);
                // A miss can only skip a future optional probe. Structural
                // exclusions from this parent never enter EquationCache.
                if(bad||n==7)ctx.equations.save(key,bad);
                return bad;
            });
    }
    std::unique_ptr<ConditionalPairs> sweepScratch;
    // At full width a single free product must have a direct mate.
    // Probe its alternative equations against all other free cells.
    // Exhausting the alternatives is a support-specific proof only.
    bool sweepPairs(const kap::Engine::Basis &base){
        if(active!=m||!enhanced()||!limited()||!(flags&67108864)||
           n<6||n>7||base.n!=n||base.k!=active||base.r!=2||
           base.words.size()!=size_t(n+active)||n*active-2*depth>49)return false;
        int pivot=-1,score=0;
        for(int i=0;i<n+active;++i)if(base.words[i].n>32)return false;
        for(int v=first;v<n*active;++v)if(state.target[v]<0){
            int d=base.words[v%n].n+base.words[n+v/n].n;
            if(n==7)d=-d-12*state.degree[v/n];
            if(pivot<0||d<score){score=d;pivot=v;}
        }
        if(pivot<0)return false;
        if(!sweepScratch)sweepScratch.reset(new ConditionalPairs);
        auto &pairs=*sweepScratch;
        pairs.init(n,active,first,pivot,base,state);
        if(!pairs.size)return false;
        kap::Charts::Product x;
        x.col=pivot/n;x.row=pivot%n;
        for(int z:base.words[x.row])x.push(z);
        for(int z:base.words[n+x.col])x.push(z);
        for(int j=0;j<pairs.size;++j){
            auto& y=pairs.products[j];
            if(x.row==y.row||x.col==y.col||!state.fits(x.col,y.col,x.row,y.row))continue;
            kap::Charts::Pair pair;
            auto u=kap::Engine::root(pair.direct(x,y));
            if(ctx.charts.reject(base,u))continue;
            if(!conditionalReject(pairs,base,u,y.col*n+y.row))return false;
        }
        return true;
    }
    bool equation(){
        if(!(flags&67108864)||depth<=n)return false;
        auto& a=stack[depth-1-n];
        const auto& b=a.basis;
        if(!a.connected||b.r!=2||active!=b.k)return false;
        const int c=a.choices[a.at];
        int32_t buf[128];int len=0;
        auto append=[&](kap::Word w,bool inv){
            for(int i=0;i<w.n;i++){
                int x=inv?-w[w.n-1-i]:w[i];
                if(len&&buf[len-1]==-x)--len;
                else buf[len++]=x;
            }
        };
        auto w=b.words.data();auto A=w[a.p],B=w[n+a.u],C=w[c%n],D=w[n+c/n];
        if(A.n+B.n+C.n+D.n>128)return false;
        append(C,true);append(A,false);append(B,false);append(D,true);
        if(!len)return false;
        auto u=kap::Engine::root({buf,len});
        if(ctx.charts.reject(b,u))return true;
        // The pending choice has not yet changed state. Siblings therefore
        // share the free products, the geometric tests and the rank-two basis.
        if(pending&&enhanced()&&(n==6||n==7)&&m-active<=1&&limited()&&
           (!cap||depth<cap)&&b.words.size()==size_t(n+active)&&u.n&&u.n<=31){
            if(!a.conditional){
                a.conditional.reset(new ConditionalPairs);
                a.conditional->init(n,active,a.first,a.u*n+a.p,b,state);
            }
            if(conditionalReject(*a.conditional,b,u,c)){
                fullWidth=m;wide=0;return true;
            }
        }
        if(!learning()||!u.n)return false;
        kap::EquationCache::Key k;
        if(!ctx.equations.extend(k,u))return false;
        for(auto j=w+n+active;j<w+b.words.size();++j)
            if(!ctx.equations.extend(k,*j))return false;
        if(ctx.equations.lookup(k)!=1&&!ctx.equations.subset(k))return false;
        ++fromEquation;
        return true;
    }
    bool twin(){
        if(inner||!siblings.movable||depth<=n)return false;
        const auto e=edges.data()+4*(depth-1);
        return siblings.earlier(stack[depth-n-1].free,e[1],e[3]);
    }
    const bool iso66;
    int isoChecks=0,byIso=0,rootWidth=1;
    int rigid66=-1;
    // The full first column determines its entire initial star. In a
    // connected extension of a rigid star all rows are fixed. From a
    // fixed column every occupied cell forces its mate's column too.
    // Once a component starts on two unused columns we use the full test.
    // A block of free private leaves is intrinsic to the pivoted
    // diagram: no incoming star arrow, no other use of its row or
    // column, and one common target. If its size >= 2 is unique, the
    // block is fixed setwise. Its symmetric group is generated by
    // transpositions about one leaf. Add these, then label the pointwise
    // stabiliser, avoiding factorial symmetries in large fans.
    void freeBlocks66(const Frame& a,kap::iso66::Graph& graph,kap::iso66::Cells& cells){
        if(!a.free)return;
        int sizes[128]{},counts[129]{},base[128]{};
        bool fixed[128]{},any=false;
        for(int p=0;p<n;p++)if(a.free&kap::Siblings::bit(p))++sizes[edges[4*p+3]];
        for(int p=0;p<n;p++)++counts[sizes[p]];
        for(int p=0;p<n;p++)if(a.free&kap::Siblings::bit(p)){
            int q=edges[4*p+3];
            if(sizes[q]<2||counts[sizes[q]]!=1)continue;
            any=fixed[p]=true;
            if(!base[q]){base[q]=p+1;continue;}
            int r=base[q]-1,i=edges[4*p+1],j=edges[4*r+1];
            // Swap (p,r) and (i,j) simultaneously, including the
            // two distinct orbits on their 2 x 2 intersection.
            for(int v=0;v<cells.m;v++)if(v!=i&&v!=j)cells.join(v*n+p,v*n+r);
            for(int s=0;s<n;s++)cells.join(i*n+s,j*n+(s==p?r:s==r?p:s));
        }
        if(any)graph.fixRows(n,fixed);
    }
    bool equivalent66(int parentDepth){
        auto& a=stack[parentDepth-n];
        if(!a.at)return false;
        if(!a.detached66){
            if(siblings.movable)rigid66=0;
            if(rigid66<0){
                kap::iso66::Graph root(n,rootWidth,edges.data(),n,true,-1);
                root.run(false);
                rigid66=1;
                for(int i=0;i<n;++i)if(root.orbit[i]!=i){rigid66=0;break;}
            }
            if(rigid66)return false;
        }
        // Exactly the columns materialised by more(), including at most
        // one fresh partner. Permutations of further empty columns are
        // already represented by that one choice.
        if(a.orbit66.empty()){
            int width=a.end/n;
            kap::iso66::Graph graph(n,width,edges.data(),parentDepth,true,n*a.u+a.p);
            kap::iso66::Cells cells(n,width);
            freeBlocks66(a,graph,cells);
            graph.run(false,&cells);
            ++isoChecks;
            a.orbit66.resize(n*width);
            for(int i=0;i<n*width;++i)a.orbit66[i]=uint16_t(cells.find(i));
        }
        int cell=a.choices[a.at],rep=a.orbit66[cell];
        if(rep==cell)return false;
        // Never discard the first *eligible* choice. In particular
        // streaming a later batch must not change earlier ordinals.
        for(int i=0;i<a.at;++i)if(a.orbit66[a.choices[i]]==rep)return true;
        return false;
    }
    kap::Filters filters;
    std::vector<int32_t> edges;
    std::vector<Frame> stack;
    std::vector<int> stop;
    int depth=0,active=1,first=0;
    int tested=0,failed=0,solvable=0,collision=0,byMap=0,byPair=0,dead=0,open=0;
    int retry=0,hits=0,maxDepth=0,fullWidth=0,wide=1,byAlias=0,frontier=0;
    int32_t key[4096];
    int exported=0,byExtra=0,shortcut=0,byShift=0,byModulo=0,byOriginal=0,cubicNodes=0,byCubic=0;
    std::vector<int32_t> alternate;
    kap::Recheck checker;
    int lift=0,checked=0;
    bool recheck(int d,int k,int trial){
        if(!ctx.alternate)ctx.alternate.reset(new kap::Engine);
        auto &next=*ctx.alternate;
        auto transformed=checker.prepare(edges.data(),d,n,k,trial);
        int r=next.classify(n,k,transformed,d);
        if(r<0)return false;
        if(r==3){
            if(modular(next))return true;
            r=prove(next,false);
        }
        if(r>0)return true;
        if(shift(next,k))return true;
        auto w=checker.restore(next);
        return ctx.aliases->prune(n,m,k,w,w+n,edges.data(),d,state.rank);
    }
    // A long-running subtree can justify several independent, more
    // expensive proofs about its prefix. Never change child numbering.
    bool revisit(){
        int cost=0;
        for(int d=depth-1;d>=n;--d){
            Frame &a=stack[d-n];
            if(a.phase>=4||!a.basis.r||a.basis.r>4||
               tested-a.started<(48<<(2*a.phase)))continue;
            if(d>n&&a.active>stack[d-n-1].active){a.phase=4;continue;}
            if((a.basis.words.size()==size_t(n+a.active))&&a.basis.r+1==n){a.phase=4;continue;}
            int trial=a.phase++;
            ++checked;
            if(recheck(d,a.active,trial)){
                ++lift;++byMap;
                while(depth>d)leave();
                return true;
            }
            if(++cost>=2)break;
        }
        return false;
    }
    bool polynomialReject(const kap::Engine& test,int k){
        return (flags&536870912)&&test.rank==2&&
           (polynomial.check(test.rows(),n,m)||(k==m&&polynomial.check(test.columns(),m,n,true)));
    }
    bool shift(const kap::Engine& test,int k){
        if(polynomialReject(test,k)){
            fullWidth=m;wide=0;
            return true;
        }
        if(!(flags&256))return false;
        if((n==6&&m==12&&(kap::S4All64::hit(test.rows(),n,m)||kap::P12564::hit(test.rows(),n,m)))||
           (n==7&&m==10&&(kap::P43764::hit(test.rows(),n,m)||kap::P51164::hit(test.rows(),n,m)))){
            fullWidth=m;wide=0;return true;
        }
        if(kap::ShiftTest::reject(n,m,k,test)){fullWidth=m;wide=0;return true;}
        if(!kap::ShiftTest::left(n,m,k,test))return false;
        // For the left-hand criterion, parity can depend on width.
        fullWidth=m;wide=0;
        return true;
    }
    // With all n-1 free row labels and untouched tree words, a further
    // literal equality would be a reduced closed path in the free tree.
    // Residual relators are never used by the alias detector.
    bool partitionReady=false;
    bool aliases(bool valid=true,const int* diff=nullptr){
        if(!diff&&(!valid||(engine.rank==n-1&&!engine.reduced&&!layers.extra)))return false;
        auto known=(flags&33554432)?&stack[depth-n].known:nullptr;
        // The addon forbids a nested walk. Between the ordinary alias
        // pass and refine() no other prefix can use this partition.
        if(diff&&partitionReady)return ctx.aliases->append(active,diff,known,differences.sparse());
        partitionReady=true;
        return ctx.aliases->prune(n,m,active,valid?engine.rows():nullptr,valid?engine.columns():nullptr,
                                  edges.data(),depth,state.rank,layers.overlay(),diff,
                                  known,diff?differences.sparse():nullptr);
    }
    bool refine(bool valid){
        if(!(flags&33554432))return false;
        if(pruneDiff())return true;
        const int* diff=differences.overlay(active,depth);
        if(!diff||!aliases(valid,diff))return false;
        ++byOverlay;++byAlias;
        return true;
    }
    bool modular(const kap::Engine& test){
        if(!(flags&512)||!kap::Modular::proof(test,n,m))return false;
        // The grading may use the parity of the target width.
        fullWidth=m;wide=0;
        return true;
    }
    // Cross-check survivors when generator elimination may have changed
    // order. Extra coordinate systems can only contribute a proof.
    bool standard(){
        if(!(flags&1024)||depth==n)return false;
        const auto& base=stack[depth-n-1].basis;
        if(!base.r||base.r==n-1||!extended||stack[depth-n].rescue)return false;
        bool free=base.words.size()==size_t(n+base.k);
        if(free&&(active>base.k||(depth-active<n-3&&engine.R.empty())))return false;
        if(!ctx.standard)ctx.standard.reset(new kap::Engine);
        auto& next=*ctx.standard;
        int r=(limited()&&(flags&33554432))?next.trial(n,active,edges.data(),depth,16384):
                                    next.classify(n,active,edges.data(),depth);
        if(r<0)return false;
        if(r==3){
            if(modular(next))return true;
            r=prove(next,false);
        }
        if(r>0)return true;
        if(shift(next,active))return true;
        return ctx.aliases->prune(n,m,active,next.rows(),next.columns(),edges.data(),depth,state.rank);
    }
    bool secondBasis(){
        if(!(flags&64)||engine.R.empty()||engine.rank>3||
           depth-active<n-3||depth<2*n||depth>128||
           active>stack[depth-n-1].active)return false;
        int length=0;
        for(auto w:engine.R)length+=w.n;
        if(length<11||depth<11)return false;
        if(engine.rank==n-1&&engine.R.size()<3)return false;
        if(engine.R.size()==1&&length<18)return false;
        if(!ctx.alternate)ctx.alternate.reset(new kap::Engine);
        auto& next=*ctx.alternate;
        const int trials=length<23?1:std::min(n-1,3);
        alternate.resize(4*depth);
        for(int iter=0;iter<trials;iter++){
            const int base=1+(n/2-1+iter)%(n-1);
            auto rename=[&](int x){return x==0?base:x==base?0:x;};
            for(int i=0;i<4*depth;i+=4){
                alternate[i]=edges[i];alternate[i+1]=edges[i+1];
                alternate[i+2]=rename(edges[i+2]);alternate[i+3]=rename(edges[i+3]);
            }
            int r=next.classify(n,active,alternate.data(),depth);
            if(r<0)continue;
            if(r==3){
                if(modular(next))return true;
                r=prove(next,false);
            }
            if(r>0)return true;
            if(shift(next,active))return true;
            kap::Word A[128];
            for(int p=0;p<n;p++)A[p]=next.rows()[rename(p)];
            if(ctx.aliases->prune(n,m,active,A,next.columns(),edges.data(),depth,state.rank))return true;
        }
        return false;
    }
    void add(int i,int j,int p,int q) {
        auto e=edges.data()+4*depth;
        e[0]=i;e[1]=j;e[2]=p;e[3]=q;
        state.add(i,j,p,q);filters.add(i,j,p,q);
        ++depth;
        active=std::max(active,1+std::max(i,j));
    }
    bool pending=false;
    void enter(Frame &a,bool replay=false) {
        const int c=a.choices[a.at],j=c/n,q=c%n;
        if(!inner&&a.first!=n*a.u+a.p){inner=depth;fullWidth=m;wide=0;}
        if(replay||!(flags&128)){add(a.u,j,a.p,q);return;}
        // Materialise the edge only for the children surviving the group.
        auto e=edges.data()+4*depth;
        e[0]=a.u;e[1]=j;e[2]=a.p;e[3]=q;
        ++depth;active=std::max(active,1+std::max(a.u,j));pending=true;
    }
    bool commit(){
        if(!pending)return true;
        pending=false;
        auto e=edges.data()+4*(depth-1);
        state.add(e[0],e[1],e[2],e[3]);
        filters.add(e[0],e[1],e[2],e[3]);
        return !localReject();
    }
    void leave(){
        auto e=edges.data()+4*(--depth);
        if(depth==inner)inner=0;
        if(depth==classic)classic=0;
        differences.rewind(depth);
        if(pending)pending=false;
        else{
            filters.remove(e[0],e[1],e[2],e[3]);
            state.remove(e[0],e[1],e[2],e[3]);
        }
        const auto& a=stack[depth-n];
        active=a.active;first=a.first;
    }
    bool advance() {
        while(depth>n){
            leave();
            auto& a=stack[depth-n];
            ++a.at;
            if(a.at==int(a.choices.size())&&a.next<a.end)more(a,a.at+16,true);
            if(a.at<int(a.choices.size())){enter(a);return true;}
        }
        return false;
    }
    int byMissing=0;
    // Partners of remaining rows may occur on either side. Each
    // obstruction in MapState::fits is monotone while both candidate
    // cells are still vacant. One
    // untouched column suffices for this existence test.
    bool missing(const Frame& a){
        if(!(flags&16777216)||a.u>=active||a.choices.size()<2)return false;
        int u=a.u;
        for(int p=a.p+1;p<n;++p){
            if(state.target[n*u+p]!=-1)continue;
            bool found=false;
            for(int j=a.first/n;j<std::min(m,active+1)&&!found;++j){
                if(j==u)continue;
                if(state.degree[j]==n)continue;
                for(int q=0;q<n;q++){
                    if(q!=p&&state.target[n*j+q]<0&&state.fits(u,j,p,q)){
                        found=true;break;
                    }
                }
            }
            if(!found){++byMissing;fullWidth=m;wide=0;return true;}
        }
        return false;
    }
    // Enumerate a prefix of exactly the old ordinal list. Every refill
    // happens after leaving a child, with the original parent restored.
    void more(Frame& a,int limit,bool account){
        int u=a.u,p=a.p;
        int v=a.next/n,begin=a.next%n;
        for(;v*n<a.end;v++,begin=0){
            if(v==u||state.degree[v]==n)continue;
            for(int q=begin;q<n;q++){
                int cell=n*v+q;
                if(q==p||state.target[cell]>=0)continue;
                if(state.fits(u,v,p,q)&&filters.fits(u,v,p,q)){
                    a.choices.push_back(uint16_t(cell));
                    if(int(a.choices.size())==limit){
                        a.next=cell+1;
                        return;
                    }
                }else if(account)++byPair;
            }
        }
        a.next=a.end;
    }
    // Keep v4 checkpoints. Only move a pivot strictly inside a
    // complete subtree, and never during restoration or frontier work.
    int inner=0,classic=0;
    int allowance=budget/8;
    int innerCap=std::min(allowance,16384);
    bool restorePivot(){
        const int d=inner;
        allowance-=tested-stack[d-n].started;
        if(allowance<0)throw std::runtime_error("speculative budget exceeded");
        innerCap=std::min(allowance,16384);
        while(depth>d)leave();
        classic=d;
        // The unchanged root already passed its parent checks. Keep
        // its basis, re-create its original ordinal list and descend
        // from the beginning. No internal cursor can escape.
        if(!frame(false))throw std::runtime_error("lost pivot root");
        auto& a=stack[d-n];
        if(a.choices.empty())return advance();
        a.started=tested;
        enter(a);
        return true;
    }
    int pivot(bool valid){
        if(n!=5||m!=12||cap||classic||(flags&2)||first>=n*active||
           (!inner&&(budget<512||allowance<8||budget-tested<=innerCap||containsBoundary())))return first;
        const bool words=valid&&(flags&128)&&(depth==n||stack[depth-1-n].connected);
        // Prefer a nearly complete column. Among equal degrees prefer
        // the shortest reduced product, then the original cell order.
        int best=first,degree=-1,length=0;
        for(int x=first;x<n*active;x++)if(state.target[x]==-1){
            int d=state.degree[x/n],len=0;
            if(words){
                auto a=engine.rows()[x%n],b=engine.columns()[x/n];
                if(a.n+b.n>64)return first;
                int k=0;
                while(k<a.n&&k<b.n&&a[a.n-1-k]==-b[k])++k;
                len=a.n+b.n-2*k;
            }
            if(d>degree||(d==degree&&len<length)){
                best=x;degree=d;length=len;
            }
        }
        return best;
    }
    bool frame(bool account,int ordinal=0,bool valid=false){
        while(first<n*m&&state.target[first]!=-1)++first;
        if(first==n*m)return false;
        // Prefix comparisons and orbit minima use the same fixed cell order.
        const int chosen=account&&!iso66?pivot(valid):first;
        // A moved pivot might have no partner and never enter a child.
        if(chosen!=first){fullWidth=m;wide=0;}
        int u=chosen/n,p=chosen%n;
        Frame &a=stack[depth-n];
        a.u=u;a.p=p;a.first=first;a.at=0;a.active=active;
        if(siblings.movable){
            auto available=siblings.movable;
            if(depth>n){
                auto e=edges.data()+4*(depth-1);
                available=siblings.fix(stack[depth-n-1].free,e[1],e[3]);
            }
            a.free=siblings.fix(available,u,p);
        }
        a.choices.clear();
        if(iso66){
            a.orbit66.clear();
            a.detached66=depth>n&&(stack[depth-n-1].detached66||
                                    stack[depth-n-1].u>=stack[depth-n-1].active);
        }
        a.conditional.reset();
        // When the pivot itself is unused retain one other unused column.
        a.next=n*(u==first/n?u+1:first/n);
        a.end=n*std::min(m,std::max(active,u+1)+1);
        int limit=a.end;
        // A restored cursor can point beyond the first batch. Keep both
        // choices needed by missing() and a few siblings for split points.
        if((flags&268435456)&&a.end-a.next>96)
            limit=std::min(limit,ordinal+(depth==n?64:4));
        more(a,limit,account);
        return true;
    }
    bool atStop()const{
        int d=depth-n;
        for(int k=0;k<d && k<int(stop.size());k++){
            if(stack[k].at<stop[k])return false;
            if(stack[k].at>stop[k])throw std::runtime_error("unreachable upper cursor");
        }
        if(d>int(stop.size()))throw std::runtime_error("upper cursor passed");
        return d==int(stop.size());
    }
    // An interval can end inside a subtree that a new proof discharges
    // at its parent. In that case the interval is complete.
    bool containsBoundary()const{
        int d=depth-n;
        if(int(stop.size())<=d)return false;
        for(int k=0;k<d;k++)if(stack[k].at!=stop[k])return false;
        return true;
    }
    // Keep the unaccelerated walk in step with the reference JS walk,
    // including the cursor returned at each small budget.
    bool useSquare()const{return n==m&&accelerated();}
    bool useTrace()const{return (m==n||m==n+1)&&accelerated();}
    // A score-zero centre would force every eligible column to be a
    // permutation without a two-cycle. See proofs/maps64/README_RU.md.
    // These are facts about the canonical search at this support only.
    bool impossibleCentre()const{
        // A 5 x 12 centre of score < 34 forces a simple 5-regular
        // graph of columns. All 7849 such graphs were covered separately.
        // See proofs/geometry64. Do not remove any cursor digits here.
        return accelerated() &&
               ((state.rank==0 && ((n==3 && m>=6) || (n==4 && (m==14||m==15)))) ||
                (n==5 && m==12 && (state.rank<34||state.forbiddenFive(0))) ||
                (n==6 && (m==10||m==12) && state.forbiddenSix(0)) || state.extendedStar(0));
    }
    int centreCut=0;
    bool useTriangle()const{return n==5&&m==12&&accelerated();}
    bool graphCut()const{
        if(depth<=n||!accelerated()||!((n==3&&m<=40)||(n==5&&m==12)||(n==6&&(m==10||m==12)&&!pending)))return false;
        const int* e=edges.data()+4*(depth-1);
        if(n==6)return state.forbiddenSix(e[0])||state.forbiddenSix(e[1]);
        if(n==3)return state.closesSquare(e[0],e[1])||state.closesPentagon(e[0],e[1],e[2],e[3]);
        if(pending?state.newDoubleFive(e[0],e[1],e[2],e[3]):
                   (state.forbiddenFive(e[0])||state.forbiddenFive(e[1])))return true;
        return state.doubleTriangle(e[0],e[1],pending);
    }
    bool addedBound(const int32_t* e)const{
        return (useTrace() && (state.traceBound(e[0],e[3])||state.traceBound(e[1],e[2]))) ||
               (useSquare() && (state.squareBound(e[0],e[2])||state.squareBound(e[1],e[3])));
    }
    bool localReject(){
        if(filters.bad())return true;
        if(depth==n)return state.excluded(-1,-1,-1,-1);
        const auto e=edges.data()+4*(depth-1);
        // The entire root has n edges, below either strict threshold.
        if((accelerated()&&(state.manyInThree(e[0],e[1])||
                (depth>=10&&state.manyInBlock(e[0],e[1],active))))||
           ((n==6&&(m==10||m==12))&&accelerated()&&(state.forbiddenSix(e[0])||state.forbiddenSix(e[1])))||
           (useTrace()&&addedBound(e))){fullWidth=m;wide=0;return true;}
        return state.excluded(e[0],e[1],e[2],e[3]);
    }
    bool probe(const kap::Engine::Basis &basis,kap::Word w,const kap::EquationCache::Key* cached=nullptr){
        if(learned(basis,w,cached))return true;
        if(!ctx.alternate)ctx.alternate.reset(new kap::Engine);
        auto &test=*ctx.alternate;
        int r=test.impose(basis,w,flags&262144?&ctx.pre:nullptr);
        if(r==3)r=prove(test,false);
        return r>0;
    }
    bool canPack()const{
        return enhanced() && (flags&67108864) && (flags&1048576) &&
               kap::Packing::eligible(m-active,n*active-2*depth);
    }
    bool packed(const kap::Engine::Basis &b){
        return packing.reject(b,n,m,depth,first,state,ctx.charts,ctx.equations,
            [&](const kap::Engine::Basis &basis,kap::Word w){return probe(basis,w);});
    }
    // Coverage does not change ordinal choices. Try the packing bound
    // before computing the pivot masks. Keep the saved basis on success
    // of the prefix so it can also be used for normal child extensions.
    bool covered(bool valid,bool& saved){
        if(!(flags&128)||!(flags&1048576))return false;
        if(coverage.vacancies(n,m,active,depth)){fullWidth=m;wide=0;return true;}
        if(!valid||
           (engine.rank!=2&&!(accelerated()&&engine.rank==3&&((active==m&&engine.R.size()>=2)||(n==5&&m==12&&active<m&&m-active<=3))))||
           n*active-2*depth<4||(m-active>7&&!canPack())||
           (depth>n&&!stack[depth-n-1].connected))return false;
        auto& b=stack[depth-n].basis;
        engine.saveBasis(b,flags&8388608);saved=true;
        if(sweepPairs(b)){fullWidth=m;wide=0;return true;}
        if(canPack()&&packed(b)){fullWidth=m;wide=0;return true;}
        if(m-active>7)return false;
        if((flags&67108864)&&b.r==2&&ctx.charts.exclude(b,n,m,depth,first,state))++byAtlas;
        else if((flags&16)&&tail.reject(b,n,m,depth,first,state,ctx.charts,
            b.r==3?ctx.eq3:ctx.equations,accelerated(),
            [&](const kap::Engine::Basis &basis,kap::Word w,const kap::EquationCache::Key* cached){return trial(basis,w,cached);},
            enhanced())){ /* all short matching prefixes failed */ }
        else if(!coverage.reject(b,n,m,active,depth,first,state))return false;
        fullWidth=m;wide=0;
        return true;
    }
    void capture(Frame& a,bool valid,bool saved=false){
        a.started=tested;a.phase=0;
        if(!saved)a.basis.r=0;
        if(!(flags&128))return;
        a.connected=(depth==n||stack[depth-n-1].connected)&&a.u<active;
        if(!saved&&a.connected&&valid&&!a.choices.empty())engine.saveBasis(a.basis,flags&8388608);
    }
    bool extended=false;
    int classify(kap::PrePair* pair=nullptr){
        extended=false;
        auto& current=stack[depth-n];
        current.rescue=false;
        if((flags&8388608)&&2*depth==n*m)return engine.classify(n,active,edges.data(),depth);
        if((flags&128)&&depth>n){
            auto& base=stack[depth-n-1].basis;
            const int d=4*(depth-1);
            // Without eliminated labels, rebuilding unreduced column words
            // can expose substantially shorter consequences. If the single
            // old relation has not reduced any columns, an edge inside the
            // known support appends exactly the same raw word either way.
            bool full=base.r==n-1&&base.words.size()>size_t(n+base.k);
            bool exact=!base.reduced&&base.words.size()==size_t(n+base.k+1)&&edges[d+1]<base.k;
            const bool compact=base.letters.size()<=1024&&base.words.size()<=128;
            const bool rescue=stack[depth-n-1].rescue;
            // Start budgeting substitutions before a compact snapshot
            // overflows. Keeping the equation preserves every constraint.
            const bool balance=(flags&33554432)&&limited()&&base.r>2&&base.letters.size()>=192;
            if(base.r&&(compact||balance)&&(!full||exact)&&!rescue){
                int r=engine.extend(base,edges.data()+d,pair,(flags&2097152)?&moves:nullptr,
                                   balance?&collect:nullptr);
                if(r>=0){extended=true;++shortcut;return r;}
                if(pair)pair->pending={};
            }
            if(limited()){
                int r=-1;
                // Do not rebuild a lost basis at every child. After an overflow
                // the raw constraints remain available to the difference test.
                // Full leaves still use the unconditional path above.
                if(!rescue||(!base.r&&(!(flags&33554432)||!(depth%16)))){
                    r=engine.trial(n,active,edges.data(),depth);
                    if(r>=0)return r;
                }
                current.rescue=true;
                if(!base.r)return -1;
                r=engine.extend(base,edges.data()+d,pair,(flags&2097152)?&moves:nullptr,&collect);
                if(r>=0){++shortcut;extended=true;}
                return r;
            }
        }
        return engine.classify(n,active,edges.data(),depth);
    }
    bool aliasChecked=false;
    int group(bool &valid){
        aliasChecked=false;partitionReady=false;
        // The raw pair key must correspond to this exact elimination.
        // Never learn host fallbacks on a different labelling, or properties
        // of a particular set of coordinates, as presentation-only facts.
        ctx.pre.pending={};
        int r=classify(flags&262144?&ctx.pre:nullptr);
        valid=r>=0;
        // An unavailable proof is never a rejection. A leaf still
        // receives the full fallback, including the host if necessary.
        if(r<0&&limited()){++collect.deferred;return 0;}
        if(r<0)return host.call(2,active,depth,edges.data(),4*depth);
        if((flags&134217728)&&(r==0||r==3)&&engine.rank<n-1&&n*active>=96&&
           star.better(n,active,engine,state)){
            ++star.count;return 5;
        }
        if((r==0||r==3)&&shift(engine,active)){
            ++byShift;return 5;
        }
        if(r!=3){
            ctx.pre.save(r);
            return r;
        }
        if((flags&1073741824)&&kap::Normal::reject(engine)){++byNormal;return 5;}
        // The free-product equality proof depends on the raw edges
        // and the sealed star rank only, even before a pending commit.
        if((flags&16777216)&&engine.rank>2&&engine.R.size()>1){
            aliasChecked=true;
            if(aliases()){++byAlias;return 5;}
        }
        r=prove(engine,true);
        ctx.pre.save(r);
        if(!r&&modular(engine)){
            ++byModulo;return 5;
        }
        return r;
    }
    int prove(kap::Engine& engine,bool original){
        int r;
        // A failed attempt at a proof only leaves a larger tree. Do not
        // pollute the shared certificate cache with this fast-path miss.
        const bool fast=(flags&128)&&(!(flags&1)||(flags&32));
        if(fast&&engine.R.size()==1&&engine.rank>2)return 0;
        key[0]=engine.rank;key[1]=int(engine.R.size());
        size_t used=2;
        for(auto w:engine.R){
            if(limited()&&used+size_t(w.size())>=4096){++collect.deferred;return 0;}
            if(used+size_t(w.size())>=4096)
                return original?host.call(2,active,depth,edges.data(),4*depth):-1;
            key[used++]=w.size();
            std::copy(w.begin(),w.end(),key+used);
            used+=w.size();
        }
        r=ctx.access(key,used);
        if(r!=3){++hits;return r;}
        if(original&&learning()&&(flags&1)&&ctx.lemmas.check(engine.rank,engine.R.data(),int(engine.R.size()),{},n*m-2*depth)){
            ctx.access(key,used,4);++hits;return 4;
        }
        if(original&&learning()&&(flags&1)&&!ctx.hints.empty()&&
           ctx.maybe(Context::fingerprint(key,used))){
            r=host.call(11,n*m-2*depth,depth,key,int(used));
            if(r==2||r==4){
                ctx.access(key,used,r);++hits;return r;
            }
        }
        // Many delayed substitutions can leave a large presentation.
        // On inner nodes only, a cache miss does not justify a separate
        // coset enumeration for every surviving generator. There is no
        // certificate to store in this case. Full leaves use all markers.
        if(fast&&(flags&33554432)&&limited()&&engine.rank>8&&engine.R.size()>16){
            ++collect.deferred;
            return 0;
        }
        if(fast&&(flags&4096)&&limited()&&engine.noWideMarker())return 0;
        kap::Orbits::Key orbit;
        if(fast&&engine.rank==2){
            if((flags&1048576)&&coverage.rejects(engine.R))return 4;
            if((flags&65536)&&engine.R.size()>=2){
                int hit=ctx.orbits.probe(engine.R,orbit);
                if(hit!=3){++hits;return hit;}
            }
            if(engine.localSolvable(flags&262144?&ctx.pre:nullptr)){
                ctx.orbits.save(orbit,2);
                ctx.access(key,used,2);
                return 2;
            }
            if(engine.R.size()==1)return 0;
        }
        const bool deep=active==m&&n*m-2*depth>=22;
        // With three or more relators the extra deductions tend to
        // close the table early. Keep the smaller cap for sparse systems.
        const bool balanced=enhanced()&&fast&&limited()&&engine.rank==2&&engine.R.size()==2&&n*m-2*depth>=16;
        const int rows=balanced?1500:enhanced()&&engine.R.size()>=3?kap::TailCosets::Max:
                       accelerated()?(deep&&engine.R.size()==2?768:512):(deep?640:272);
        auto certify=[&]{
            if(enhanced()&&fast&&limited()&&engine.rank==3&&engine.R.size()>=3&&engine.R.size()<=8&&n*m-2*depth>=16){
                if(!ctx.tripleTrial)ctx.tripleTrial.reset(new kap::TrialTable<3,3072>);
                if(tripleProbe(engine.R.data(),int(engine.R.size()),1100))return 4;
            }
            if((flags&16)&&fast&&limited()&&engine.rank==2&&engine.R.size()>=2){
                if(!ctx.tailCosets)ctx.tailCosets.reset(new kap::TailCosets);
                ctx.tailCosets->added=0;
                const int code=engine.certificate(true,ctx.tailCosets.get(),rows,accelerated(),balanced);
                overlapRules+=ctx.tailCosets->added;
                return code;
            }
            return engine.certificate((flags&128)!=0);
        };
        if(!original){
            // Negative ranks are private to optional probes. Never let a
            // failed attempt shadow a host lookup, a full leaf or a proof.
            const bool optional=accelerated()&&fast&&limited()&&engine.rank==2;
            if(optional){
                key[0]=-rows;
                if(ctx.access(key,used)==0)return 0;
                key[0]=engine.rank;
            }
            r=certify();
            if(!r&&optional){
                key[0]=-rows;
                ctx.access(key,used,0);
            }
            if(r<=0)return r;
        }else if((flags&1)&&!(flags&32)) r=host.call(1,active,depth,key,int(used));
        else {
            r=certify();
            if(r<0)r=host.call(1,active,depth,key,int(used));
            else if(flags&1){
                if(!r && (engine.rank==2||(engine.rank==3&&engine.R.size()>=2))) r=host.call(7,active,depth,key,int(used));
                else if(r && (!(flags&32768)||exported<12)){
                    host.call(6,r,depth,key,int(used));++exported;
                }
            }
        }
        if(r!=0 && r!=2 && r!=4)throw std::runtime_error("invalid certificate");
        ctx.orbits.save(orbit,r);
        ctx.access(key,used,r);
        return r;
    }
    bool forced(const Frame &a){
        if(!(flags&128)||!a.connected||a.choices.empty())return false;
        if(!(flags&524288))return false;
        // A connected parent's marked alphabet is the same one used by
        // Tail. Share only contradictions of the exact equations. All
        // geometric tests remain in ForcedColumns and outside the cache.
        auto& b=a.basis;
        if(b.r==3){
            if(b.words.size()<size_t(n))return false;
            unsigned marks=0;
            for(int i=0;i<n;++i){
                auto w=b.words[i];
                if(!w.n)marks|=1;
                else if(w.n==1&&w[0]>0&&w[0]<=3)marks|=1u<<w[0];
            }
            if(marks!=15)return false;
        }
        auto& memo=b.r==3?ctx.eq3:ctx.equations;
        kap::EquationCache::Key prior;
        bool reuse=kap::ForcedColumns::share(n,m)&&(b.r==2||b.r==3)&&
                   b.n==n&&b.k==active&&b.words.size()<size_t(n+active+6);
        for(int i=n+active;reuse&&i<int(b.words.size());i++)
            reuse=memo.extend(prior,b.words[i],b.r);
        bool reject=residual.reject(a.basis,n,m,active,depth,first,state,tested,
            [&](const kap::Engine::Basis &b,kap::Word w){
                if((flags&67108864)&&ctx.charts.reject(b,w))return true;
                auto key=prior;
                bool ok=reuse&&memo.extend(key,w,b.r);
                if(ok){
                    int hit=memo.lookup(key);
                    if(hit>0||memo.subset(key))return true;
                    if(hit==0)return false; // unknown, never a proof
                }
                if(!ctx.alternate)ctx.alternate.reset(new kap::Engine);
                kap::Engine &test=*ctx.alternate;
                int r=test.impose(b,w,flags&262144?&ctx.pre:nullptr);
                if(r==3)r=prove(test,false);
                if(ok)memo.save(key,r>0);
                return r>0;
            });
        if(reject){fullWidth=m;wide=0;}
        return reject;
    }
    int byJoint=0,jointNodes=0,jointProbes=0,jointStopped=0;
    // The full F2 residual is meaningful for a fresh star, never for a
    // restricted cursor interval. Keep all caches and substituted labels
    // private. On any incomplete answer, run the usual v4 frame below.
    bool jointRoot(){
        if(!(flags&2048)||!enhanced()||cap||depth!=n||tested!=1||!stop.empty()||
           !((n==5&&m==14)||(n==6&&m==12)||(n==7&&m==10)||(n==8&&m==8))||
           engine.rank!=2)return false;
        // With an inherited relation the ordinary proof typically
        // finishes before a second proof search could pay for itself.
        if(!engine.R.empty()||(active!=4&&!(active==3&&n==5&&m==14)))return false;
        auto proof=std::make_unique<kap::JointProof64>();
        auto& b=proof->b;
        engine.saveBasis(b,true);
        if(b.n!=n||b.k!=active||b.r!=2||b.words.size()!=size_t(n+active)+engine.R.size())return false;
        unsigned marks=0;
        for(int i=0;i<n;++i){
            auto w=b.words[i];
            if(!w.n)marks|=1;
            if(w.n==1&&w[0]>0&&w[0]<=2)marks|=1u<<w[0];
        }
        if(marks!=7)return false;
        if(!host.call(15,active,depth)){jointStopped=1;return false;}
        if(learning())ctx.mining.start(n);
        kap::adjust64::apply(b);
        auto residue=std::make_unique<kap::Residue64>();
        residue->completeSupport=true;
        auto allow=std::getenv("KAP_CLOSURES65");
        residue->allow65=learning()&&allow&&allow[0]=='1'&&!allow[1];
        const char* gaps=std::getenv("KAP_GAPS65");
        residue->allowGaps65=learning()&&gaps&&*gaps=='1'&&!gaps[1];
        residue->context=this;
        residue->poll=[](void *p){
            auto& w=*static_cast<Walk*>(p);
            return w.host.call(15,w.active,w.depth)!=0;
        };
        bool closed=residue->reject(b,n,m,active,state,proof->charts,proof->e2,30000000,
            [&](const kap::Engine::Basis &a,kap::Word w,const kap::EquationCache::Key* key){
                if(!learning())return proof->prove(a,w,n==8&&m==8);
                return ctx.mining.apply(a,w,key,[&]{return proof->prove(a,w,n==8&&m==8);});
            });
        ctx.mining.stats[18]+=residue->root65;
        ctx.mining.stats[19]+=residue->steps65;
        ctx.mining.stats[14]+=residue->clos.filled;
        ctx.mining.stats[15]+=residue->clos.cuts;
        jointNodes=int(residue->nodes);jointProbes=int(residue->probes);
        jointStopped=int(residue->cancelled);
        if(!closed||jointStopped||residue->open||residue->budget<0)return false;
        byJoint=1;fullWidth=m;wide=0;return true;
    }
    bool result(bool done,std::vector<int32_t>& out){
        if(!done&&inner)throw std::runtime_error("internal ordinals in checkpoint");
        if(learning()&&(flags&1))ctx.lemmas.flush([&](int32_t* buf,int size){
            host.call(13,size,0,buf,size);
        });
        if(iso66&&(isoChecks||byIso))host.call(16,isoChecks,byIso);
        out={tested,failed,solvable,collision,byMap,byPair,retry,dead,open,hits,maxDepth,
             fullWidth,wide,byAlias,frontier,done?0:depth-n,byExtra,shortcut,byShift,
             byModulo,byOriginal,byCubic,cubicNodes,lift,checked};
        if(!done)for(int i=0;i<depth-n;i++){
            out.push_back(stack[i].at);
            int k=int(stack[i].choices.size());
            out.push_back(stack[i].next<stack[i].end?-k:k);
        }
        if(flags&524288){
            out.push_back(residual.blocked);
            out.push_back(residual.checked);
            out.push_back(residual.probes);
        }
        if(flags&1048576){
            out.push_back(coverage.blocked);
            out.push_back(coverage.checks);
            out.push_back(coverage.algebra);
        }
        if(flags&2097152){
            out.push_back(moves.bridges);
            out.push_back(moves.reductions);
        }
        if(flags&4194304)out.push_back(siblings.pruned);
        if(flags&8388608)out.push_back(collect.changes);
        if(flags&16777216){
            out.push_back(layers.blocked);out.push_back(layers.checks);out.push_back(layers.collisions);
            out.push_back(layers.oddProofs);out.push_back(layers.powers);
        }
        if(flags&8388608)out.push_back(collect.deferred);
        if(flags&16777216)out.push_back(byMissing);
        if(flags&33554432){
            out.push_back(byDifference);out.push_back(byJump);
            out.push_back(byInherited);out.push_back(byOverlay);
        }
        if(flags&67108864){out.push_back(byChart);out.push_back(byAtlas);}
        if(flags&134217728)out.push_back(star.count);
        if(flags&536870912){out.push_back(polynomial.hits);out.push_back(polynomial.estimates);}
        if(flags&1073741824)out.push_back(byNormal);
        if(flags&16){
            out.push_back(tail.blocked);out.push_back(tail.checks);
            out.push_back(tail.probes);out.push_back(tail.hits);
        }
        if(flags&131072){
            out.push_back(packing.blocked);out.push_back(packing.checks);
            out.push_back(packing.probes);out.push_back(packing.hits);
            out.push_back(directTrials);out.push_back(directProofs);out.push_back(overlapRules);
        }
        if(learning()){
            out.push_back(bans.checks);out.push_back(bans.hits);
            out.push_back(bans.learned);out.push_back(bans.removed);
            out.push_back(bans.proofs);out.push_back(bans.jumps);
            out.push_back(bans.portable);out.push_back(fromEquation);out.push_back(early);out.push_back(tail.subsets);out.push_back(bans.archived);
        }
        if((flags&2048)&&n!=3){
            out.push_back(byJoint);out.push_back(jointNodes);
            out.push_back(jointProbes);out.push_back(jointStopped);
        }
        if(families.budget)families.report(ctx.projectionStats);
        return done;
    }
public:
    Walk(Context& c,Host& h,const std::vector<int32_t>& conf,const std::vector<int32_t>& root,bool useIso=false)
     :ctx(c),engine(*c.runner),n(conf[0]),m(conf[1]),budget(conf[2]),flags(conf[3]),cap(conf[4]),
      host(h),state(n,m),iso66(useIso),filters(n,m,true,root.data(),0,&ctx.filters),
      edges(n*m*2),stack(n*m/2+1-n),stop(conf.begin()+7+conf[5],conf.end()){
        families.budget=ctx.projectionBudget;
        tail.reuse=learning();
        tail.distinct=enhanced();
        state.triangleProof=useTriangle();
        collect.rows=(flags&4096)?128:64;
        for(int p=0;p<n;p++){
            auto e=root.data()+4*p;
            add(e[0],e[1],e[2],e[3]);
        }
        rootWidth=active;
        state.seal();
        if(impossibleCentre())centreCut=n;
        if(useTrace())for(int i=0;i<n;++i){
            auto e=root.data()+4*i;
            if(state.traceBound(e[0],e[3])||state.traceBound(e[1],e[2])){centreCut=n;break;}
        }
        if(useSquare())for(int i=0;i<n;++i)if(state.squareBound(i,i)){centreCut=n;break;}
        if(flags&4194304)siblings.init(n,root.data());
        // A zero length interval checks the cursor only. Do not book
        // a cut or spend group probes for a node that will never run.
        const bool verifyOnly=conf[5]&&conf[5]==conf[6]&&
                              std::equal(stop.begin(),stop.end(),conf.begin()+7);
        for(int k=0;k<conf[5];k++){
            if(filters.bad()||state.excluded(-1,-1,-1,-1)||conf[7+k]<0||conf[7+k]>=n*m||!frame(false,conf[7+k]))
                throw std::runtime_error("invalid cursor parent");
            Frame &a=stack[k];
            int i=conf[7+k];
            if(i<0||i>=int(a.choices.size()))throw std::runtime_error("invalid cursor choice");
            if(!centreCut&&(flags&128)){
                if(!cut&&!polynomialCut&&!packingCut)cut=contradiction();
                int r=(cut||polynomialCut||packingCut)?-1:classify();
                if((r==0||r==3)&&polynomialReject(engine,active))polynomialCut=depth;
                capture(a,r==0||r==3);
                // Old snapshots can lie below a newly provable ancestor.
                // Still replay and validate the complete ordinal path.
                if(!verifyOnly && !polynomialCut && !packingCut && !cut && canPack() &&
                   a.connected && a.basis.r==2 && (r==0||r==3) &&
                   a.basis.k==active && !a.choices.empty() && packed(a.basis))
                    packingCut=depth;
            }
            a.at=i;
            // A split may start below a duplicate ancestor. Validate the
            // entire saved path, then close just that ancestor's interval.
            if(iso66&&!verifyOnly&&!centreCut&&!packingCut&&!polynomialCut&&!cut&&
               k+1<conf[5]&&equivalent66(depth)){
                centreCut=depth+1;++byIso;
            }
            enter(a,true);
            // Validate every old ordinal, even below a new proof.
            if(!centreCut&&!packingCut&&!polynomialCut&&!cut&&
               ((useTrace()&&addedBound(edges.data()+4*(depth-1)))||graphCut()))centreCut=depth;
        }
    }
    bool run(std::vector<int32_t>& out){
        shortcut=0;
        // The small-degree graph proof is independent of every DFS
        // subtree. Only try it at a fresh canonical root, never on a slice.
        if((flags&2048)&&n==3&&m<=20&&!cap&&depth==n&&stop.empty()&&
           ((ctx.cubicSolved&(1u<<m))||kap::cubicExclude(m,engine,cubicNodes))){
            ctx.cubicSolved|=1u<<m;
            tested=1;byCubic=1;byMap=1;wide=0;maxDepth=n;fullWidth=m;
            return result(true,out);
        }
        if(!stop.empty()&&atStop())return result(true,out);
        for(;;){
            ++tested;layers.extra=false;stack[depth-n].known.clear();
            maxDepth=std::max(maxDepth,depth);
            bool descend=false,valid=false,saved=false,needReplay=false;
            if(centreCut){
                while(depth>centreCut)leave();
                centreCut=0;fullWidth=m;wide=0;++byMap;
            }else if(packingCut){
                while(depth>packingCut)leave();
                packingCut=0;fullWidth=m;wide=0;++byMap;
            }else if(polynomialCut){
                while(depth>polynomialCut)leave();
                polynomialCut=0;fullWidth=m;wide=0;++byMap;++byShift;
            }else if(cut&&pruneDiff())++byMap;
            else if(graphCut()){fullWidth=m;wide=0;++byMap;}
            else if(twin()){++siblings.pruned;++byMap;}
            else if(iso66&&depth>n&&equivalent66(depth-1)){
                fullWidth=m;wide=0;++byMap;++byIso;
            }
            else if(equation()){++byMap;++byChart;}
            else if(inherited()){++byMap;++byInherited;}
            else if(!pending&&localReject())++byMap;
            else if(earlyConflict())++byMap;
            else if(banned())++byMap;
            else{
                int r=group(valid);
                if(r==1||r==2||r==4)learnConflict();
                if(r==1)++collision;
                else if(r==2)++solvable;
                else if(r==4)++failed;
                else if(r==5)++byMap;
                else if(r!=0)throw std::runtime_error("invalid group answer");
                else if(!commit()||!filters.passed())++byMap;
                else if(layered(valid,saved))++byMap;
                else if((flags&8)&&valid&&(!aliasChecked||layers.extra)&&aliases()){
                    ++byAlias;++byMap;
                }else if(refine(valid))++byMap;
                else if((flags&2097152)&&(!cap||depth<cap)&&covered(valid,saved))++byMap;
                else if(valid&&standard()){
                    ++byOriginal;++byMap;
                }else if(valid&&secondBasis()){
                    ++byExtra;++byMap;
                }else if(valid&&jointRoot()){
                    ++byMap;
                }else{
                    int full=2*depth==n*active;
                    if(full)fullWidth=std::max(fullWidth,active);
                    if(active+full>=m)wide=0;
                    if(flags&2)host.call(3,active,depth);
                    if(cap&&depth>=cap)++frontier;
                    else if(!(flags&2097152)&&covered(valid,saved))++byMap;
                    else if(!frame(true,0,valid)){
                        if(inner)needReplay=descend=true;
                        else if(host.call(4,active,depth,edges.data(),4*depth))++retry;
                        else ++open;
                    }else{
                        auto& a=stack[depth-n];
                        if(a.choices.empty())++dead;
                        else{
                            capture(a,valid,saved);
                            if(missing(a)||forced(a))++byMap;
                            else {enter(a);descend=true;}
                        }
                    }
                }
            }
            if(!needReplay&&(flags&8192)&&!(tested&31)&&revisit())descend=false;
            if(!descend&&!stop.empty()&&containsBoundary())return result(true,out);
            if(!descend&&!advance()){
                if(!stop.empty())throw std::runtime_error("upper cursor beyond tree");
                return result(true,out);
            }
            if(!stop.empty()&&atStop())return result(true,out);
            bool pause=tested>=budget||((flags&4)&&(tested==1||tested%8==0)&&!host.call(5,active,depth));
            if(inner&&(needReplay||pause||tested-stack[inner-n].started>=innerCap)){
                if(!restorePivot())return result(true,out);
                if(!stop.empty()&&atStop())return result(true,out);
            }
            if(pause)return result(false,out);
        }
    }
};

