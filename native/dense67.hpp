#pragma once
// 10x10 only. Column order and row arrows here have no distinguished
// "best star". In particular Walk's rank and root cache cannot be used.
#include "kap_engine.hpp"
#include "differences.hpp"
#include "cosets72.hpp"
#include "blocks73.hpp"
#include <vector>
#include <array>
#include <stdexcept>
#include <algorithm>
#include <memory>
#include <cstdint>

namespace kap {
template<class Training> class Dense67 {
    static constexpr int src[10]={0,0,1,0,1,2,0,1,2,3};
    static constexpr int dst[10]={1,2,2,3,3,3,4,4,4,4};
    static constexpr int full=1023;
    // Kind 0: a whole trie below (ABC, AB path lengths). Kind 1: the
    // lab's fixed, labelled five-column problem. Kind 2: all completions
    // of an arbitrary fixed prefix (no assumed maximum or root score).
    const int kind,abc,budget;
    const bool poll,propagate,greedy,deferred,freeHintEnabled;
    const std::vector<int32_t>& codes;
    std::vector<int32_t> start,stop;
    int32_t edge[200]{},preview[200]{};
    int used[10]{},adj[10][10]{},rows[10][10]{},seed=0,previewSize=0;
    Differences diff{true};
    Engine &engine;
    Training &training;
    struct State {
        bool badCoset=false;
        uint64_t waiting=0;
        int forced=-1;
        int depth=0,active=2,stage=3,left=0,right=0,target[10]{},E=0;
    };
    struct Move { int a,b,p,q; };
    struct Frame {
        State parent;
        std::vector<Move> moves;
        int at=0;
    };
    std::array<Frame,60> stack;
    State now;
    bool staged=false;
    int level=0,tests=0,live=0,deepest=0,graph=0,byDiff=0,byGroup=0,overflow=0,
        toFour=0,toFive=0,tail=0,empty=0,rowCuts=0,recheckSteps=0,byReplay=0;
    std::unique_ptr<Differences> otherDiff;
    std::unique_ptr<Engine> otherEngine;
    int byParity=0,byOrder=0,byBound=0,reserved=0;
    int stepOf[100]{},mate[100]{},born[10]{};
    Blocks73& blocks;
    Blocks73::Stats blockStats;
    std::shared_ptr<LinkSupport73> support;
    int blockMode=0;
    int byCosets=0,byFree=0,freeChecks=0,freeHint[100]{};
    int freePivot()const{
        int x=-1,left=11;
        for(int i=0;i<5;i++){
            int free=full&~used[i]&~int(now.waiting>>(10*i));
            if(free&&__builtin_popcount(free)<left){
                left=__builtin_popcount(free);x=10*i+__builtin_ctz(free);
            }
        }
        return x;
    }
    // A block is (sum, edges to column 0, ..., edges to column j-1).
    // For a permutation greedily remove paired products from its odd sets.
    // These are lower bounds on the best attainable code, even when some
    // equalities are still unknown. Only a strictly better code is a cut.
    bool better(int j,unsigned pool,uint64_t sets[5],uint64_t odd[5])const{
        if(j>=5||j>=now.stage)return false;
        const int offset=j*(j-1)/2;
        for(unsigned rest=pool;rest;rest&=rest-1){
            int i=__builtin_ctz(rest),total=0,delta=0;
            uint64_t bits=sets[i],next[5];
            for(int t=0;t<j;t++){
                int v=__builtin_popcountll(odd[t]&bits)-now.target[offset+t];
                total+=v;
                if(!delta)delta=v;
                next[t]=odd[t]&~bits;
                bits&=~odd[t];
            }
            if(total?total>0:delta>0)return true;
            if(total||delta||j+1==now.stage)continue;
            next[j]=bits;
            if(better(j+1,pool^(1u<<i),sets,next))return true;
        }
        return false;
    }
    bool betterCode(const int* chain)const{
        uint64_t sets[5]{},odd[5]{};
        int root[50],n=std::min(now.stage,now.active);
        bool repeated=false;
        for(int i=0;i<10*n;i++){
            int y=chain[i];
            root[i]=y<0?i:root[y];
            if(y>=0&&(!stepOf[i]||mate[i]!=y))repeated=true;
            sets[i/10]|=uint64_t(1)<<root[i];
        }
        return repeated&&better(0,(1u<<n)-1,sets,odd);
    }
    // Once all ten columns are exposed, every unused exterior cell must
    // have some unused partner. A failed trial is rolled back completely.
    // Missing a proof, or skipping a trial for cost, always keeps the node.
    bool freeSupport(){
        for(int x=99;x>=50;x--)if(!stepOf[x]){
            auto ok=[&](int y){
                if(stepOf[y]||y/10==x/10||y%10==x%10)return false;
                if(diff.productId(x)==diff.productId(y))return true;
                ++freeChecks;
                auto t=edge+4*now.depth;
                t[0]=y/10;t[1]=x/10;t[2]=y%10;t[3]=x%10;
                const bool valid=!diff.check(10,10,10,edge,now.depth+1);
                diff.rewind(now.depth);
                return valid;
            };
            if(ok(freeHint[x]))continue;
            int y=0;
            for(;y<100;y++)if(y!=freeHint[x]&&ok(y))break;
            if(y==100){++byFree;return false;}
            freeHint[x]=y;freeHint[y]=x;
        }
        return true;
    }
    void put(int k,int a,int b,int p,int q){
        if(k<0||k>=50||unsigned(a)>=10||unsigned(b)>=10||a==b||
           unsigned(p)>=10||unsigned(q)>=10||p==q||(used[a]>>p&1)||(used[b]>>q&1))
            throw std::runtime_error("invalid dense pairing");
        if(b==9&&!used[b])prefix=k;
        if(!used[b])born[b]=k+1;
        const int x=10*a+p,y=10*b+q;
        stepOf[x]=stepOf[y]=k+1;
        mate[x]=y;mate[y]=x;
        used[a]|=1<<p;used[b]|=1<<q;
        ++adj[a][b];++adj[b][a];++rows[p][q];++rows[q][p];
        int32_t *e=edge+4*k;e[0]=a;e[1]=b;e[2]=p;e[3]=q;
    }
    void undo(int k){
        auto e=edge+4*k;
        used[e[0]]^=1<<e[2];used[e[1]]^=1<<e[3];
        stepOf[10*e[0]+e[2]]=stepOf[10*e[1]+e[3]]=0;
        --adj[e[0]][e[1]];--adj[e[1]][e[0]];
        --rows[e[2]][e[3]];--rows[e[3]][e[2]];
        if(support&&k<support->d)support.reset();
        if(projection&&k<projection->count)projection.reset();
        diff.rewind(k);
    }
    static void block(State& s,int end,int first,int v){
        for(int i=end-1;i>=first;--i){s.target[i]=v%10;v/=10;}
    }
    static int mass(const State& s){
        int n=0;for(int a:s.target)n+=a;
        return n;
    }
    static bool triangle(int a,int b,int c){
        // With degree 10, weights <=7, the only weight-14 triples
        // are 644 and 554. A 732 subgraph also rules out 733.
        if(a+b+c>=14)return false;
        int hi=std::max({a,b,c}),lo=std::min({a,b,c});
        return hi==7&&lo>=2&&a+b+c-lo-hi>=3;
    }
    // A changed pair can affect only subsets containing both ends.
    // The total inside a maximum five is E and any proper subset of
    // up to five columns must have at least two edges leaving it.
    bool admissible(int i,int j,int E,const int (&adj)[10][10])const{
        int u[8],v[8],k=0;
        const int ij=adj[i][j];
        if(ij>7||(greedy&&ij>limitFor(E,2)))return false;
        for(int x=0;x<10;x++)if(x!=i&&x!=j){
            int a=adj[i][x],b=adj[j][x];
            if(triangle(ij,a,b)||(greedy&&ij+a+b>limitFor(E,3)))return false;
            u[k]=x;v[k++]=a+b;
        }
        for(int x=1;x<k;++x)for(int y=0;y<x;++y){
            int four=ij+v[x]+v[y]+adj[u[x]][u[y]];
            if(four>=20||four>E||(greedy&&four>limitFor(E,4)))return false;
            if(four+10<=E)continue;
            for(int z=0;z<y;++z)if(four+v[z]+adj[u[z]][u[x]]+adj[u[z]][u[y]]>E)return false;
        }
        return true;
    }
    bool groupCheck(Engine& g,int active,const int32_t *edges,int depth){
        int r=g.classify(10,active,edges,depth);
        if(r==3)r=(&g==&engine&&training.enabled)?training.prove(g,depth):g.certificate();
        if(r<0)++overflow; // an exhausted proof is never a rejection
        return r<=0;
    }
    // For the 90 frozen laboratory cases only, use the same second order
    // as the reference bench. Never impose the star score, even here.
    bool crossCheck(){
        constexpr int order[]={3,6,2,4,5,7,8,9};
        if(!otherDiff)otherDiff=std::make_unique<Differences>(true);
        if(!otherEngine)otherEngine=std::make_unique<Engine>();
        int32_t copy[200];std::copy_n(edge,4*seed,copy);
        int n=seed,active=3;otherDiff->rewind(0);
        for(int t:order)for(int k=seed;k<now.depth;k++){
            const int32_t* e=edge+4*k;
            if(e[0]!=src[t]||e[1]!=dst[t])continue;
            std::copy_n(e,4,copy+4*n);
            ++n;++recheckSteps;active=std::max(active,1+dst[t]);
            if(otherDiff->check(10,10,active,copy,n)||!groupCheck(*otherEngine,active,copy,n))
                return false;
        }
        if(n!=now.depth)throw std::runtime_error("invalid fixed core");
        return true;
    }
    // After freezing the maximum five, exactly 50-2E core cells must
    // connect to the opposite five. Every such cell needs at least one
    // feasible partner. If an exterior column is unused, this test is
    // usually vacuous. Test only after all ten columns have appeared.
    // A witness is a hint, never a proof. Always recheck it after undo.
    // Before the last exterior column appears, the preceding choices
    // are common to all its placements. Learn exclusions against this
    // smaller prefix once. Clear them on undo of ANY premise.
    struct Projection {
        Differences proof{true};
        int32_t prefix[200]{};
        int8_t cache[50][50]{};
        int count;
        Projection(const int32_t* e,int n):count(n){
            std::copy_n(e,4*n,prefix);
            if(proof.check(10,10,9,prefix,n))throw std::runtime_error("invalid projection");
        }
        bool test(int i,int p,int j,int q){
            auto u=prefix+4*count;
            u[0]=i;u[1]=j;u[2]=p;u[3]=q;
            bool ok=!proof.check(10,10,9,prefix,count+1);
            proof.rewind(count);
            cache[10*i+p][10*(j-5)+q]=ok?1:-1;
            return ok;
        }
    };
    std::unique_ptr<Projection> projection;
    int rowReject=0,probes=0,unsupported=0,hits=0,hint[50]{},prefix=0;
    bool possible(int i,int p,int j,int q){
        if(j!=9){
            int v=projection->cache[10*i+p][10*(j-5)+q];
            if(v){++hits;return v>0;}
            ++probes;
            return projection->test(i,p,j,q);
        }
        ++probes;
        auto t=edge+4*now.depth;
        t[0]=i;t[1]=j;t[2]=p;t[3]=q;
        bool ok=!diff.check(10,10,10,edge,now.depth+1);
        diff.rewind(now.depth);
        return ok;
    }
    bool supported(int i,int p){
        int &h=hint[10*i+p];
        if(h>=50&&!(used[h/10]>>(h%10)&1)&&possible(i,p,h/10,h%10))return true;
        for(int j=5;j<10;++j)for(int mask=full&~used[j]&~(1<<p);mask;mask&=mask-1){
            int q=__builtin_ctz(mask);
            if(10*j+q!=h&&possible(i,p,j,q)){h=10*j+q;return true;}
        }
        return false;
    }
    bool forward(){
        if(!projection)projection.reset(new Projection(edge,prefix));
        for(int i=4;i>=0;--i)for(int mask=full^used[i];mask;mask&=mask-1)
            if(!supported(i,__builtin_ctz(mask))){++unsupported;return false;}
        return true;
    }
    // For a fixed ordered five, consecutive occurrences of each product
    // can be paired greedily. Every prefix then reaches its maximum number
    // of internal pairs. The first five are chosen to maximise E and then
    // the catalogue code. Neither rule concerns a labelled benchmark.
    bool consistent(){
        int ready=1,goal=0;
        for(int j=1,t=0;j<now.stage;j++){
            for(int i=0;i<j;++i)goal+=now.target[t++];
            if(now.depth>=goal)ready=j+1;
        }
        const int* chain=diff.overlay(now.active,now.depth);
        if(!chain)return true;
        if(deferred&&now.depth<=goal+1&&betterCode(chain)){++byBound;return false;}
        for(int x=0;x<10*now.active;x++){
            for(int y=chain[x];y>=0;y=chain[y]){
                if(stepOf[x]&&mate[x]==y)continue;
                // x is later in column order. Both occurrences left odd
                // in the completed prefix ending with that column?
                if(x<10*ready&&(!stepOf[x]||mate[x]/10>x/10)&&
                   (!stepOf[y]||mate[y]/10>x/10)){
                    ++byParity;return false;
                }
                // Outside the five, the pivot is deterministic. If there
                // were a smaller free partner at this step, pair with it.
                // New column names are assigned on first use.
                if(now.stage==5&&now.depth>now.E){
                    for(int i=0;i<2;++i){
                        const int u=i?x:y,v=i?y:x,k=stepOf[u];
                        if(k<=now.E||(stepOf[v]&&stepOf[v]<k)||v>=mate[u])continue;
                        const int* e=edge+4*(k-1);
                        if(10*e[0]+e[2]!=u)continue;
                        // An anchor was assigned before its row became
                        // known. Only a subsequent pivot was free to choose
                        // an earlier already materialised column.
                        if(deferred&&e[0]<5&&born[e[1]]==k)continue;
                        if(e[0]<5&&v<50)continue;
                        // An untouched exterior label can only replace the
                        // chosen one if its column is already named. The
                        // very first occurrence defines that name itself.
                        if(v/10==mate[u]/10)continue;
                        ++byOrder;return false;
                    }
                }
            }
        }
        return true;
    }
    static int limitFor(int E,int k){
        int u=E;
        for(int j=4;j>=k;j--)u=std::min(5*j-1,((10-j)*u-10*j)/(8-j));
        return u;
    }
    bool accepted(bool replay,bool previewed=false){
        if(!replay&&now.badCoset){++byCosets;return false;}
        auto e=level?&stack[level-1].moves[stack[level-1].at]:nullptr;
        if(!replay&&support&&e&&(e->a==-2||(e->a>=0&&e->a<5&&e->b>=5))&&
           !support->possible(edge,now.depth,now.active,now.waiting,now.forced)){
            ++unsupported;return false;
        }
        if(e&&e->a<0)return true; // a shape choice adds no equation
        if(!replay&&level&&(kind==2||e->b>=5)){
            if(!admissible(e->a,e->b,now.E,adj)){++graph;return false;}
        }
        // Replay must not consult lessons acquired since the checkpoint.
        if(!replay&&!previewed&&training.enabled&&training.banned(edge,now.depth))return false;
        if(!replay&&projection&&e&&e->a<5&&e->b>=5&&e->b<9&&
           projection->cache[10*e->a+e->p][10*(e->b-5)+e->q]<0){
            ++hits;++unsupported;return false;
        }
        if(diff.check(10,10,now.active,edge,now.depth)){
            if(!replay&&training.enabled)training.propose(edge,now.depth,true);
            if(!replay)++byDiff;
            return false;
        }
        // The small graph restrictions also hold after transposing
        // and inverting both factors. Mode 72 maximises E over both orientations.
        if(greedy&&!replay&&!consistent())return false;
        if(propagate&&!replay&&level&&!admissible(e->p,e->q,greedy&&now.E?now.E:24,rows)){
            ++rowReject;return false;
        }
        // An unwatched position in the compiled order can still be the
        // last pair to arrive. Resolve all such joins before descending.
        if(!replay&&training.enabled&&training.apply(edge,now.depth))return false;
        if(!replay&&!groupCheck(engine,now.active,edge,now.depth)){
            if(training.enabled)training.propose(edge,now.depth,false);
            ++byGroup;return false;
        }
        // During replay mark the rejected core, then unwind without
        // changing ordinal numbering or crossing a saved upper bound.
        if(deferred&&now.stage==5&&now.active==5&&now.depth==now.E&&
           Cosets72::check(engine,10,5,edge,now.depth,10)){
            now.badCoset=true;
            if(!replay){++byCosets;return false;}
        }
        // For fresh cores keep the first check cheap. Revisit only
        // expensive prefixes in the auxiliary balanced-block solver.
        if(blockMode&&!replay&&now.stage==5&&now.active==5&&now.depth==now.E&&
           blocks.test(10,10,5,edge,now.depth,true,blockMode==2?2:0,blockStats))return false;
        if(!propagate||replay||now.active<10||now.depth>=50)return true;
        if(!forward())return false;
        return !deferred||now.depth<34||!freeHintEnabled||freeSupport();
    }
    // The A end of an AB path is its last vertex, the B end its first.
    // Equal paths may be sorted by (uses A in AC, uses B in BC).
    // For a fixed labelled prefix these renamings are disabled.
    int firstOf[10]{},lastOf[10]{},length[10]{},paths=0;
    void pathsOfAB(){
        int next[10],in=0;
        std::fill_n(next,10,-1);
        for(int i=0;i<seed;i++){
            int32_t *e=edge+4*i;
            if(e[0]||e[1]!=1)throw std::runtime_error("bad AB edge");
            next[e[2]]=e[3];in|=1<<e[3];
        }
        int seen=0;
        for(int i=0;i<10;i++)if(!(in>>i&1)){
            int p=i,len=1;
            while(next[p]>=0){p=next[p];++len;}
            firstOf[paths]=i;lastOf[paths]=p;length[paths++]=len;
            seen+=len;
        }
        if(seen!=10)throw std::runtime_error("AB has a cycle");
    }
    bool canonicalSource(int t,int p)const{
        if(kind||t>2)return true;
        for(int x=1;x<paths;x++){
            if(length[x]!=length[x-1])continue;
            int a=lastOf[x-1],b=lastOf[x];
            if(t==1&&p==b&&!(used[0]>>a&1))return false;
            if(t==2&&p==firstOf[x]&&!(used[1]>>firstOf[x-1]&1)&&
               ((used[0]>>a)&1)==((used[0]>>b)&1))return false;
        }
        return true;
    }
    void bundle(Frame& f,int t,bool account){
        int i=src[t],j=dst[t],have=adj[i][j],need=now.target[t]-have;
        int lo=have?edge[4*(now.depth-1)+2]+1:0;
        int mask=(full^used[i])&(-1u<<lo);
        for(;__builtin_popcount(mask)>=need;mask&=mask-1){
            int p=__builtin_ctz(mask);
            if(!canonicalSource(t,p)){if(account)++rowCuts;continue;}
            for(int q=full&~used[j]&~(1<<p);q;q&=q-1)
                f.moves.push_back({i,j,p,__builtin_ctz(q)});
        }
    }
    // A core cell must meet a column outside the five. Assign it either
    // to an already materialised column, to one of the singleton boxes,
    // or to a fresh singleton box. A singleton has NO row label yet.
    // Its row is chosen exactly once, on a second use or at final flush.
    bool deferredColumns(Frame& f){
        const int col=std::max(now.active,5);
        auto link=[&](int x,int j){
            for(int q=full&~used[j]&~(1<<(x%10));q;q&=q-1)
                f.moves.push_back({x/10,j,x%10,__builtin_ctz(q)});
        };
        if(now.forced>=0){link(now.forced,col-1);return true;}
        int x=freePivot();
        if(x<0){
            if(!now.waiting)return false;
            link(__builtin_ctzll(now.waiting),col);
            return true;
        }
        if(col+__builtin_popcountll(now.waiting)<10)
            f.moves.push_back({-2,x,0,0});
        for(int j=5;j<col;j++)link(x,j);
        for(auto w=now.waiting;w;w&=w-1)link(__builtin_ctzll(w),col);
        return true;
    }
    void finishColumns(Frame& f){
        // Once the first five are fixed, no further internal edge of that
        // five is legal. Select a most occupied non-full column, preferring
        // a core endpoint. One unused exterior column represents all fresh ones.
        int u=-1,best=-1;
        for(int i=0;i<10;i++)if(used[i]!=full){
            int score=__builtin_popcount(used[i])+((kind!=2&&i<5)?16:0);
            if(score>best){best=score;u=i;}
        }
        if(u<0)return;
        int p=__builtin_ctz(full^used[u]);
        bool fresh=false;
        for(int j=0;j<10;j++){
            if(u==j||(kind!=2&&u<5&&j<5)||used[j]==full)continue;
            if(!used[j]){
                if(fresh)continue;
                fresh=true;
            }
            for(int q=full&~used[j]&~(1<<p);q;q&=q-1)
                f.moves.push_back({u,j,p,__builtin_ctz(q)});
        }
    }
    bool expand(bool account){
        if(level>=int(stack.size()))throw std::runtime_error("dense stack overflow");
        auto &f=stack[level];f.parent=now;f.at=0;f.moves.clear();
        if(kind!=2){
            int end=now.stage*(now.stage-1)/2;
            for(int t=1;t<end;t++)if(adj[src[t]][dst[t]]<now.target[t]){
                bundle(f,t,account);
                return !f.moves.empty();
            }
            if(now.stage<5){
                // Group consecutive leaves by the next vector. No labelled
                // ABC prefix is repeated for its different continuations.
                for(int i=now.left;i<now.right;){
                    int j=i+1;
                    if(now.stage==3)while(j<now.right&&codes[i]/10000==codes[j]/10000)++j;
                    f.moves.push_back({-1,i,j,0});i=j;
                }
                return !f.moves.empty();
            }
        }
        if(deferred&&deferredColumns(f))return !f.moves.empty();
        finishColumns(f);
        return !f.moves.empty();
    }
    void enter(int ordinal,bool fresh=false){
        auto &f=stack[level];
        if(unsigned(ordinal)>=f.moves.size())throw std::runtime_error("invalid dense ordinal");
        f.at=ordinal;const auto &m=f.moves[ordinal];
        // Keep the ordinal for checkpoints and exclusive boundaries.
        // Test a fresh move only when the interval actually visits it.
        if(fresh&&m.a>=0&&training.tracks()){
            staged=true;++level;return;
        }
        if(m.a==-2){
            now.waiting|=uint64_t(1)<<m.b;
        }else if(m.a<0){
            now.left=m.b;now.right=m.p;
            if(++now.stage==4)block(now,6,3,codes[now.left]/10000);
            else {block(now,10,6,codes[now.left]%10000);now.E=mass(now);}
        }else{
            if(deferred&&m.a<5&&m.b>=5){
                int x=10*m.a+m.p;
                if((now.waiting>>x)&1){
                    // Recover the same pivot as deferredColumns. Releasing
                    // a pending singleton never consumes it a second time.
                    now.forced=freePivot();
                    now.waiting^=uint64_t(1)<<x;
                }else now.forced=-1;
            }
            put(now.depth++,m.a,m.b,m.p,m.q);
            now.active=std::max(now.active,1+std::max(m.a,m.b));
        }
        ++level;
    }
    bool advance(){
        while(level){
            auto& f=stack[--level];
            if(now.depth>f.parent.depth)undo(now.depth-1);
            now=f.parent;
            if(f.at+1<int(f.moves.size())){enter(f.at+1,true);return true;}
        }
        return false;
    }
    bool boundary()const{
        if(stop.empty())return false;
        for(int i=0;i<level&&i<int(stop.size());i++)if(stack[i].at!=stop[i]){
            if(stack[i].at<stop[i])return false;
            throw std::runtime_error("passed dense boundary");
        }
        if(level>int(stop.size()))throw std::runtime_error("invalid dense interval");
        return level==int(stop.size());
    }
    bool containsBoundary()const{
        if(int(stop.size())<=level)return false;
        for(int i=0;i<level;i++)if(stack[i].at!=stop[i])return false;
        return true;
    }
    void result(bool done,std::vector<int32_t>& out){
        out={tests,live,deepest,graph,byDiff,byGroup,overflow,toFour,toFive,tail,empty,rowCuts,
             recheckSteps,byReplay,done?0:level,previewSize};
        if(!done)for(int i=0;i<level;i++){
            out.push_back(stack[i].at);out.push_back(int(stack[i].moves.size()));
        }
        out.insert(out.end(),preview,preview+4*previewSize);
        training.finish(out);
        out.insert(out.end(),{rowReject,probes,unsupported,hits,byParity,byOrder,byBound,reserved,byFree,freeChecks,byCosets});
        blockStats.append(out);
        training.append74(out);
    }
public:
    // conf = [kind,abc,budget,poll,seed,d,s,...edges,...start,...stop]
    Dense67(Engine& g,Training& learn,const std::vector<int32_t>& cfg,const std::vector<int32_t>& c,Blocks73& service)
        :kind(cfg[0]),abc(cfg[1]),budget(cfg[2]),poll(cfg[3]&1),propagate(cfg[0]==0&&!(cfg[3]&32)),greedy(cfg[0]==0&&bool(cfg[3]&64)),deferred(greedy&&bool(cfg[3]&128)),freeHintEnabled(cfg[3]&256),codes(c),engine(g),training(learn),blocks(service){
        blockMode=deferred?((cfg[3]&1024)?2:(cfg[3]&512)?1:0):0;
        seed=cfg[4];int d=cfg[5],s=cfg[6];
        if(kind<0||kind>2||abc<0||abc>777||budget<1||budget>500000||seed<0||seed>50||
           d<0||d>57||s<0||s>57||cfg.size()!=size_t(7+4*seed+d+s)||
           (kind!=2&&c.empty())||(kind==1&&c.size()!=1))
            throw std::runtime_error("invalid dense configuration");
        auto it=cfg.begin()+7+4*seed;
        start.assign(it,it+d);stop.assign(it+d,cfg.end());
        for(int i=0;i<seed;i++){
            auto e=&cfg[7+4*i];
            put(i,e[0],e[1],e[2],e[3]);
            now.active=std::max(now.active,1+std::max(e[0],e[1]));
        }
        now.depth=seed;now.right=int(c.size());
        for(int x:c)if(x<0||x>7777777)throw std::runtime_error("invalid dense code");
        if(kind==2){now.E=24;return;}
        block(now,3,0,abc);
        if(kind==1){
            now.stage=5;block(now,10,3,c[0]);now.E=mass(now);
            if(seed!=now.target[0]+now.target[1]||adj[0][1]!=now.target[0]||
               adj[0][2]!=now.target[1]||now.E>24)throw std::runtime_error("bad fixture");
        }else{
            if(seed<2||seed>7||seed!=now.target[0])throw std::runtime_error("invalid dense paths");
            pathsOfAB();
        }
    }
    template<class Callback> bool run(Callback host,std::vector<int32_t>& out){
        int coreLevel=-1;
        for(int i:start){
            if(now.stage==5&&now.active==5&&now.depth==now.E&&coreLevel<0)coreLevel=level;
            if(!accepted(true)||now.depth>=50||(kind==1&&now.depth==now.E)||!expand(false))
                throw std::runtime_error("unreachable dense cursor");
            enter(i);
        }
        if(boundary()){result(true,out);return true;}
        // Validate the entire cursor first. Then an independent proof
        // about its ancestor may skip just the remaining suffix. Respect
        // an exclusive upper cursor inside the eliminated subtree.
        if(blockMode&&coreLevel>=0){
            int d=stack[coreLevel].parent.depth;
            if(blocks.test(10,10,5,edge,d,true,blockMode,blockStats)){
                while(level>coreLevel){
                    auto& f=stack[--level];
                    if(now.depth>f.parent.depth)undo(now.depth-1);
                    now=f.parent;
                }
                ++tests;
                if(containsBoundary()){result(true,out);return true;}
                if(!advance()){
                    if(!stop.empty())throw std::runtime_error("dense upper cursor out of range");
                    result(true,out);return true;
                }
                if(boundary()){result(true,out);return true;}
                if(tests>=budget||(poll&&!host(0,0,nullptr))){result(false,out);return false;}
            }else support=blocks.current;
        }
        for(;;){
            bool descend=false,rejected=false,previewed=staged;
            if(staged){
                staged=false;
                const auto& f=stack[level-1];
                const auto& m=f.moves[f.at];
                auto p=edge+4*now.depth;
                p[0]=m.a;p[1]=m.b;p[2]=m.p;p[3]=m.q;
                rejected=training.apply(edge,now.depth+1,true);
                if(!rejected){--level;enter(f.at);}
            }
            deepest=std::max(deepest,now.depth+int(rejected));
            bool structural=level&&stack[level-1].moves[stack[level-1].at].a<0;
            // Lab inputs are already checked at the common prefix.
            if(kind!=1||level)++tests;
            if(structural){
                if(stack[level-1].moves[stack[level-1].at].a==-2)++reserved;
                else if(now.stage==4)++toFour;
                else if(now.stage==5)++toFive;
            }
            if(!structural&&level&&(kind==2||stack[level-1].moves[stack[level-1].at].b>=5))++tail;
            if(!rejected&&accepted(false,previewed)){
                if(now.depth>previewSize){
                    previewSize=now.depth;std::copy_n(edge,now.depth*4,preview);
                }
                if(now.depth==50||(kind==1&&now.depth==now.E)){
                    if(kind==1&&!crossCheck())++byReplay;
                    else{++live;host(1,now.depth,edge);}
                }else if(expand(true)){enter(0,true);descend=true;}
                else ++empty;
            }
            // The interval can end inside the subtree of a newly proved
            // conflict. Its upper boundary is exclusive, even after pruning.
            if(!descend&&containsBoundary()){result(true,out);return true;}
            if(!descend&&!advance()){
                if(!stop.empty())throw std::runtime_error("dense upper cursor out of range");
                result(true,out);return true;
            }
            if(boundary()){result(true,out);return true;}
            if(tests>=budget||(poll&&((tests&31)==1||live&&!(tests&7))&&!host(0,0,nullptr))){
                result(false,out);return false;
            }
        }
    }
};
} // namespace kap
