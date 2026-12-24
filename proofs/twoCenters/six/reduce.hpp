struct Substitution{
 int f=0;W change{};
 int map(int v)const{return abs(v)==3?(v>0?f:-f):v;}
 bool reduce(Word w){
    int occ[4]={};for(int c:w)++occ[abs(c)];
    f=3;while(f&&occ[f]!=1)--f;
    if(!f)return false;
    int j=0;while(abs(w[j])!=f)++j;
    change.n=0;
    for(int k=1;k<w.n;k++)
       change.put(map(w[j]>0?-w[(j+w.n-k)%w.n]:w[(j+k)%w.n]));
    return true;
 }
 bool transform(W& y,Word w){
    y.n=0;
    for(int c:w){
        if(abs(c)!=f){if(y.n>=150)return false;y.put(map(c));}
        else{
          if(y.n+change.n>150)return false;
          if(c>0)y.append(change);
          else for(int j=change.n;j;)y.put(-change.v[--j]);
        }
    }
    return true;
 }
};
struct Proof2{
 Charts chart;
 TrialTable<2,7680> pair;
 Engine::Basis rel;
 EquationCache memory;
 W words[32],tmp;
 Substitution sub;
 long checks=0,work=0,hit=0;
 bool install(const Engine::Basis& eq,bool& ok){
    rel.r=2;rel.words.clear();ok=false;if(eq.words.empty())return false;
    int chosen=-1,limit=31;
    for(int i=0;i<int(eq.words.size());i++){
       auto w=eq.words[i];if(w.n>=limit)continue;
       if(sub.reduce(w)){chosen=i;limit=w.n;}
    }
    if(chosen<0)return false;sub.reduce(eq.words[chosen]);
    for(int i=0;i<int(eq.words.size());i++)if(i!=chosen){
       if(!sub.transform(words[i],eq.words[i]))return false;
       Word w=Engine::root({words[i].v,words[i].n});
       if(!w.n)continue;
       if(chart.reject(rel,w)){ok=true;return true;}
       rel.words.push_back(w);
    }
    ok=true;return false;
 }
 int reject(Word word,Engine& eng){
    ++checks;if(!sub.transform(tmp,word))return -1;
    Word w=Engine::root({tmp.v,tmp.n});
    if(!w.n)return 2;
    if(chart.reject(rel,w))return 1;
    EquationCache::Key key;
    bool ok=EquationCache::extend(key,w);
    for(auto g:rel.words)if(ok)ok=EquationCache::extend(key,g);
    if(ok){
      int a=memory.lookup(key);if(a>=0){++hit;return a;}
      if(memory.subset(key))return 1;
    }
    int n=rel.words.size();bool bad=false;++work;
    if(n>=1&&n<=7&&w.n<=64){
       Word words[8];copy_n(rel.words.begin(),n,words);words[n]=w;
       bad=pair.solve<true,true,true>(words,n+1,7680,true);
    }
    if(!bad){int r=eng.impose(rel,w);if(r==3)r=eng.certificate(true);bad=r>0;}
    if(ok)memory.save(key,bad);
    return bad;
 }
};

