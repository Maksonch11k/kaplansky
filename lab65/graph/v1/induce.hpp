#pragma once
struct GraphInduce {
    using U=uint64_t;
    using C=kap::Charts;
    using E=kap::EquationCache;
    struct Term{U key;C::Label label;int prev;};
    static kap::Word unpack(U v,int32_t *p){
        int n=(63-__builtin_clzll(v))/2;
        for(int i=n;i;v>>=2)p[--i]=(1+int((v>>1)&1))*(v&1?-1:1);
        return {p,n};
    }
    static int low(U x){return __builtin_ctzll(x);}
    int reason=0,steps=0,tests=0,pass=0;
    template<class Prove> bool reject(const kap::Engine::Basis &b,int n,int m,C&charts,E&cache,Prove prove){
        if(b.n!=n||b.k!=m||b.r!=2||b.words.size()!=size_t(n+m)||n*m>80)return false;
        for(auto w:b.words)if(w.n>32)return false;
        C::Product a[80];int k=0;
        for(int j=0;j<m;j++)for(int i=0;i<n;i++){
            auto &x=a[k];x.len=0;x.col=j;x.row=i;
            for(int t:b.words[i])x.push(t);
            for(int t:b.words[n+j])x.push(t);
            int l=0;
            while(l<k&&(a[l].len!=x.len||!std::equal(x.buf,x.buf+x.len,a[l].buf)))++l;
            if(l==k)++k;else{--k;if(l!=k)a[l]=a[k];}
        }
        if(k>48||k<2)return false;
        kap::LocalDistinct64 mark;mark.init(b);
        int heads[2048]{},id[48][48],num=1;
        Term t[1152];
        U adj[48]{};
        for(int i=1;i<k;i++)for(int j=0;j<i;j++){
            if(a[i].row==a[j].row||a[i].col==a[j].col)continue;
            C::Pair pair;auto w=kap::Engine::root(pair.direct(a[i],a[j]));
            if(!w.n||w.n>31)return false;
            if(w.n<=4||charts.reject(b,w))continue;
            U key=E::normal(w);if(mark.conflict(key))continue;
            int h=(key*0x9e3779b97f4a7c15ull)>>53,p=heads[h];
            while(p&&t[p].key!=key)p=t[p].prev;
            if(!p){p=num++;t[p]={key,charts.lookup(w),heads[h]};heads[h]=p;}
            id[i][j]=id[j][i]=p;
            adj[i]|=U(1)<<j;adj[j]|=U(1)<<i;
        }
        int status[1152]{},gen=0;
        int tried[1152]{};
        int budget=128;U all=(U(1)<<k)-1;
        auto inspect=[&](int p)->int{
            ++gen;
            U rest=all;
            // Each equality follows from the one word hypothesis.
            for(U s=all;s;s&=s-1){
                int i=low(s);if(!(rest>>i&1))continue;
                for(U z=adj[i]&rest;z;z&=z-1){
                    int j=low(z);if(id[i][j]!=p)continue;
                    rest^=(U(1)<<i)|(U(1)<<j);break;
                }
            }
            int32_t x[32];auto u=unpack(t[p].key,x);
            auto possible=[&](int q){
                if(status[q]<0)return false;
                if(std::abs(tried[q])==gen)return tried[q]>0;
                tried[q]=-gen;
                if(!C::possible(t[p].label,t[q].label))return false;
                E::Key key{std::max(t[p].key,t[q].key),std::min(t[p].key,t[q].key)};
                int hit=cache.lookup(key);
                if(hit<0&&budget>0){
                    int32_t y[32];auto v=unpack(t[q].key,y);
                    --budget;++tests;
                    hit=prove(u,v,key);
                    cache.save(key,hit);
                }
                if(hit>0)return false;
                tried[q]=gen;return true;
            };
            // Leaf/odd-set reduction. Neighbours are never underestimated.
            for(;;){
                if(!rest)return 0;
                bool change=false;U graph[48]{};
                for(U z=rest;z;z&=z-1){
                    int i=low(z);
                    for(U s=adj[i]&rest;s;s&=s-1){
                        int j=low(s);
                        if(possible(id[i][j]))graph[i]|=U(1)<<j;
                    }
                    if(!graph[i])return 1;
                    if(!(graph[i]&(graph[i]-1))){
                        rest^=(U(1)<<i)|graph[i];change=true;break;
                    }
                }
                if(change)continue;
                for(U z=rest;z;){
                    U todo=z&-z,seen=todo;
                    while(todo){
                        int i=low(todo);todo&=todo-1;
                        todo|=graph[i]&~seen;seen|=graph[i];
                    }
                    if(__builtin_parityll(seen))return 2;
                    z&=~seen;
                }
                return 0;
            }
        };
        U remain=all;
        while(remain&&gen<80){
            int d=k,pivot=0;
            for(U z=remain;z;z&=z-1){
                int i=low(z),sz=__builtin_popcountll(adj[i]);
                if(sz<d)d=sz,pivot=i;
            }
            if(!d)return true;
            remain^=U(1)<<pivot;
            for(U z=adj[pivot];z;z&=z-1){
                int j=low(z),p=id[pivot][j];
                if(status[p]<0)continue;
                if(status[p]>0)break;
                int r=inspect(p);
                if(!r){status[p]=1;break;}
                ++steps;reason=std::max(reason,r);status[p]=-1;
                for(int l=0;l<k;l++)for(U s=adj[l];s;s&=s-1){
                    int a=low(s);if(id[l][a]==p)adj[l]^=U(1)<<a;
                }
            }
            if(!adj[pivot])return true;
        }
        return false;
    }
};

