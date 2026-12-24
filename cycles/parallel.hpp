#pragma once
// The sequential solver and the producer enumerate identical templates.
// A successful handoff replaces exactly one call to grow, never a set of
// lexicographic v4 ordinals. Counters for replay are kept separately.
static void configure(Solver &s,int n,int m,const string& tag){
    s.n=n;s.m=m;s.mode=n==3?76483:707;
    if(n==3){
        s.k=s.girth=tag[1]-'0';
        for(int i=1;i<s.k;i++)s.edges.emplace_back(i-1,i);
        s.edges.emplace_back(0,s.k-1);
    }else{
        s.family=Solver::tagId(tag);
        if(!s.family)throw std::logic_error("unknown family");
        s.k=0;
        for(size_t i=0;i<tag.size();i+=2){
            int u=tag[i]-'0',v=tag[i+1]-'0';
            s.edges.emplace_back(u,v);s.k=max(s.k,v+1);
        }
    }
    s.init();
}

struct Result64 {
    uint64_t checks=0,opened=0,probes=0,replayed=0,jobs=0;
    void append(const Solver& s){
        checks+=s.count-s.replayed;
        replayed+=s.replayed;
        opened+=s.open;
        probes+=s.pairs;
    }
    void append(const Result64& r){
        checks+=r.checks;replayed+=r.replayed;
        opened+=r.opened;probes+=r.probes;jobs+=r.jobs;
    }
};

static int parallelRun(int n,int m,const vector<string>& templates,int workers){
    const auto t0=chrono::steady_clock::now();
    const auto cpu=clock();
    Queue64 queue(workers);
    vector<Result64> results(workers);
    vector<thread> team;
    auto consume=[&](int id){
        try{
            auto p=make_unique<Solver>();auto& s=*p;
            s.queue=&queue;s.n=n;s.m=m;s.mode=n==3?76483:707;
            Prefix64 task;
            while(queue.take(task)){
                s.resume(task);
                if(s.paused)throw runtime_error("unexpected pause");
                ++results[id].jobs;
                queue.complete();
            }
            results[id].append(s);
        }catch(...){queue.close(true);}
    };
    Result64 totals;
    size_t produced=0;
    try{
        for(int i=1;i<workers;++i)team.emplace_back(consume,i);
        for(const string &tag:templates){
            if(queue.failed)break;
            auto p=make_unique<Solver>();auto &s=*p;
            configure(s,n,m,tag);
            s.queue=&queue;s.producer=true;
            s.dfs(0,0,1,false);
            if(s.paused)throw runtime_error("producer pause");
            totals.append(s);
            ++produced;
        }
        queue.close();
        consume(0);
    }catch(...){queue.close(true);}
    for(auto &t:team)t.join();
    for(auto &r:results)totals.append(r);
    const bool complete=!queue.failed&&produced==templates.size()&&produced>0&&
        queue.posted==queue.taken&&queue.taken==queue.finished&&queue.finished==totals.jobs;
    const bool ok=complete&&totals.opened==0;
    cout<<"{\"status\":\""<<(ok?"excluded":"unknown")
        <<"\",\"n\":"<<n<<",\"m\":"<<m<<",\"templates\":"<<templates.size()
        <<",\"closed\":"<<(ok?produced:0)<<",\"checks\":"<<totals.checks
        <<",\"pairs\":"<<totals.probes<<",\"open\":"<<totals.opened
        <<",\"paused\":false,\"workers\":"<<workers<<",\"issued\":"<<queue.posted
        <<",\"finished\":"<<queue.finished<<",\"peakQueue\":"<<queue.peak
        <<",\"replayChecks\":"<<totals.replayed<<",\"jobs\":[";
    for(int i=0;i<workers;++i)cout<<(i?",":"")<<results[i].jobs;
    cout<<"],\"wall\":"<<chrono::duration<double>(chrono::steady_clock::now()-t0).count()
        <<",\"seconds\":"<<double(clock()-cpu)/CLOCKS_PER_SEC<<"}\n";
    return ok?0:1;
}
