#pragma once
// Called by the addon after validation. The stack records ordinal choices,
// not rounded fractions. The reference JS engine uses the identical DFS.
class Walk {
    struct Frame {
        int u,p,at,active,first;
        std::vector<uint16_t> choices;
    };
    Context &ctx;
    kap::Engine &engine;
    const int n,m,budget,flags,cap;
    Host& host;
    kap::MapState state;
    kap::Filters filters;
    std::vector<int32_t> edges;
    std::vector<Frame> stack;
    std::vector<int> stop;
    int depth=0,active=1,first=0;
    int tested=0,failed=0,solvable=0,collision=0,byMap=0,byPair=0,dead=0,open=0;
    int retry=0,hits=0,maxDepth=0,fullWidth=0,wide=1,byAlias=0,frontier=0;
    int32_t key[4096];
    void add(int i,int j,int p,int q) {
        auto e=edges.data()+4*depth;
        e[0]=i;e[1]=j;e[2]=p;e[3]=q;
        state.add(i,j,p,q);filters.add(i,j,p,q);
        ++depth;
        active=std::max(active,1+std::max(i,j));
    }
    void enter(Frame &a) {
        const int c=a.choices[a.at];
        add(a.u,c/n,a.p,c%n);
    }
    bool advance() {
        while(depth>n){
            auto e=edges.data()+4*(--depth);
            filters.remove(e[0],e[1],e[2],e[3]);
            state.remove(e[0],e[1],e[2],e[3]);
            auto& a=stack[depth-n];
            active=a.active;first=a.first;
            if(++a.at<int(a.choices.size())){enter(a);return true;}
        }
        return false;
    }
    bool frame(bool account){
        while(first<n*m&&state.target[first]!=-1)++first;
        if(first==n*m)return false;
        int u=first/n,p=first%n;
        if((flags&16) && n>=5 && m>=2*n && depth>=m-1){
            int best=state.score(u);
            for(int j=u+1;j<active;j++){
                if(state.degree[j]==n)continue;
                int score=state.score(j);
                if(score>best){best=score;u=j;}
            }
            p=0;while(state.target[u*n+p]!=-1)++p;
        }
        Frame &a=stack[depth-n];
        a.u=u;a.p=p;a.first=first;a.at=0;a.active=active;
        auto& choices=a.choices;
        choices.clear();
        // When the pivot itself is unused retain one other unused column.
        const int end=std::min(m,std::max(active,u+1)+1);
        for(int v=(flags&16)?first/n:u+1;v<end;v++){
            if(v==u||state.degree[v]==n)continue;
            for(int q=0;q<n;q++){
                int cell=n*v+q;
                if(q==p||state.target[cell]>=0)continue;
                if(state.fits(u,v,p,q)&&filters.fits(u,v,p,q))choices.push_back(uint16_t(cell));
                else if(account)++byPair;
            }
        }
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
    // A v3 split can end inside a subtree that an additional v4 proof
    // discharges at its parent. In that case the interval is complete.
    bool containsBoundary()const{
        int d=depth-n;
        if(int(stop.size())<=d)return false;
        for(int k=0;k<d;k++)if(stack[k].at!=stop[k])return false;
        return true;
    }
    bool localReject(){
        if(filters.bad())return true;
        if(depth==n)return state.excluded(-1,-1,-1,-1);
        const auto e=edges.data()+4*(depth-1);
        return state.excluded(e[0],e[1],e[2],e[3]);
    }
    int group(bool &valid){
        int r=engine.classify(n,active,edges.data(),depth);
        valid=r>=0;
        if(r<0)return host.call(2,active,depth,edges.data(),4*depth);
        if(r!=3)return r;
        key[0]=engine.rank;key[1]=int(engine.R.size());
        size_t used=2;
        for(auto w:engine.R){
            if(used+size_t(w.size())>=4096)
                return host.call(2,active,depth,edges.data(),4*depth);
            key[used++]=w.size();
            std::copy(w.begin(),w.end(),key+used);
            used+=w.size();
        }
        r=ctx.access(key,used);
        if(r!=3){++hits;return r;}
        if(flags&1) r=host.call(1,active,depth,key,int(used));
        else {
            r=engine.certificate();
            if(r<0)r=host.call(1,active,depth,key,int(used));
        }
        if(r!=0 && r!=2 && r!=4)throw std::runtime_error("invalid certificate");
        ctx.access(key,used,r);
        return r;
    }
    bool result(bool done,std::vector<int32_t>& out){
        out={tested,failed,solvable,collision,byMap,byPair,retry,dead,open,hits,maxDepth,
             fullWidth,wide,byAlias,frontier,done?0:depth-n};
        if(!done)for(int i=0;i<depth-n;i++){
            out.push_back(stack[i].at);out.push_back(int(stack[i].choices.size()));
        }
        return done;
    }
public:
    Walk(Context& c,Host& h,const std::vector<int32_t>& conf,const std::vector<int32_t>& root)
     :ctx(c),engine(*c.runner),n(conf[0]),m(conf[1]),budget(conf[2]),flags(conf[3]),cap(conf[4]),
      host(h),state(n,m),filters(n,m,true,root.data(),0,&ctx.filters),
      edges(n*m*2),stack(n*m/2+1-n),stop(conf.begin()+7+conf[5],conf.end()){
        for(int p=0;p<n;p++){
            auto e=root.data()+4*p;
            add(e[0],e[1],e[2],e[3]);
        }
        state.seal();
        for(int k=0;k<conf[5];k++){
            if(filters.bad()||state.excluded(-1,-1,-1,-1)||!frame(false))
                throw std::runtime_error("invalid cursor parent");
            Frame &a=stack[k];
            int i=conf[7+k];
            if(i<0||i>=int(a.choices.size()))throw std::runtime_error("invalid cursor choice");
            a.at=i;enter(a);
        }
    }
    bool run(std::vector<int32_t>& out){
        if(!stop.empty()&&atStop())return result(true,out);
        for(;;){
            ++tested;
            maxDepth=std::max(maxDepth,depth);
            bool descend=false,valid=false;
            if(localReject())++byMap;
            else{
                int r=group(valid);
                if(r==1)++collision;
                else if(r==2)++solvable;
                else if(r==4)++failed;
                else if(r!=0)throw std::runtime_error("invalid group answer");
                else if(!filters.passed())++byMap;
                else if((flags&8)&&valid && ctx.aliases->prune(n,m,active,engine.rows(),
                        engine.columns(),edges.data(),depth,state.rank)){
                    ++byAlias;++byMap;
                    if(containsBoundary())return result(true,out);
                }else{
                    int full=2*depth==n*active;
                    if(full)fullWidth=std::max(fullWidth,active);
                    if(active+full>=m)wide=0;
                    if(flags&2)host.call(3,active,depth);
                    if(cap&&depth>=cap)++frontier;
                    else if(!frame(true)){
                        if(host.call(4,active,depth,edges.data(),4*depth))++retry;
                        else ++open;
                    }else{
                        auto& a=stack[depth-n];
                        if(a.choices.empty())++dead;
                        else{enter(a);descend=true;}
                    }
                }
            }
            if(!descend&&!advance()){
                if(!stop.empty())throw std::runtime_error("upper cursor beyond tree");
                return result(true,out);
            }
            if(!stop.empty()&&atStop())return result(true,out);
            if(tested>=budget || ((flags&4)&&(tested==1||tested%8==0)&&!host.call(5,active,depth)))
                return result(false,out);
        }
    }
};

